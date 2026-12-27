// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#include "input_buttons.h"
#include "config.h"

namespace {
struct SingleButton {
  int pin;
  bool rawPressed;
  bool debouncedPressed;
  uint32_t lastDebounceMs;
  uint32_t pressStartMs;
  uint32_t lastAutoScrollMs;
  bool longFired;
  bool autoScrollActive;
  bool consumedBySpecial;
  bool pressHadMulti;
  bool justReleased;
};

SingleButton g_btnUp  = {PIN_BTN_UP,  false, false, 0, 0, 0, false, false, false, false, false};
SingleButton g_btnMid = {PIN_BTN_MID, false, false, 0, 0, 0, false, false, false, false, false};
SingleButton g_btnDn  = {PIN_BTN_DN,  false, false, 0, 0, 0, false, false, false, false, false};

// All-three-button combo (AP).
// Комбинация всех трёх кнопок (AP).
bool g_comboArmed  = false;
bool g_comboAllHeld = false;
uint32_t g_comboStartMs = 0;
bool g_comboFired  = false;

// Triple-click detection for the middle button.
// Распознавание тройного клика средней кнопкой.
uint8_t g_midClickCount = 0;
uint32_t g_midLastReleaseMs = 0;
bool g_midPending = false;

// Two-step decrypt: hold top+bottom, then short middle press.
// Двухэтапная расшифровка: удержание верх+низ, затем короткая средняя.
bool g_decryptChordActive = false;
bool g_decryptChordQualified = false;
uint32_t g_decryptChordStartMs = 0;
bool g_decryptArmed = false;
uint32_t g_decryptArmedUntilMs = 0;

// Small queue so simultaneous button releases are not lost.
// Небольшая очередь, чтобы одновременные отпускания кнопок не терялись.
static constexpr uint8_t EVENT_QUEUE_SIZE = 12;
ButtonEvent g_eventQueue[EVENT_QUEUE_SIZE];
uint8_t g_eventHead = 0;
uint8_t g_eventTail = 0;

void resetButton(SingleButton& b) {
  b.rawPressed = false;
  b.debouncedPressed = false;
  b.lastDebounceMs = 0;
  b.pressStartMs = 0;
  b.lastAutoScrollMs = 0;
  b.longFired = false;
  b.autoScrollActive = false;
  b.consumedBySpecial = false;
  b.pressHadMulti = false;
  b.justReleased = false;
}

void resetMidClicks() {
  g_midClickCount = 0;
  g_midLastReleaseMs = 0;
  g_midPending = false;
}

void resetCombo() {
  g_comboArmed = false;
  g_comboAllHeld = false;
  g_comboStartMs = 0;
  g_comboFired = false;
}

void resetDecrypt() {
  g_decryptChordActive = false;
  g_decryptChordQualified = false;
  g_decryptChordStartMs = 0;
  g_decryptArmed = false;
  g_decryptArmedUntilMs = 0;
}

void pushEvent(ButtonEvent ev) {
  if (ev == ButtonEvent::NONE) return;
  uint8_t next = static_cast<uint8_t>((g_eventTail + 1) % EVENT_QUEUE_SIZE);
  if (next == g_eventHead) return; // queue full — extremely unlikely / очередь заполнена — крайне маловероятно
  g_eventQueue[g_eventTail] = ev;
  g_eventTail = next;
}

ButtonEvent popEvent() {
  if (g_eventHead == g_eventTail) return ButtonEvent::NONE;
  ButtonEvent ev = g_eventQueue[g_eventHead];
  g_eventHead = static_cast<uint8_t>((g_eventHead + 1) % EVENT_QUEUE_SIZE);
  return ev;
}

void updateSingle(SingleButton& b, uint32_t nowMs) {
  bool reading = (digitalRead(b.pin) == LOW);
  if (reading != b.rawPressed) {
    b.rawPressed = reading;
    b.lastDebounceMs = nowMs;
  }

  if ((nowMs - b.lastDebounceMs) >= BTN_DEBOUNCE_MS &&
      b.debouncedPressed != b.rawPressed) {
    b.debouncedPressed = b.rawPressed;
    if (b.debouncedPressed) {
      b.pressStartMs = nowMs;
      b.lastAutoScrollMs = nowMs;
      b.longFired = false;
      b.autoScrollActive = false;
      b.consumedBySpecial = false;
      b.pressHadMulti = false;
    } else {
      b.justReleased = true;
    }
  }
}
} // namespace

