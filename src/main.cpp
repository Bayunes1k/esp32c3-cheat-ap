// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "storage_fs.h"
#include "ui_display.h"
#include "input_buttons.h"
#include "web_portal.h"

namespace {
UiMode g_mode = UiMode::LIST;
size_t g_selectedNote = 0;
size_t g_scrollOffset = 0;
String g_currentFilename;
String g_currentTitle;
String g_currentBody;
bool g_panicEncrypted = false;

bool g_noticeActive = false;
uint32_t g_noticeUntilMs = 0;

Preferences g_prefs;
static constexpr const char* PREFS_NAMESPACE = "cheatsheet";
static constexpr const char* PREFS_PANIC_KEY = "panic";
static constexpr uint32_t NOTICE_DURATION_MS = 2000;

static constexpr size_t TAP_SCROLL_STEP = 3;

bool loadPanicState() {
  if (!g_prefs.begin(PREFS_NAMESPACE, true)) {
    return false;
  }
  bool value = g_prefs.getBool(PREFS_PANIC_KEY, false);
  g_prefs.end();
  return value;
}

void savePanicState() {
  if (!g_prefs.begin(PREFS_NAMESPACE, false)) {
    return;
  }
  g_prefs.putBool(PREFS_PANIC_KEY, g_panicEncrypted);
  g_prefs.end();
}

// Reversible visual masking to quickly hide screen content.
// This is not cryptographic encryption: it is only a "panic" screen.
// Обратимая визуальная маскировка для быстрого сокрытия содержимого на экране.
// Это не криптографическое шифрование: служит только для «паники».
String obfuscateText(const String& input, bool enabled) {
  if (!enabled) return input;
  String out;
  out.reserve(input.length());
  static const char noise[] = "#%@!$&*+?~=/\\";
  const size_t noiseLen = sizeof(noise) - 1;
  for (size_t i = 0; i < input.length(); i++) {
    char c = input[i];
    if (c == '\n' || c == '\r') {
      out += c;
    } else {
      uint8_t x = static_cast<uint8_t>(c) ^ static_cast<uint8_t>(0x5A + (i * 13));
      out += noise[x % noiseLen];
    }
  }
  return out;
}

String displayTitleForNote(const NoteItem* item) {
  if (!item) return "";
  return obfuscateText(item->title, g_panicEncrypted);
}

void clampSelectedNote() {
  size_t count = storageNoteCount();
  if (count == 0) {
    g_selectedNote = 0;
  } else if (g_selectedNote >= count) {
    g_selectedNote = count - 1;
  }
}

void redrawCurrent() {
  clampSelectedNote();
  if (g_mode == UiMode::LIST) {
    if (storageNoteCount() == 0) {
      uiDrawList(0, 0, "");
    } else {
      const NoteItem* item = storageGetNoteMeta(g_selectedNote);
      uiDrawList(g_selectedNote, storageNoteCount(), displayTitleForNote(item));
    }
  } else if (g_mode == UiMode::READ) {
    size_t maxOffset = uiReaderMaxOffset();
    if (g_scrollOffset > maxOffset) {
      g_scrollOffset = maxOffset;
    }
    uiDrawReader(g_scrollOffset);
  } else if (g_mode == UiMode::AP_EDIT) {
    uiDrawApStatus(AP_SSID, AP_PASS, String(AP_IP), 0);
  }
}

void prepareReaderDisplay() {
  String title = obfuscateText(g_currentTitle, g_panicEncrypted);
  String body = obfuscateText(g_currentBody, g_panicEncrypted);
  // In panic mode show the noise as is, without markup parsing.
  // В режиме паники показываем шум как есть, без разбора разметки.
  uiReaderPrepare(title, body, !g_panicEncrypted);
}

void showNotice(const char* title, const char* message, UiNoticeKind kind,
                uint32_t durationMs = NOTICE_DURATION_MS) {
  uiDrawNotice(String(title), String(message), kind);
  g_noticeActive = true;
  g_noticeUntilMs = millis() + durationMs;
}

void enterReader() {
  const NoteItem* item = storageGetNoteMeta(g_selectedNote);
  if (!item) return;
  String rawBody;
  ReadNoteResult result = storageReadNote(item->filename, rawBody);
  if (result == ReadNoteResult::OK) {
    g_currentFilename = item->filename;
    g_currentTitle = item->title;
    g_currentBody = rawBody;
    g_scrollOffset = 0;
    g_mode = UiMode::READ;
    prepareReaderDisplay();
    redrawCurrent();
    return;
  }

  const char* message = "CANNOT READ NOTE";
  if (result == ReadNoteResult::TOO_LARGE) {
    message = "NOTE TOO LARGE (MAX 16KB)";
  } else if (result == ReadNoteResult::NOT_FOUND) {
    message = "NOTE NOT FOUND";
  }
  showNotice("READ ERROR", message, UiNoticeKind::ERROR);
}

void setPanicEnabled(bool enabled) {
  if (g_panicEncrypted == enabled) return;

  if (enabled) {
    webPortalSetLocked(true);
    if (g_mode == UiMode::AP_EDIT) {
      g_mode = UiMode::LIST;
    }
  } else {
    webPortalSetLocked(false);
  }

  g_panicEncrypted = enabled;
  savePanicState();

  // The reader cache changes (masking/unmasking), so rebuild it.
  // Текст в кэше чтения меняется (маскировка/расшифровка) — готовим его заново.
  if (g_mode == UiMode::READ) {
    prepareReaderDisplay();
  }
  redrawCurrent();
}

void toggleApMode() {
  if (g_mode == UiMode::AP_EDIT) {
    webPortalStop();
    clampSelectedNote();
    g_mode = UiMode::LIST;
    redrawCurrent();
    return;
  }

  if (g_panicEncrypted) {
    showNotice("AP LOCKED", "PANIC MODE IS ACTIVE", UiNoticeKind::ERROR);
    return;
  }

  if (webPortalStart()) {
    g_mode = UiMode::AP_EDIT;
  } else {
    showNotice("AP ERROR", "CANNOT START WI-FI AP", UiNoticeKind::ERROR);
  }
}
} // namespace

