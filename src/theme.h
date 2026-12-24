// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <stdint.h>

// Цветовая схема интерфейса. Меняй значения здесь, чтобы настроить тему.
// Цвета задаются в формате RGB565 через удобную функцию rgb565(r, g, b).

static constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

namespace Theme {

// Общий фон и основной текст
static constexpr uint16_t kBackground = rgb565(0, 0, 0);
static constexpr uint16_t kText       = rgb565(255, 255, 255);
static constexpr uint16_t kMuted      = rgb565(192, 192, 192);
static constexpr uint16_t kSeparator  = rgb565(128, 128, 128);
static constexpr uint16_t kLabel      = rgb565(255, 255, 0);
static constexpr uint16_t kInfo       = rgb565(0, 255, 255);

// Шапки экранов
static constexpr uint16_t kHeaderBootBg      = rgb565(0, 0, 128);
static constexpr uint16_t kHeaderBootFg      = rgb565(0, 255, 255);
static constexpr uint16_t kHeaderListBg      = rgb565(0, 0, 255);
static constexpr uint16_t kHeaderListFg      = rgb565(255, 255, 255);
static constexpr uint16_t kHeaderListEmptyBg = rgb565(128, 0, 0);
static constexpr uint16_t kHeaderListEmptyFg = rgb565(255, 255, 255);
static constexpr uint16_t kHeaderReadBg      = rgb565(0, 0, 255);
static constexpr uint16_t kHeaderReadFg      = rgb565(255, 255, 255);
static constexpr uint16_t kHeaderApBg        = rgb565(255, 0, 255);
static constexpr uint16_t kHeaderApFg        = rgb565(255, 255, 255);

// Список заметок и подвал
static constexpr uint16_t kSelectedText = rgb565(0, 255, 0);
static constexpr uint16_t kEmptyText    = rgb565(255, 255, 0);
static constexpr uint16_t kFooterText   = rgb565(192, 192, 192);

// Статусы, ошибки и прогресс
static constexpr uint16_t kSuccess        = rgb565(0, 255, 0);
static constexpr uint16_t kError          = rgb565(255, 0, 0);
static constexpr uint16_t kWarning        = rgb565(255, 255, 0);
static constexpr uint16_t kProgressBorder = rgb565(192, 192, 192);
static constexpr uint16_t kProgressTrack  = rgb565(48, 48, 48);
static constexpr uint16_t kProgressFill   = rgb565(0, 255, 255);

} // namespace Theme
