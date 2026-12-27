# Third-party notices

**English** | [Русский](THIRD_PARTY_NOTICES.ru.md)

This project is distributed under GPL-3.0-only (see `LICENSE`) and uses the following third-party components and data.

## Terminus Font

- **Component:** bitmap font Terminus 4.49.1 (`ter-u12n.bdf`), used to generate `src/font_cyrillic.h` (12 px: Cyrillic, basic ASCII, additional symbols, superscripts, subscripts and the Greek alphabet). Symbols `∑` and `∏`, which are missing from Terminus, are drawn by hand in this project (`Copyright (C) 2026 Bayunes1k`, distributed under OFL-1.1 together with the rest of the font data). Bold in the firmware is synthetic (double drawing with a 1 px shift); the separate `ter-u12b.bdf` font is not used.
- **Author:** Dimitar Toshkov Zhekov.
- **License:** SIL Open Font License, Version 1.1 (OFL-1.1).
- Full license text: `licenses/OFL-1.1.txt`.

## Adafruit GFX Library

- **Component:** `adafruit/Adafruit GFX Library` (installed through PlatformIO, not stored in this repository).
- **Author:** Adafruit Industries.
- **License:** BSD-2-Clause (see `license.txt` in the library).

## Adafruit ST7735 and ST7789 Library

- **Component:** `adafruit/Adafruit ST7735 and ST7789 Library` (installed through PlatformIO, not stored in this repository).
- **Author:** Adafruit Industries (Limor Fried / Ladyada).
- **License:** MIT (stated in the library source headers).

## Adafruit BusIO

- **Component:** `adafruit/Adafruit BusIO` (transitive dependency of Adafruit GFX Library, not stored in this repository).
- **Author:** Adafruit Industries.
- **License:** MIT (see `LICENSE` in the library).

## ESP32 Arduino Core / ESP-IDF

- **Components:** the `espressif32` platform for PlatformIO, Arduino-ESP32 and ESP-IDF (installed through PlatformIO, not stored in this repository).
- **Licenses:** LGPL-2.1-or-later (Arduino-ESP32), Apache-2.0 (ESP-IDF).

The license texts of third-party libraries are available in their own repositories and in the PlatformIO environment.
