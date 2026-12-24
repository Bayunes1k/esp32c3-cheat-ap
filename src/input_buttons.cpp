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
};

SingleButton g_btnUp  = {PIN_BTN_UP,  false, false, 0, 0, 0, false, false, false};
SingleButton g_btnMid = {PIN_BTN_MID, false, false, 0, 0, 0, false, false, false};
SingleButton g_btnDn  = {PIN_BTN_DN,  false, false, 0, 0, 0, false, false, false};

bool g_comboArmed     = false;
uint32_t g_comboStartMs = 0;
bool g_comboFired     = false;

uint8_t g_doubleTapCount  = 0;
uint32_t g_firstTapTimeMs = 0;
bool g_bothWerePressed    = false;

void updateSingle(SingleButton& b, uint32_t nowMs) {
  bool reading = (digitalRead(b.pin) == LOW);
  if (reading != b.rawPressed) {
    b.rawPressed = reading;
    b.lastDebounceMs = nowMs;
  }

  if ((nowMs - b.lastDebounceMs) >= BTN_DEBOUNCE_MS) {
    if (b.debouncedPressed != b.rawPressed) {
      b.debouncedPressed = b.rawPressed;
      if (b.debouncedPressed) {
        b.pressStartMs = nowMs;
        b.lastAutoScrollMs = nowMs;
        b.longFired = false;
        b.autoScrollActive = false;
        b.consumedBySpecial = false;
      }
    }
  }
}

void resetCombo() {
  g_comboArmed = false;
  g_comboStartMs = 0;
  g_comboFired = false;
}
} // namespace

void buttonsInit() {
  pinMode(PIN_BTN_UP,  INPUT_PULLUP);
  pinMode(PIN_BTN_MID, INPUT_PULLUP);
  pinMode(PIN_BTN_DN,  INPUT_PULLUP);
  resetCombo();
  g_doubleTapCount = 0;
  g_firstTapTimeMs = 0;
  g_bothWerePressed = false;
}

ButtonEvent buttonsPoll(uint32_t nowMs) {
  updateSingle(g_btnUp, nowMs);
  updateSingle(g_btnMid, nowMs);
  updateSingle(g_btnDn, nowMs);

  const bool u = g_btnUp.debouncedPressed;
  const bool m = g_btnMid.debouncedPressed;
  const bool d = g_btnDn.debouncedPressed;
  const int pressedCount = (u ? 1 : 0) + (m ? 1 : 0) + (d ? 1 : 0);

  // Сбрасываем окно двойного тапа по таймауту
  if (g_doubleTapCount > 0 && (nowMs - g_firstTapTimeMs) > BTN_DOUBLE_TAP_MS) {
    g_doubleTapCount = 0;
    g_firstTapTimeMs = 0;
  }

  // Двойное одновременное нажатие верхней (GPIO 1) и нижней (GPIO 5) кнопок
  if (u && d && !m) {
    if (!g_bothWerePressed) {
      g_bothWerePressed = true;
      if (g_doubleTapCount == 0) {
        g_doubleTapCount = 1;
        g_firstTapTimeMs = nowMs;
      } else if ((nowMs - g_firstTapTimeMs) <= BTN_DOUBLE_TAP_MS) {
        g_doubleTapCount = 0;
        g_firstTapTimeMs = 0;
        g_btnUp.consumedBySpecial = true;
        g_btnDn.consumedBySpecial = true;
        return ButtonEvent::DOUBLE_PANIC_TOGGLE;
      } else {
        g_doubleTapCount = 1;
        g_firstTapTimeMs = nowMs;
      }
    }
  } else if (!u || !d) {
    g_bothWerePressed = false;
  }

  // Комбинация всех трёх кнопок (AP)
  if (pressedCount >= 2) {
    if (!g_comboArmed) {
      g_comboArmed = true;
      g_comboStartMs = nowMs;
      g_comboFired = false;
    }
    if (u && m && d && !g_comboFired) {
      if ((nowMs - g_comboStartMs) >= BTN_COMBO_HOLD_MS) {
        g_comboFired = true;
        g_btnUp.consumedBySpecial = true;
        g_btnMid.consumedBySpecial = true;
        g_btnDn.consumedBySpecial = true;
        return ButtonEvent::COMBO_AP_TOGGLE;
      }
    }
    if ((nowMs - g_comboStartMs) > (BTN_COMBO_WINDOW_MS + BTN_COMBO_HOLD_MS + 400) && !(u && m && d)) {
      resetCombo();
    }
  } else if (pressedCount == 0) {
    resetCombo();
  }

  if (g_comboFired) {
    if (!u && !m && !d) {
      resetCombo();
      g_btnUp.consumedBySpecial = false;
      g_btnMid.consumedBySpecial = false;
      g_btnDn.consumedBySpecial = false;
    }
    return ButtonEvent::NONE;
  }

  // Средняя кнопка (GPIO 0)
  if (m && !g_btnMid.consumedBySpecial && !g_btnMid.longFired && !u && !d) {
    if ((nowMs - g_btnMid.pressStartMs) >= BTN_LONG_PRESS_MS) {
      g_btnMid.longFired = true;
      return ButtonEvent::MID_LONG;
    }
  }

  static bool prevMid = false;
  if (prevMid && !m) {
    if (!g_btnMid.consumedBySpecial && !g_btnMid.longFired && !g_comboArmed) {
      prevMid = m;
      return ButtonEvent::MID_SHORT;
    }
    g_btnMid.consumedBySpecial = false;
    g_btnMid.longFired = false;
  }
  prevMid = m;

  // Верхняя кнопка (GPIO 1): автоскролл при удержании или короткий тап
  if (u && !d && !m && !g_btnUp.consumedBySpecial) {
    if ((nowMs - g_btnUp.pressStartMs) >= BTN_HOLD_START_MS) {
      g_btnUp.autoScrollActive = true;
      if ((nowMs - g_btnUp.lastAutoScrollMs) >= BTN_AUTOSCROLL_MS) {
        g_btnUp.lastAutoScrollMs = nowMs;
        return ButtonEvent::UP_HOLD_STEP;
      }
    }
  }

  static bool prevUp = false;
  if (prevUp && !u) {
    if (!g_btnUp.consumedBySpecial && !g_btnUp.autoScrollActive && !g_comboArmed) {
      prevUp = u;
      return ButtonEvent::UP_SHORT;
    }
    g_btnUp.consumedBySpecial = false;
    g_btnUp.autoScrollActive = false;
  }
  prevUp = u;

  // Нижняя кнопка (GPIO 5): автоскролл при удержании или короткий тап
  if (d && !u && !m && !g_btnDn.consumedBySpecial) {
    if ((nowMs - g_btnDn.pressStartMs) >= BTN_HOLD_START_MS) {
      g_btnDn.autoScrollActive = true;
      if ((nowMs - g_btnDn.lastAutoScrollMs) >= BTN_AUTOSCROLL_MS) {
        g_btnDn.lastAutoScrollMs = nowMs;
        return ButtonEvent::DN_HOLD_STEP;
      }
    }
  }

  static bool prevDn = false;
  if (prevDn && !d) {
    if (!g_btnDn.consumedBySpecial && !g_btnDn.autoScrollActive && !g_comboArmed) {
      prevDn = d;
      return ButtonEvent::DN_SHORT;
    }
    g_btnDn.consumedBySpecial = false;
    g_btnDn.autoScrollActive = false;
  }
  prevDn = d;

  return ButtonEvent::NONE;
}
