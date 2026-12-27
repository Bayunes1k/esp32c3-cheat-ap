// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <Arduino.h>

// --- ST7735 display pins (1.77", 128x160 -> 160x128 in rotation 1) ---
// --- Пины дисплея ST7735 (1.77", 128x160 -> в повороте 1 будет 160x128) ---
static constexpr int PIN_TFT_CS   = 7;
static constexpr int PIN_TFT_DC   = 2;   // RS / DC
static constexpr int PIN_TFT_RST  = 3;   // RES
static constexpr int PIN_TFT_SCK  = 4;   // SPI SCK
static constexpr int PIN_TFT_MOSI = 6;   // SPI SDA / MOSI

static constexpr int TFT_WIDTH  = 160;
static constexpr int TFT_HEIGHT = 128;

// --- Clock buttons (active LOW via INPUT_PULLUP) ---
// --- Тактовые кнопки (активный уровень LOW через INPUT_PULLUP) ---
// Physically located top to bottom:
// Физически расположены сверху вниз:
//   GPIO 1 - top: forward in list / scroll up
//   GPIO 0 - middle: select, cancel, exit mode
//   GPIO 5 - bottom: back in list / scroll down
//   GPIO 1 - верхняя: вперёд в списке / скролл вверх
//   GPIO 0 - средняя: выбор, отмена, выход из режима
//   GPIO 5 - нижняя: назад в списке / скролл вниз
static constexpr int PIN_BTN_UP  = 1;
static constexpr int PIN_BTN_MID = 0;
static constexpr int PIN_BTN_DN  = 5;

static constexpr int PIN_LED_ONBOARD = 8;

// --- Button and autoscroll timings (ms) ---
// --- Тайминги кнопок и автоскролла (мс) ---
static constexpr uint32_t BTN_DEBOUNCE_MS          = 35;
static constexpr uint32_t BTN_LONG_PRESS_MS        = 650;
static constexpr uint32_t BTN_HOLD_START_MS        = 350;  // Hold time before smooth scroll starts / Через сколько мс удержания стартует плавный скролл
static constexpr uint32_t BTN_AUTOSCROLL_MS        = 25;   // Fast autoscroll: 40 steps per second / Быстрый автоскролл: 40 шагов в секунду
static constexpr uint32_t BTN_MULTI_CLICK_GAP_MS   = 350;  // Max pause between quick middle-button clicks / Максимальная пауза между быстрыми нажатиями средней кнопки
static constexpr uint32_t BTN_MULTI_CLICK_MAX_PRESS_MS = 400; // Longer presses do not count as part of a triple click / Нажатие длиннее не считается частью тройного клика
static constexpr uint32_t BTN_DECRYPT_HOLD_MS      = 2000; // Top+bottom hold for the first decrypt step / Удержание верхней + нижней для первого этапа расшифровки
static constexpr uint32_t BTN_DECRYPT_CONFIRM_MS   = 3000; // Window to confirm with the middle button / Окно для подтверждения средней кнопкой
static constexpr uint32_t BTN_COMBO_HOLD_MS        = 600;  // Hold all three buttons to enter/exit AP mode / Удержание всех трёх кнопок для входа/выхода из AP

// --- Cheat-sheet storage in LittleFS ---
// --- Хранилище шпаргалок в LittleFS ---
static constexpr const char* NOTES_DIR      = "/notes";
static constexpr size_t MAX_NOTE_BYTES      = 16384;
static constexpr size_t MAX_NOTES_COUNT     = 64;
// CONFIG_LITTLEFS_OBJ_NAME_LEN is 64 bytes including NUL:
// 59 bytes of the title + ".txt" (4 bytes) = 63 bytes.
// Предел CONFIG_LITTLEFS_OBJ_NAME_LEN = 64 байта вместе с NUL:
// 59 байт названия + ".txt" (4 байта) = 63 байта.
static constexpr size_t MAX_NOTE_NAME_BYTES = 59;

// --- Wi-Fi access point mode ---
// --- Режим точки доступа (Wi-Fi AP) ---
static constexpr const char* AP_SSID     = "cheatsheet32";
static constexpr const char* AP_PASS     = "CSheeat32";
static constexpr const char* AP_IP       = "10.0.0.1";
static constexpr const char* AP_GATEWAY  = "10.0.0.1";
static constexpr const char* AP_SUBNET   = "255.255.255.0";
static constexpr uint8_t     AP_CHANNEL  = 6;
static constexpr uint8_t     AP_MAX_CONN = 2;

static constexpr int8_t WIFI_MAX_TX_POWER_RAW = 34;
