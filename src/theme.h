// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <stdint.h>

// Палитра интерфейса TFT (160x128).
//
// Как менять тему:
//   - Цвет задаётся функцией rgb565(r, g, b), где r, g, b — обычные компоненты
//     RGB в диапазоне 0..255. Функция сама переводит их в формат RGB565,
//     который понимает дисплей ST7735.
//   - Меняй значения справа от знака "=" и пересобирай прошивку (pio run).
//   - Префикс k в именах — сокращение от "konstanta" (константа), то есть
//     просто соглашение об именовании. Смысл несёт слово после k.
//
// Важно: прозрачности нет. Текст рисуется поверх фона того экрана, где он
// выводится, поэтому для шапок отдельно заданы пары "фон / цвет текста".

static constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

namespace Theme {

// --- Общие цвета ---
// Основной фон всех экранов (между шапкой и подвалом, а в чтении — весь экран).
static constexpr uint16_t kBackground = rgb565(0, 0, 0);

// Основной цвет текста: текст заметки, значения полей на экране AP,
// имя файла на экране сохранения, а также текст шапок, где фон задаётся
// статусом (экран SAVED/SAVE ERROR и уведомления).
static constexpr uint16_t kText = rgb565(255, 255, 255);

// Цвет горизонтальной линии-разделителя над подвалом в списке и на экране AP.
static constexpr uint16_t kSeparator = rgb565(128, 128, 128);

// Подписи полей на экране Wi-Fi AP: "SSID:", "PASS:", "IP:", "Clients:".
static constexpr uint16_t kLabel = rgb565(255, 255, 0);

// Информационный цвет: процент под прогресс-баром сохранения и текст
// информационных уведомлений (UiNoticeKind::INFO).
static constexpr uint16_t kInfo = rgb565(255, 0, 120);

// Цвет inline-кода в заметках (`код`). Обычный текст, жирный текст и
// заголовки Markdown остаются цвета kText.
static constexpr uint16_t kCode = rgb565(255, 0, 120);

// --- Шапки экранов (фон / цвет текста) ---
// Экран загрузки: "CHEAT-SHEET C3" и строка статуса загрузки.
static constexpr uint16_t kHeaderBootBg = rgb565(0, 0, 128);
static constexpr uint16_t kHeaderBootFg = rgb565(0, 255, 255);

// Список заметок, когда заметки есть: "NOTES (i/N)".
static constexpr uint16_t kHeaderListBg = rgb565(0, 0, 255);
static constexpr uint16_t kHeaderListFg = rgb565(255, 255, 255);

// Список заметок, когда заметок нет: "NOTES (0/0)" (тёмно-красный фон).
static constexpr uint16_t kHeaderListEmptyBg = rgb565(128, 0, 0);
static constexpr uint16_t kHeaderListEmptyFg = rgb565(255, 255, 255);

// Режим чтения: имя заметки слева и счётчик строк "N/M" справа.
static constexpr uint16_t kHeaderReadBg = rgb565(0, 0, 255);
static constexpr uint16_t kHeaderReadFg = rgb565(255, 255, 255);

// Экран Wi-Fi AP ("WI-FI AP EDITOR") и экран прогресса сохранения ("SAVING NOTE").
static constexpr uint16_t kHeaderApBg = rgb565(255, 0, 255);
static constexpr uint16_t kHeaderApFg = rgb565(255, 255, 255);

// --- Список заметок и подвал ---
// Название выбранной заметки в списке (зелёный текст с префиксом ">").
static constexpr uint16_t kSelectedText = rgb565(0, 255, 0);

// Надпись "No .txt notes" в пустом списке.
static constexpr uint16_t kEmptyText = rgb565(255, 255, 0);

// Текст подвала: "Free X.XXMB Used N%" в списке и "COMBO/MID: EXIT AP" на экране AP.
static constexpr uint16_t kFooterText = rgb565(192, 192, 192);

// --- Статусы, ошибки и прогресс ---
// Успех: заголовок/текст экрана "SAVED" и успешные уведомления.
static constexpr uint16_t kSuccess = rgb565(0, 255, 0);

// Ошибка: заголовок/текст экрана "SAVE ERROR" и красные уведомления
// ("READ ERROR", "AP LOCKED", "AP ERROR").
static constexpr uint16_t kError = rgb565(255, 0, 0);

// Рамка прогресс-бара сохранения.
static constexpr uint16_t kProgressBorder = rgb565(192, 192, 192);

// Незаполненная дорожка внутри прогресс-бара.
static constexpr uint16_t kProgressTrack = rgb565(48, 48, 48);

// Заполненная часть прогресс-бара.
static constexpr uint16_t kProgressFill = rgb565(0, 255, 255);

} // namespace Theme
