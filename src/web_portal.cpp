// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#include "web_portal.h"
#include "config.h"
#include "storage_fs.h"
#include "ui_display.h"
#include "web_ui.h"
#include <WiFi.h>
#include <WebServer.h>

namespace {
WebServer g_server(80);
bool g_routesRegistered = false;
bool g_active = false;
bool g_locked = false;

uint32_t g_lastUiUpdateMs = 0;
int g_lastClientCount = -1;

bool g_saveOverlayActive = false;
uint32_t g_saveOverlayHideAtMs = 0;
String g_saveDisplayName;

// How many milliseconds to keep the SAVED / SAVE ERROR result screen on TFT.
// Сколько миллисекунд держать на TFT экран результата SAVED / SAVE ERROR.
static constexpr uint32_t SAVE_RESULT_HOLD_MS = 2500;

String escapeJson(const String& in) {
  String out;
  out.reserve(in.length() + 16);
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '\\') out += "\\\\";
    else if (c == '\"') out += "\\\"";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if (c == '\t') out += "\\t";
    else if (static_cast<uint8_t>(c) >= 0x20) out += c;
  }
  return out;
}

String writeErrorDetail(WriteNoteResult result) {
  switch (result) {
    case WriteNoteResult::TOO_LARGE:
      return "MAX 16KB PER NOTE";
    case WriteNoteResult::TOO_MANY_NOTES:
      return "MAX 64 NOTES";
    case WriteNoteResult::INVALID_NAME:
      return "BAD FILE NAME";
    case WriteNoteResult::IO_ERROR:
      return "FS WRITE ERROR";
    default:
      return "WRITE FAILED";
  }
}

void handleSaveProgress(size_t written, size_t total, void*) {
  uint8_t percent = 100;
  if (total > 0) {
    uint64_t scaled = (static_cast<uint64_t>(written) * 100ULL) /
                      static_cast<uint64_t>(total);
    percent = (scaled > 100ULL) ? 100 : static_cast<uint8_t>(scaled);
  }
  g_saveOverlayActive = true;
  uiDrawSaveProgressUpdate(percent);
}

void handleRoot() {
  g_server.send_P(200, "text/html; charset=utf-8", WEB_INDEX_HTML);
}

void handleApiNotes() {
  storageRefresh();
  String json = "{\"notes\":[";
  const size_t n = storageNoteCount();
  for (size_t i = 0; i < n; i++) {
    const NoteItem* item = storageGetNoteMeta(i);
    if (!item) continue;
    if (i > 0) json += ",";
    json += "{\"filename\":\"" + escapeJson(item->filename) + "\",";
    json += "\"title\":\"" + escapeJson(item->title) + "\"}";
  }
  json += "]}";
  g_server.send(200, "application/json; charset=utf-8", json);
}

void handleApiNoteGet() {
  if (!g_server.hasArg("name")) {
    g_server.send(400, "text/plain; charset=utf-8", "Missing name");
    return;
  }
  String name = g_server.arg("name");
  String content;
  ReadNoteResult result = storageReadNote(name, content);
  if (result == ReadNoteResult::OK) {
    g_server.send(200, "text/plain; charset=utf-8", content);
  } else if (result == ReadNoteResult::TOO_LARGE) {
    g_server.send(413, "text/plain; charset=utf-8", "Note too large");
  } else if (result == ReadNoteResult::NOT_FOUND) {
    g_server.send(404, "text/plain; charset=utf-8", "Note not found");
  } else {
    g_server.send(500, "text/plain; charset=utf-8", "Read error");
  }
}

