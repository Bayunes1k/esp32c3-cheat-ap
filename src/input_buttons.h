#pragma once

#include <Arduino.h>
#include <stdint.h>

enum class ButtonEvent : uint8_t {
  NONE = 0,
  UP_SHORT,
  DN_SHORT,
  UP_HOLD_STEP,     // Автоскролл вверх (4 строки/сек)
  DN_HOLD_STEP,     // Автоскролл вниз (4 строки/сек)
  MID_SHORT,
  MID_LONG,
  DOUBLE_PANIC_TOGGLE, // Двойной тап верх+низ -> шифрование/маскировка
  COMBO_AP_TOGGLE      // Удержание всех трёх -> Wi-Fi AP
};

void buttonsInit();
ButtonEvent buttonsPoll(uint32_t nowMs);