void setup() {
  Serial.begin(115200);
  delay(200);

  uiInit();
  uiShowBoot("Mounting LittleFS...");
  buttonsInit();

  g_panicEncrypted = loadPanicState();
  webPortalSetLocked(g_panicEncrypted);

  if (!storageInit()) {
    uiShowBoot("LittleFS error!");
    while (true) {
      delay(1000);
    }
  }

  webPortalInit();
  g_mode = UiMode::LIST;
  redrawCurrent();
}

void loop() {
  const uint32_t now = millis();

  if (g_noticeActive) {
    if (static_cast<int32_t>(now - g_noticeUntilMs) >= 0) {
      g_noticeActive = false;
      redrawCurrent();
    }
    return;
  }

  ButtonEvent ev = buttonsPoll(now, g_panicEncrypted);

  if (ev == ButtonEvent::PANIC_ENCRYPT) {
    if (!g_panicEncrypted) {
      setPanicEnabled(true);
    }
    return;
  }

  if (ev == ButtonEvent::PANIC_DECRYPT) {
    if (g_panicEncrypted) {
      setPanicEnabled(false);
    }
    return;
  }

  if (ev == ButtonEvent::COMBO_AP_TOGGLE) {
    toggleApMode();
    return;
  }

  if (g_mode == UiMode::AP_EDIT) {
    webPortalPoll();
    if (ev == ButtonEvent::MID_LONG) {
      toggleApMode();
    }
    return;
  }

  if (g_mode == UiMode::LIST) {
    size_t count = storageNoteCount();
    if ((ev == ButtonEvent::UP_SHORT || ev == ButtonEvent::UP_HOLD_STEP) && count > 0) {
      g_selectedNote = (g_selectedNote + 1) % count;
      redrawCurrent();
    } else if ((ev == ButtonEvent::DN_SHORT || ev == ButtonEvent::DN_HOLD_STEP) && count > 0) {
      g_selectedNote = (g_selectedNote == 0) ? (count - 1) : (g_selectedNote - 1);
      redrawCurrent();
    } else if (ev == ButtonEvent::MID_SHORT && count > 0) {
      enterReader();
    }
  } else if (g_mode == UiMode::READ) {
    if (ev == ButtonEvent::UP_SHORT) {
      g_scrollOffset = (g_scrollOffset >= TAP_SCROLL_STEP)
                           ? (g_scrollOffset - TAP_SCROLL_STEP)
                           : 0;
      redrawCurrent();
    } else if (ev == ButtonEvent::UP_HOLD_STEP) {
      if (g_scrollOffset > 0) {
        g_scrollOffset -= 1;
        redrawCurrent();
      }
    } else if (ev == ButtonEvent::DN_SHORT) {
      g_scrollOffset += TAP_SCROLL_STEP;
      redrawCurrent();
    } else if (ev == ButtonEvent::DN_HOLD_STEP) {
      g_scrollOffset += 1;
      redrawCurrent();
    } else if (ev == ButtonEvent::MID_LONG) {
      g_mode = UiMode::LIST;
      redrawCurrent();
    }
  }
}