void handleApiSave() {
  if (!g_server.hasArg("name") || !g_server.hasArg("content")) {
    g_server.send(400, "application/json; charset=utf-8",
                  "{\"ok\":false,\"error\":\"bad_request\"}");
    return;
  }

  const String name = g_server.arg("name");
  const String content = g_server.arg("content");
  const String fixedName = storageNormalizeFilename(name);
  if (fixedName.isEmpty()) {
    g_server.send(400, "application/json; charset=utf-8",
                  "{\"ok\":false,\"error\":\"bad_name\"}");
    return;
  }

  g_saveDisplayName = storageTitleFromFilename(fixedName);
  uiDrawSaveProgress(g_saveDisplayName, 0);
  WriteNoteResult result = storageWriteNote(fixedName, content, handleSaveProgress, nullptr);
  bool ok = (result == WriteNoteResult::OK);

  g_saveOverlayActive = true;
  g_saveOverlayHideAtMs = millis() + SAVE_RESULT_HOLD_MS;
  uiDrawSaveResult(ok, g_saveDisplayName, writeErrorDetail(result));

  if (ok) {
    String resp = "{\"ok\":true,\"filename\":\"" + escapeJson(fixedName) +
                  "\",\"title\":\"" + escapeJson(g_saveDisplayName) + "\"}";
    g_server.send(200, "application/json; charset=utf-8", resp);
  } else if (result == WriteNoteResult::TOO_LARGE) {
    g_server.send(413, "application/json; charset=utf-8",
                  "{\"ok\":false,\"error\":\"too_large\",\"max_bytes\":16384}");
  } else if (result == WriteNoteResult::TOO_MANY_NOTES) {
    g_server.send(409, "application/json; charset=utf-8",
                  "{\"ok\":false,\"error\":\"too_many_notes\",\"max_notes\":64}");
  } else if (result == WriteNoteResult::INVALID_NAME) {
    g_server.send(400, "application/json; charset=utf-8",
                  "{\"ok\":false,\"error\":\"bad_name\"}");
  } else {
    g_server.send(500, "application/json; charset=utf-8",
                  "{\"ok\":false,\"error\":\"io\"}");
  }
}

void handleApiDelete() {
  if (!g_server.hasArg("name")) {
    g_server.send(400, "application/json; charset=utf-8",
                  "{\"ok\":false,\"error\":\"bad_request\"}");
    return;
  }
  const String name = g_server.arg("name");
  if (!storageDeleteNote(name)) {
    g_server.send(404, "application/json; charset=utf-8",
                  "{\"ok\":false,\"error\":\"not_found\"}");
    return;
  }
  g_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
}

void drawStatusNow(bool force) {
  int clients = static_cast<int>(WiFi.softAPgetStationNum());
  if (!force && clients == g_lastClientCount) return;
  g_lastClientCount = clients;
  String ipStr = WiFi.softAPIP().toString();
  uiDrawApStatus(AP_SSID, AP_PASS, ipStr, clients);
}

// Register routes once: WebServer::stop() does not remove handlers.
// Регистрируем маршруты один раз: WebServer::stop() не удаляет обработчики.
void ensureRoutesRegistered() {
  if (g_routesRegistered) return;
  g_server.on("/", HTTP_GET, handleRoot);
  g_server.on("/api/notes", HTTP_GET, handleApiNotes);
  g_server.on("/api/note", HTTP_GET, handleApiNoteGet);
  g_server.on("/api/save", HTTP_POST, handleApiSave);
  g_server.on("/api/delete", HTTP_POST, handleApiDelete);
  g_server.onNotFound(handleRoot);
  g_routesRegistered = true;
}

} // namespace

void webPortalInit() {
  ensureRoutesRegistered();
}

bool webPortalStart() {
  if (g_active) return true;
  if (g_locked) return false;

  ensureRoutesRegistered();

  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(static_cast<wifi_power_t>(WIFI_MAX_TX_POWER_RAW));

  IPAddress localIp, gateway, subnet;
  localIp.fromString(AP_IP);
  gateway.fromString(AP_GATEWAY);
  subnet.fromString(AP_SUBNET);
  WiFi.softAPConfig(localIp, gateway, subnet);

  const char* pass = (AP_PASS && AP_PASS[0] != '\0') ? AP_PASS : nullptr;
  WiFi.softAP(AP_SSID, pass, AP_CHANNEL, false, AP_MAX_CONN);

  g_server.begin();

  g_active = true;
  g_saveOverlayActive = false;
  g_lastClientCount = -1;
  g_lastUiUpdateMs = millis();
  drawStatusNow(true);
  return true;
}

void webPortalStop() {
  if (!g_active) return;
  g_server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  g_active = false;
  g_saveOverlayActive = false;
  g_lastClientCount = -1;
  storageRefresh();
}

void webPortalSetLocked(bool locked) {
  g_locked = locked;
  if (g_locked && g_active) {
    webPortalStop();
  }
}

void webPortalPoll() {
  if (!g_active) return;
  g_server.handleClient();

  const uint32_t now = millis();
  if (g_saveOverlayActive) {
    if (static_cast<int32_t>(now - g_saveOverlayHideAtMs) >= 0) {
      g_saveOverlayActive = false;
      g_lastClientCount = -1;
      drawStatusNow(true);
    }
    return;
  }

  if ((now - g_lastUiUpdateMs) >= 1000) {
    g_lastUiUpdateMs = now;
    drawStatusNow(false);
  }
}

bool webPortalIsActive() {
  return g_active;
}
