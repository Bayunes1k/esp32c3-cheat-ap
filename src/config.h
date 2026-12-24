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
// Верхняя = GPIO 1, Средняя = GPIO 0, Нижняя = GPIO 5
static constexpr int PIN_BTN_UP  = 1;  // Верхняя кнопка
static constexpr int PIN_BTN_MID = 0;  // Средняя кнопка
static constexpr int PIN_BTN_DN  = 5;  // Нижняя кнопка

static constexpr int PIN_LED_ONBOARD = 8;

// --- Тайминги кнопок и автоскролла (мс) ---
static constexpr uint32_t BTN_DEBOUNCE_MS     = 35;
static constexpr uint32_t BTN_LONG_PRESS_MS   = 650;
static constexpr uint32_t BTN_HOLD_START_MS   = 350;  // Через сколько мс удержания стартует плавный скролл
static constexpr uint32_t BTN_AUTOSCROLL_MS   = 25;  // 4 строки в секунду (1000 / 4 = 250 мс)
static constexpr uint32_t BTN_DOUBLE_TAP_MS   = 450;  // Окно двойного тапа (верхняя + нижняя)
static constexpr uint32_t BTN_COMBO_WINDOW_MS = 180;
static constexpr uint32_t BTN_COMBO_HOLD_MS   = 600;

// --- Хранилище шпаргалок в LittleFS ---
static constexpr const char* NOTES_DIR      = "/notes";
static constexpr const char* WEB_INDEX_PATH = "/index.html";
static constexpr size_t MAX_NOTE_BYTES      = 16384;
static constexpr size_t MAX_NOTES_COUNT     = 64;

// --- Режим точки доступа (Wi-Fi AP) ---
static constexpr const char* AP_SSID     = "cheetsheet32";
static constexpr const char* AP_PASS     = "CSheet32";
static constexpr const char* AP_IP       = "10.0.0.1";
static constexpr const char* AP_GATEWAY  = "10.0.0.1";
static constexpr const char* AP_SUBNET   = "255.255.255.0";
static constexpr uint8_t     AP_CHANNEL  = 6;
static constexpr uint8_t     AP_MAX_CONN = 2;

static constexpr int8_t WIFI_MAX_TX_POWER_RAW = 34;