void buttonsInit() {
  pinMode(PIN_BTN_UP, INPUT_PULLUP);
  pinMode(PIN_BTN_MID, INPUT_PULLUP);
  pinMode(PIN_BTN_DN, INPUT_PULLUP);

  resetButton(g_btnUp);
  resetButton(g_btnMid);
  resetButton(g_btnDn);
  resetCombo();
  resetMidClicks();
  resetDecrypt();

  g_eventHead = 0;
  g_eventTail = 0;
}

ButtonEvent buttonsPoll(uint32_t nowMs, bool panicActive) {
  updateSingle(g_btnUp, nowMs);
  updateSingle(g_btnMid, nowMs);
  updateSingle(g_btnDn, nowMs);

  const bool u = g_btnUp.debouncedPressed;
  const bool m = g_btnMid.debouncedPressed;
  const bool d = g_btnDn.debouncedPressed;
  const int pressedCount = (u ? 1 : 0) + (m ? 1 : 0) + (d ? 1 : 0);

  if (pressedCount >= 2) {
    if (u) g_btnUp.pressHadMulti = true;
    if (m) g_btnMid.pressHadMulti = true;
    if (d) g_btnDn.pressHadMulti = true;
  }

  if (!panicActive) {
    resetDecrypt();
  }

  // --- All-three-button combo: Wi-Fi AP ---
  // --- Комбинация всех трёх кнопок: Wi-Fi AP ---
  if (pressedCount >= 2) {
    if (!g_comboArmed) {
      g_comboArmed = true;
      g_comboAllHeld = false;
      g_comboFired = false;
      resetMidClicks();
    }
    if (u && m && d) {
      // The 0.6 s timer starts only when all three buttons are pressed.
      // Отсчёт 0,6 с начинается только когда нажаты все три кнопки.
      if (!g_comboAllHeld) {
        g_comboAllHeld = true;
        g_comboStartMs = nowMs;
      }
      if (!g_comboFired &&
          (nowMs - g_comboStartMs) >= BTN_COMBO_HOLD_MS) {
        g_comboFired = true;
        g_btnUp.consumedBySpecial = true;
        g_btnMid.consumedBySpecial = true;
        g_btnDn.consumedBySpecial = true;
        resetMidClicks();
        pushEvent(ButtonEvent::COMBO_AP_TOGGLE);
      }
    } else {
      g_comboAllHeld = false;
    }
  } else if (pressedCount == 0) {
    resetCombo();
  }

  // --- Two-step decrypt (panic mode only) ---
  // --- Двухэтапная расшифровка (только в режиме паники) ---
  if (panicActive) {
    if (g_decryptChordActive) {
      if (u && d && !m) {
        if ((nowMs - g_decryptChordStartMs) >= BTN_DECRYPT_HOLD_MS) {
          g_decryptChordQualified = true;
        }
        g_btnUp.consumedBySpecial = true;
        g_btnDn.consumedBySpecial = true;
      } else if (!u && !d && !m) {
        bool arm = g_decryptChordQualified;
        g_decryptChordActive = false;
        g_decryptChordQualified = false;
        if (arm) {
          g_decryptArmed = true;
          g_decryptArmedUntilMs = nowMs + BTN_DECRYPT_CONFIRM_MS;
          resetMidClicks();
        }
      } else if (m) {
        // Middle pressed before both side buttons are released — cancel.
        // Средняя нажата до того, как отпущены обе боковые — отменяем.
        g_decryptChordActive = false;
        g_decryptChordQualified = false;
      } else {
        // One of the side buttons was released. If 2 s were not reached,
        // cancel the combo; if reached, wait for the other release.
        // Одна из боковых уже отпущена. Если 2 секунды ещё не набраны —
        // комбинация отменяется; если набраны — ждём отпускания второй.
        if (g_decryptChordQualified) {
          if (u) g_btnUp.consumedBySpecial = true;
          if (d) g_btnDn.consumedBySpecial = true;
        } else {
          g_decryptChordActive = false;
          g_decryptChordQualified = false;
        }
      }
    } else if (u && d && !m && !g_decryptArmed) {
      g_decryptChordActive = true;
      g_decryptChordStartMs = nowMs;
      g_decryptChordQualified = false;
      g_btnUp.consumedBySpecial = true;
      g_btnDn.consumedBySpecial = true;
      resetMidClicks();
    }

    if (g_decryptArmed &&
        static_cast<int32_t>(nowMs - g_decryptArmedUntilMs) >= 0) {
      g_decryptArmed = false;
    }
  }

  // --- Long press of the middle button ---
  // --- Долгое нажатие средней кнопки ---
  if (m && !g_btnMid.consumedBySpecial && !g_btnMid.longFired &&
      !g_comboArmed && pressedCount == 1) {
    if ((nowMs - g_btnMid.pressStartMs) >= BTN_LONG_PRESS_MS) {
      g_btnMid.longFired = true;
      g_btnMid.consumedBySpecial = true;
      g_decryptArmed = false;
      resetMidClicks();
      pushEvent(ButtonEvent::MID_LONG);
    }
  }

  // --- Middle release: triple click / confirmation / MID_SHORT ---
  // --- Отпускание средней кнопки: тройной клик / подтверждение / MID_SHORT ---
  if (g_btnMid.justReleased) {
    g_btnMid.justReleased = false;
    uint32_t duration = nowMs - g_btnMid.pressStartMs;
    bool suppressed = g_btnMid.consumedBySpecial || g_btnMid.longFired ||
                      g_btnMid.pressHadMulti || g_comboArmed;
    bool confirmDecrypt = g_decryptArmed && !suppressed &&
                          duration < BTN_LONG_PRESS_MS;

    g_btnMid.consumedBySpecial = false;
    g_btnMid.longFired = false;
    g_btnMid.pressHadMulti = false;

    if (suppressed) {
      resetMidClicks();
    } else if (confirmDecrypt) {
      g_decryptArmed = false;
      resetMidClicks();
      pushEvent(ButtonEvent::PANIC_DECRYPT);
    } else if (duration <= BTN_MULTI_CLICK_MAX_PRESS_MS) {
      if (g_midClickCount > 0 &&
          (nowMs - g_midLastReleaseMs) > BTN_MULTI_CLICK_GAP_MS) {
        resetMidClicks();
      }
      g_midClickCount++;
      g_midLastReleaseMs = nowMs;
      if (g_midClickCount >= 3) {
        g_midClickCount = 0;
        g_midPending = false;
        pushEvent(ButtonEvent::PANIC_ENCRYPT);
      } else {
        g_midPending = true;
      }
    } else {
      resetMidClicks();
      pushEvent(ButtonEvent::MID_SHORT);
    }
  }

  // --- Emit a single middle click after the triple-click window ---
  // --- Одиночное среднее нажатие выдаём после окна тройного клика ---
  if (g_midPending && !m && g_midClickCount > 0 &&
      (nowMs - g_midLastReleaseMs) >= BTN_MULTI_CLICK_GAP_MS) {
    bool single = (g_midClickCount == 1);
    resetMidClicks();
    if (single) {
      pushEvent(ButtonEvent::MID_SHORT);
    }
  }

  // --- Top button: autoscroll while held ---
  // --- Верхняя кнопка: автоскролл при удержании ---
  if (u && !d && !m && !g_btnUp.consumedBySpecial && !g_comboArmed &&
      !g_btnUp.pressHadMulti) {
    if ((nowMs - g_btnUp.pressStartMs) >= BTN_HOLD_START_MS) {
      g_btnUp.autoScrollActive = true;
      if ((nowMs - g_btnUp.lastAutoScrollMs) >= BTN_AUTOSCROLL_MS) {
        g_btnUp.lastAutoScrollMs = nowMs;
        pushEvent(ButtonEvent::UP_HOLD_STEP);
      }
    }
  }
  if (g_btnUp.justReleased) {
    g_btnUp.justReleased = false;
    bool emit = !g_btnUp.consumedBySpecial && !g_btnUp.autoScrollActive &&
                !g_comboArmed && !g_btnUp.pressHadMulti;
    g_btnUp.consumedBySpecial = false;
    g_btnUp.autoScrollActive = false;
    g_btnUp.pressHadMulti = false;
    if (emit) pushEvent(ButtonEvent::UP_SHORT);
  }

  // --- Bottom button: autoscroll while held ---
  // --- Нижняя кнопка: автоскролл при удержании ---
  if (d && !u && !m && !g_btnDn.consumedBySpecial && !g_comboArmed &&
      !g_btnDn.pressHadMulti) {
    if ((nowMs - g_btnDn.pressStartMs) >= BTN_HOLD_START_MS) {
      g_btnDn.autoScrollActive = true;
      if ((nowMs - g_btnDn.lastAutoScrollMs) >= BTN_AUTOSCROLL_MS) {
        g_btnDn.lastAutoScrollMs = nowMs;
        pushEvent(ButtonEvent::DN_HOLD_STEP);
      }
    }
  }
  if (g_btnDn.justReleased) {
    g_btnDn.justReleased = false;
    bool emit = !g_btnDn.consumedBySpecial && !g_btnDn.autoScrollActive &&
                !g_comboArmed && !g_btnDn.pressHadMulti;
    g_btnDn.consumedBySpecial = false;
    g_btnDn.autoScrollActive = false;
    g_btnDn.pressHadMulti = false;
    if (emit) pushEvent(ButtonEvent::DN_SHORT);
  }

  return popEvent();
}
