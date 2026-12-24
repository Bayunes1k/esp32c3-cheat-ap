// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <Arduino.h>
#include <stdint.h>

enum class ButtonEvent : uint8_t {
  NONE = 0,
  UP_SHORT,
  DN_SHORT,
  UP_HOLD_STEP,        // Автоскролл вверх (40 шагов/сек)
  DN_HOLD_STEP,        // Автоскролл вниз (40 шагов/сек)
  MID_SHORT,           // Короткое нажатие средней (выбор/подтверждение)
  MID_LONG,            // Долгое нажатие средней (выход в список/из AP)
  PANIC_ENCRYPT,       // Три быстрых коротких нажатия средней -> маскировка
  PANIC_DECRYPT,       // Верх+низ 2 с, отпустить, затем средняя в течение 3 с
  COMBO_AP_TOGGLE      // Удержание всех трёх кнопок -> Wi-Fi AP
};

void buttonsInit();
ButtonEvent buttonsPoll(uint32_t nowMs, bool panicActive);
