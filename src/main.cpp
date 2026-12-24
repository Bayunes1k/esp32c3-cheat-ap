#include <Arduino.h>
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

static constexpr size_t TAP_SCROLL_STEP = 3;

// Обратимая маскировка/шифрование для быстрого сокрытия содержимого на экране
String obfuscateText(const String& input, bool enabled) {
  if (!enabled) return input;
  String out;
  out.reserve(input.length());
  static const char* const noise = "#%@!$&*+?~=/\\";
  for (size_t i = 0; i < input.length(); i++) {
    char c = input[i];
    if (c == '\n' || c == '\r') {
      out += c;
    } else {
      uint8_t x = static_cast<uint8_t>(c) ^ static_cast<uint8_t>(0x5A + (i * 13));
      out += noise[x % 14];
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
    uiDrawReader(
        obfuscateText(g_currentTitle, g_panicEncrypted),
        obfuscateText(g_currentBody, g_panicEncrypted),
        g_scrollOffset);
  } else if (g_mode == UiMode::AP_EDIT) {
    uiDrawApStatus(AP_SSID, AP_PASS, String(AP_IP), 0);
  }
}

void enterReader() {
  const NoteItem* item = storageGetNoteMeta(g_selectedNote);
  if (!item) return;
  String rawBody;
  if (storageReadNote(item->filename, rawBody)) {
    g_currentFilename = item->filename;
    g_currentTitle = item->title;
    g_currentBody = rawBody;
    g_scrollOffset = 0;
    g_mode = UiMode::READ;
    redrawCurrent();
  }
}

void togglePanicEncryption() {
  g_panicEncrypted = !g_panicEncrypted;
  if (g_mode == UiMode::READ && !g_currentFilename.isEmpty()) {
    String fresh;
    if (storageReadNote(g_currentFilename, fresh)) {
      g_currentBody = fresh;
    }
  }
  redrawCurrent();
}

void toggleApMode() {
  if (g_mode == UiMode::AP_EDIT) {
    webPortalStop();
    clampSelectedNote();
    g_mode = UiMode::LIST;
    redrawCurrent();
  } else {
    g_mode = UiMode::AP_EDIT;
    webPortalStart();
  }
}
} // namespace

void setup() {
  Serial.begin(115200);
  delay(200);

  uiInit();
  uiShowBoot("Mounting LittleFS...");
  buttonsInit();

  if (!storageInit()) {
    uiShowBoot("LittleFS error!");
    while (true) {
      delay(1000);
    }
  }

  g_mode = UiMode::LIST;
  redrawCurrent();
}

void loop() {
  const uint32_t now = millis();
  ButtonEvent ev = buttonsPoll(now);

  if (ev == ButtonEvent::COMBO_AP_TOGGLE) {
    toggleApMode();
    return;
  }

  if (ev == ButtonEvent::DOUBLE_PANIC_TOGGLE) {
    togglePanicEncryption();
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
    // Верхняя кнопка (GPIO 1) -> вперёд, нижняя (GPIO 5) -> назад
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
