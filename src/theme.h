// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <stdint.h>

// TFT UI palette (160x128).
// Палитра интерфейса TFT (160x128).
//
// How to change the theme:
// Как менять тему:
//   - A color is defined by rgb565(r, g, b), where r, g, b are normal RGB
//     components in the 0..255 range. The function converts them to RGB565,
//     which the ST7735 display understands.
//   - Цвет задаётся функцией rgb565(r, g, b), где r, g, b — обычные компоненты
//     RGB в диапазоне 0..255. Функция сама переводит их в формат RGB565,
//     который понимает дисплей ST7735.
//   - Change the values to the right of "=" and rebuild the firmware (pio run).
//   - Меняй значения справа от знака "=" и пересобирай прошивку (pio run).
//   - The k prefix in names stands for "konstanta" (constant); it is just a
//     naming convention. The meaning is carried by the word after k.
//   - Префикс k в именах — сокращение от "konstanta" (константа), то есть
//     просто соглашение об именовании. Смысл несёт слово после k.
//
// Important: there is no transparency. Text is drawn over the background of
// the screen where it is shown, so headers define explicit "background / text
// color" pairs.
// Важно: прозрачности нет. Текст рисуется поверх фона того экрана, где он
// выводится, поэтому для шапок отдельно заданы пары "фон / цвет текста".

static constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

namespace Theme {

// --- Common colors ---
// --- Общие цвета ---
// Main background of all screens (between header and footer; in reader mode —
// the whole screen).
// Основной фон всех экранов (между шапкой и подвалом, а в чтении — весь экран).
static constexpr uint16_t kBackground = rgb565(0, 0, 0);

// Main text color: note text, field values on the AP screen, the file name on
// the save screen, and header text where the background is defined by status
// (SAVED/SAVE ERROR screen and notices).
// Основной цвет текста: текст заметки, значения полей на экране AP,
// имя файла на экране сохранения, а также текст шапок, где фон задаётся
// статусом (экран SAVED/SAVE ERROR и уведомления).
static constexpr uint16_t kText = rgb565(255, 255, 255);

// Horizontal separator line above the footer in the list and AP screens.
// Цвет горизонтальной линии-разделителя над подвалом в списке и на экране AP.
static constexpr uint16_t kSeparator = rgb565(128, 128, 128);

// Field labels on the Wi-Fi AP screen: "SSID:", "PASS:", "IP:", "Clients:".
// Подписи полей на экране Wi-Fi AP: "SSID:", "PASS:", "IP:", "Clients:".
static constexpr uint16_t kLabel = rgb565(255, 255, 0);

// Info color: percentage under the save progress bar and informational notice
// text (UiNoticeKind::INFO).
// Информационный цвет: процент под прогресс-баром сохранения и текст
// информационных уведомлений (UiNoticeKind::INFO).
static constexpr uint16_t kInfo = rgb565(255, 0, 120);

// Inline code color in notes (`code`). Regular text, bold text and Markdown
// headings remain kText.
// Цвет inline-кода в заметках (`код`). Обычный текст, жирный текст и
// заголовки Markdown остаются цвета kText.
static constexpr uint16_t kCode = rgb565(255, 0, 120);

// --- Screen headers (background / text color) ---
// --- Шапки экранов (фон / цвет текста) ---
// Boot screen: "CHEAT-SHEET C3" and the boot status line.
// Экран загрузки: "CHEAT-SHEET C3" и строка статуса загрузки.
static constexpr uint16_t kHeaderBootBg = rgb565(0, 0, 128);
static constexpr uint16_t kHeaderBootFg = rgb565(0, 255, 255);

// Notes list when notes exist: "NOTES (i/N)".
// Список заметок, когда заметки есть: "NOTES (i/N)".
static constexpr uint16_t kHeaderListBg = rgb565(0, 0, 255);
static constexpr uint16_t kHeaderListFg = rgb565(255, 255, 255);

// Notes list when there are no notes: "NOTES (0/0)" (dark red background).
// Список заметок, когда заметок нет: "NOTES (0/0)" (тёмно-красный фон).
static constexpr uint16_t kHeaderListEmptyBg = rgb565(128, 0, 0);
static constexpr uint16_t kHeaderListEmptyFg = rgb565(255, 255, 255);

// Reader mode: note name on the left and line counter "N/M" on the right.
// Режим чтения: имя заметки слева и счётчик строк "N/M" справа.
static constexpr uint16_t kHeaderReadBg = rgb565(0, 0, 255);
static constexpr uint16_t kHeaderReadFg = rgb565(255, 255, 255);

// Wi-Fi AP screen ("WI-FI AP EDITOR") and save progress screen ("SAVING NOTE").
// Экран Wi-Fi AP ("WI-FI AP EDITOR") и экран прогресса сохранения ("SAVING NOTE").
static constexpr uint16_t kHeaderApBg = rgb565(255, 0, 255);
static constexpr uint16_t kHeaderApFg = rgb565(255, 255, 255);

// --- Notes list and footer ---
// --- Список заметок и подвал ---
// Selected note title in the list (green text with a ">" prefix).
// Название выбранной заметки в списке (зелёный текст с префиксом ">").
static constexpr uint16_t kSelectedText = rgb565(0, 255, 0);

// "No .txt notes" text in an empty list.
// Надпись "No .txt notes" в пустом списке.
static constexpr uint16_t kEmptyText = rgb565(255, 255, 0);

// Footer text: "Free X.XXMB Used N%" in the list and "COMBO/MID: EXIT AP" on
// the AP screen.
// Текст подвала: "Free X.XXMB Used N%" в списке и "COMBO/MID: EXIT AP" на экране AP.
static constexpr uint16_t kFooterText = rgb565(192, 192, 192);

// --- Statuses, errors and progress ---
// --- Статусы, ошибки и прогресс ---
// Success: "SAVED" screen header/text and success notices.
// Успех: заголовок/текст экрана "SAVED" и успешные уведомления.
static constexpr uint16_t kSuccess = rgb565(0, 255, 0);

// Error: "SAVE ERROR" screen header/text and red notices
// ("READ ERROR", "AP LOCKED", "AP ERROR").
// Ошибка: заголовок/текст экрана "SAVE ERROR" и красные уведомления
// ("READ ERROR", "AP LOCKED", "AP ERROR").
static constexpr uint16_t kError = rgb565(255, 0, 0);

// Save progress bar border.
// Рамка прогресс-бара сохранения.
static constexpr uint16_t kProgressBorder = rgb565(192, 192, 192);

// Unfilled progress bar track.
// Незаполненная дорожка внутри прогресс-бара.
static constexpr uint16_t kProgressTrack = rgb565(48, 48, 48);

// Filled part of the progress bar.
// Заполненная часть прогресс-бара.
static constexpr uint16_t kProgressFill = rgb565(0, 255, 255);

} // namespace Theme
