# Third-party notices

[English](THIRD_PARTY_NOTICES.md) | **Русский**

Проект распространяется под GPL-3.0-only (см. `LICENSE`), но использует следующие сторонние компоненты и данные.

## Terminus Font

- **Компонент:** растровый шрифт Terminus 4.49.1 (`ter-u12n.bdf`), на основе которого сгенерирован `src/font_cyrillic.h` (12 px: кириллица, базовый ASCII, дополнительные символы, степени, индексы и греческий алфавит). Символы `∑` и `∏`, отсутствующие в Terminus, нарисованы в проекте вручную (`Copyright (C) 2026 Bayunes1k`, распространяются под OFL-1.1 вместе с остальными данными шрифта). Жирное начертание в прошивке синтетическое (двойная отрисовка со сдвигом на 1 px), отдельный шрифт `ter-u12b.bdf` не используется.
- **Автор:** Dimitar Toshkov Zhekov.
- **Лицензия:** SIL Open Font License, Version 1.1 (OFL-1.1).
- Полный текст лицензии: `licenses/OFL-1.1.txt`.

## Adafruit GFX Library

- **Компонент:** `adafruit/Adafruit GFX Library` (подключается через PlatformIO, в репозитории не хранится).
- **Автор:** Adafruit Industries.
- **Лицензия:** BSD-2-Clause (см. `license.txt` в составе библиотеки).

## Adafruit ST7735 and ST7789 Library

- **Компонент:** `adafruit/Adafruit ST7735 and ST7789 Library` (подключается через PlatformIO, в репозитории не хранится).
- **Автор:** Adafruit Industries (Limor Fried / Ladyada).
- **Лицензия:** MIT (указана в заголовках исходных файлов библиотеки).

## Adafruit BusIO

- **Компонент:** `adafruit/Adafruit BusIO` (транзитивная зависимость Adafruit GFX Library, в репозитории не хранится).
- **Автор:** Adafruit Industries.
- **Лицензия:** MIT (см. `LICENSE` в составе библиотеки).

## ESP32 Arduino Core / ESP-IDF

- **Компоненты:** платформа `espressif32` для PlatformIO, Arduino-ESP32 и ESP-IDF (подключаются через PlatformIO, в репозитории не хранятся).
- **Лицензии:** LGPL-2.1-or-later (Arduino-ESP32), Apache-2.0 (ESP-IDF).

Тексты лицензий сторонних библиотек находятся в их собственных репозиториях и в среде PlatformIO.
