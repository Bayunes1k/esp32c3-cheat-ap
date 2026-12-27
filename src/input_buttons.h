// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <Arduino.h>
#include <stdint.h>

enum class ButtonEvent : uint8_t {
  NONE = 0,
  UP_SHORT,
  DN_SHORT,
  UP_HOLD_STEP,        // Autoscroll up (40 steps/sec) / Автоскролл вверх (40 шагов/сек)
  DN_HOLD_STEP,        // Autoscroll down (40 steps/sec) / Автоскролл вниз (40 шагов/сек)
  MID_SHORT,           // Short middle click (select/confirm) / Короткое нажатие средней (выбор/подтверждение)
  MID_LONG,            // Long middle press (back to list/exit AP) / Долгое нажатие средней (выход в список/из AP)
  PANIC_ENCRYPT,       // Three quick short middle clicks -> masking / Три быстрых коротких нажатия средней -> маскировка
  PANIC_DECRYPT,       // Top+bottom for 2 s, release, then middle within 3 s / Верх+низ 2 с, отпустить, затем средняя в течение 3 с
  COMBO_AP_TOGGLE      // Hold all three buttons -> Wi-Fi AP / Удержание всех трёх кнопок -> Wi-Fi AP
};

void buttonsInit();
ButtonEvent buttonsPoll(uint32_t nowMs, bool panicActive);
