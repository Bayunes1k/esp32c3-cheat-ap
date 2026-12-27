// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#include "storage_fs.h"
#include "config.h"
#include <LittleFS.h>
#include <algorithm>

namespace {
std::vector<NoteItem> g_notes;

String makeTitleFromFilename(const String& filename) {
  String title = storageTitleFromFilename(filename);
  return title.isEmpty() ? filename : title;
}
} // namespace

String storageTitleFromFilename(const String& filename) {
  String title = filename;
  if (title.length() > 4) {
    String tail = title.substring(title.length() - 4);
    tail.toLowerCase();
    if (tail == ".txt") {
      title.remove(title.length() - 4);
    }
  }
  return title;
}

String storageNormalizeFilename(const String& rawName) {
  String clean = rawName;
  clean.trim();
  if (clean.isEmpty()) {
    return "";
  }
  // Reject paths and control characters instead of silently mangling the name.
  // Отклоняем пути и управляющие символы вместо тихого искажения имени.
  if (clean.indexOf('/') >= 0 || clean.indexOf('\\') >= 0 ||
      clean.indexOf("..") >= 0) {
    return "";
  }
  for (size_t i = 0; i < clean.length(); i++) {
    uint8_t c = static_cast<uint8_t>(clean[i]);
    if (c < 0x20 || c == 0x7F) {
      return "";
    }
  }
  if (clean.length() >= 4) {
    String tail = clean.substring(clean.length() - 4);
    tail.toLowerCase();
    if (tail == ".txt") {
      clean.remove(clean.length() - 4);
    }
  }
  clean.trim();
  while (clean.endsWith(".")) {
    clean.remove(clean.length() - 1);
  }
  clean.trim();
  if (clean.isEmpty() || clean.length() > MAX_NOTE_NAME_BYTES) {
    return "";
  }
  return clean + ".txt";
}

bool storageInit() {
  if (!LittleFS.begin(true, "/littlefs", 10, "spiffs")) {
    Serial.println("[FS] LittleFS mount failed");
    return false;
  }
  if (!LittleFS.exists(NOTES_DIR)) {
    LittleFS.mkdir(NOTES_DIR);
  }
  storageRefresh();
  return true;
}

void storageRefresh() {
  g_notes.clear();
  File dir = LittleFS.open(NOTES_DIR);
  if (!dir || !dir.isDirectory()) {
    return;
  }

  File file = dir.openNextFile();
  while (file) {
    if (!file.isDirectory()) {
      String name = String(file.name());
      int slashIdx = name.lastIndexOf('/');
      if (slashIdx >= 0) {
        name = name.substring(slashIdx + 1);
      }
      if (name.endsWith(".txt") && g_notes.size() < MAX_NOTES_COUNT) {
        NoteItem item;
        item.filename = name;
        item.title = makeTitleFromFilename(name);
        g_notes.push_back(item);
      }
    }
    file = dir.openNextFile();
  }

  // Deterministic order in the list and in the web UI.
  // Детерминированный порядок в списке и в веб-интерфейсе.
  std::sort(g_notes.begin(), g_notes.end(),
            [](const NoteItem& a, const NoteItem& b) {
              return a.filename < b.filename;
            });
}

size_t storageNoteCount() {
  return g_notes.size();
}

const NoteItem* storageGetNoteMeta(size_t index) {
  if (index >= g_notes.size()) {
    return nullptr;
  }
  return &g_notes[index];
}

ReadNoteResult storageReadNote(const String& filename, String& outContent) {
  String safe = storageNormalizeFilename(filename);
  if (safe.isEmpty()) {
    return ReadNoteResult::INVALID_NAME;
  }
  String path = String(NOTES_DIR) + "/" + safe;
  if (!LittleFS.exists(path)) {
    return ReadNoteResult::NOT_FOUND;
  }
  File f = LittleFS.open(path, "r");
  if (!f || f.isDirectory()) {
    return ReadNoteResult::IO_ERROR;
  }
  if (f.size() > MAX_NOTE_BYTES) {
    f.close();
    return ReadNoteResult::TOO_LARGE;
  }
  outContent = f.readString();
  outContent.replace("\r\n", "\n");
  f.close();
  return ReadNoteResult::OK;
}

WriteNoteResult storageWriteNote(const String& filename, const String& content,
                                 NoteWriteProgress progress, void* ctx) {
  String safe = storageNormalizeFilename(filename);
  if (safe.isEmpty()) {
    return WriteNoteResult::INVALID_NAME;
  }
  if (content.length() > MAX_NOTE_BYTES) {
    return WriteNoteResult::TOO_LARGE;
  }
  if (!LittleFS.exists(NOTES_DIR)) {
    LittleFS.mkdir(NOTES_DIR);
  }

  String path = String(NOTES_DIR) + "/" + safe;
  if (!LittleFS.exists(path)) {
    // Check the note count limit only for a new file:
    // an existing note can be overwritten even with all 64 slots used.
    // Лимит на количество заметок проверяем только для нового файла:
    // существующую заметку можно перезаписать и при 64 занятых слотах.
    storageRefresh();
    if (g_notes.size() >= MAX_NOTES_COUNT) {
      return WriteNoteResult::TOO_MANY_NOTES;
    }
  }

  File f = LittleFS.open(path, "w");
  if (!f) {
    return WriteNoteResult::IO_ERROR;
  }

  const size_t total = content.length();
  const size_t chunkSize = 512;
  size_t written = 0;

  if (progress) {
    progress(0, total, ctx);
  }

  while (written < total) {
    size_t chunk = total - written;
    if (chunk > chunkSize) {
      chunk = chunkSize;
    }
    size_t n = f.write(reinterpret_cast<const uint8_t*>(content.c_str()) + written, chunk);
    if (n != chunk) {
      f.close();
      LittleFS.remove(path);
      return WriteNoteResult::IO_ERROR;
    }
    written += n;
    if (progress) {
      progress(written, total, ctx);
    }
  }

  f.close();
  storageRefresh();
  return WriteNoteResult::OK;
}

bool storageDeleteNote(const String& filename) {
  String safe = storageNormalizeFilename(filename);
  if (safe.isEmpty()) {
    return false;
  }
  String path = String(NOTES_DIR) + "/" + safe;
  if (!LittleFS.exists(path)) {
    return false;
  }
  bool ok = LittleFS.remove(path);
  storageRefresh();
  return ok;
}

size_t storageUsedBytes() {
  return LittleFS.usedBytes();
}

size_t storageFreeBytes() {
  const size_t total = LittleFS.totalBytes();
  const size_t used = LittleFS.usedBytes();
  return (total > used) ? (total - used) : 0;
}

uint8_t storageUsedPercent() {
  const size_t total = LittleFS.totalBytes();
  if (total == 0) {
    return 0;
  }
  const size_t used = LittleFS.usedBytes();
  uint64_t pct = (static_cast<uint64_t>(used) * 100ULL) / static_cast<uint64_t>(total);
  if (pct > 100ULL) {
    pct = 100ULL;
  }
  return static_cast<uint8_t>(pct);
}
