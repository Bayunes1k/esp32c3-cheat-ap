// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <Arduino.h>

// --- Пин дисплея ST7735 (1.77", 128x160 -> в повороте 1 будет 160x128) ---
static constexpr int PIN_TFT_CS   = 7;
static constexpr int PIN_TFT_DC   = 2;   // RS / DC
static constexpr int PIN_TFT_RST  = 3;   // RES
static constexpr int PIN_TFT_SCK  = 4;   // SPI SCK
static constexpr int PIN_TFT_MOSI = 6;   // SPI SDA / MOSI

static constexpr int TFT_WIDTH  = 160;
static constexpr int TFT_HEIGHT = 128;

// --- Тактовые кнопки (активный уровень LOW через INPUT_PULLUP) ---
// Физически расположены сверху вниз:
//   GPIO 1 - верхняя: вперёд в списке / скролл вверх
//   GPIO 0 - средняя: выбор, отмена, выход из режима
//   GPIO 5 - нижняя: назад в списке / скролл вниз
static constexpr int PIN_BTN_UP  = 1;
static constexpr int PIN_BTN_MID = 0;
static constexpr int PIN_BTN_DN  = 5;

static constexpr int PIN_LED_ONBOARD = 8;

// --- Тайминги кнопок и автоскролла (мс) ---
static constexpr uint32_t BTN_DEBOUNCE_MS          = 35;
static constexpr uint32_t BTN_LONG_PRESS_MS        = 650;
static constexpr uint32_t BTN_HOLD_START_MS        = 350;  // Через сколько мс удержания стартует плавный скролл
static constexpr uint32_t BTN_AUTOSCROLL_MS        = 25;   // Быстрый автоскролл: 40 шагов в секунду
static constexpr uint32_t BTN_MULTI_CLICK_GAP_MS   = 350;  // Максимальная пауза между быстрыми нажатиями средней кнопки
static constexpr uint32_t BTN_MULTI_CLICK_MAX_PRESS_MS = 400; // Нажатие длиннее не считается частью тройного клика
static constexpr uint32_t BTN_DECRYPT_HOLD_MS      = 2000; // Удержание верхней + нижней для первого этапа расшифровки
static constexpr uint32_t BTN_DECRYPT_CONFIRM_MS   = 3000; // Окно для подтверждения средней кнопкой
static constexpr uint32_t BTN_COMBO_HOLD_MS        = 600;  // Удержание всех трёх кнопок для входа/выхода из AP

// --- Хранилище шпаргалок в LittleFS ---
static constexpr const char* NOTES_DIR      = "/notes";
static constexpr size_t MAX_NOTE_BYTES      = 16384;
static constexpr size_t MAX_NOTES_COUNT     = 64;
// Предел CONFIG_LITTLEFS_OBJ_NAME_LEN = 64 байта вместе с NUL:
// 59 байт названия + ".txt" (4 байта) = 63 байта.
static constexpr size_t MAX_NOTE_NAME_BYTES = 59;

// --- Режим точки доступа (Wi-Fi AP) ---
static constexpr const char* AP_SSID     = "cheatsheet32";
static constexpr const char* AP_PASS     = "CSheeat32";
static constexpr const char* AP_IP       = "10.0.0.1";
static constexpr const char* AP_GATEWAY  = "10.0.0.1";
static constexpr const char* AP_SUBNET   = "255.255.255.0";
static constexpr uint8_t     AP_CHANNEL  = 6;
static constexpr uint8_t     AP_MAX_CONN = 2;

static constexpr int8_t WIFI_MAX_TX_POWER_RAW = 34;
