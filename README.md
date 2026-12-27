# ESP32-C3 Cheat Sheet

**English** | [Русский](README.ru.md)

![ESP32-C3 Cheat Sheet device in hand](docs/images/hero.jpg)

A pocket electronic cheat sheet built on the **ESP32-C3 SuperMini** with a **ST7735 1.77" (160×128)** display and three tactile buttons. The firmware shows text notes stored in LittleFS, lets you edit them through a built-in Wi-Fi portal, and can quickly mask the screen in "panic" mode.

## Features

- Note list and scrolling reader: Cyrillic, basic ASCII, arrows, markers, math symbols, superscripts and subscripts, Greek letters and box-drawing characters.
- Simple note markup: `**bold**`, `` `code` ``, `#` headings and list markers.
- 9 lines of 21 characters in reader mode, with a line counter in the header.
- Notes stored in LittleFS: up to 64 `.txt` files, up to 16 KB each.
- Built-in web UI in English and Russian: create, edit and delete notes, with save progress. The EN/RU switch is in the page header; on first visit the language is chosen from the browser and then remembered.
- Panic mode: masks screen content and blocks the Wi-Fi AP; the state is saved in NVS and survives reboots.
- One UI font on all TFT screens; colors are defined in `src/theme.h`.

## Controls

The buttons are physically arranged **top to bottom**:

| Button | GPIO | Action |
|---|---|---|
| Top | 1 | Next in list / scroll up |
| Middle | 0 | Select, cancel, exit |
| Bottom | 5 | Previous in list / scroll down |

- **List:** a short press of top/bottom switches notes; middle opens the note.
- **Reader:** top/bottom scroll by 3 lines; hold for fast autoscroll. Long press of middle returns to the list.
- **Wi-Fi AP:** hold all three buttons for ~0.6 s. Exit with the same combo or a long press of middle.
- **Panic (masking):** three quick short presses of the middle button in a row.
- **Unmask:** hold top and bottom together for ~2 s, release, then short press middle within 3 s.
- In panic mode the Wi-Fi AP does not start; if it was active, it closes immediately.

> A single middle click in the list has a ~350 ms delay: the window is needed to distinguish a normal click from a triple click.

## Hardware and wiring

- ESP32-C3 SuperMini (4 MB Flash, no PSRAM)
- ST7735 1.77", 128×160, rotation 1 → 160×128

| Signal | GPIO |
|---|---|
| TFT SCK | 4 |
| TFT MOSI / SDA | 6 |
| TFT RST | 3 |
| TFT DC / RS | 2 |
| TFT CS | 7 |
| Top button | 1 |
| Middle button | 0 |
| Bottom button | 5 |
| Onboard LED | 8 |

The buttons connect to GND and use the internal `INPUT_PULLUP`.

![Wiring diagram: ESP32-C3 SuperMini, ST7735 display and three buttons](docs/images/wiring-diagram.png)

## Gallery

| Front | Notes list |
|---|---|
| ![Device front](docs/images/device-front.jpg) | ![Notes list screen](docs/images/screen-notes.jpg) |
| **Wi-Fi AP screen** | **Device in hand** |
| ![Wi-Fi AP screen](docs/images/screen-wifi-ap.jpg) | ![Device in hand](docs/images/hero.jpg) |
| **Back with battery** | **Back wiring** |
| ![Back with battery](docs/images/device-back-battery.jpg) | ![Back wiring](docs/images/device-back-wiring.jpg) |

## Build and flash

The project uses [PlatformIO](https://platformio.org/) with the Arduino framework:

```bash
# Build
pio run

# Flash firmware only (notes in LittleFS are preserved)
pio run -t upload

# First-time upload / full reflash of the LittleFS image from data/
# WARNING: erases all notes created on the device!
pio run -t uploadfs
```

The web UI is embedded in the firmware, so updating it does not require `uploadfs`. After `upload`, the notes on the device stay in place.

## Wi-Fi portal

1. Enter AP mode (hold all three buttons).
2. Connect to the network:
   - **SSID:** `cheatsheet32`
   - **Password:** `CSheeat32`
3. Open `http://10.0.0.1/` in a browser.

The device screen shows the SSID, password, IP and client count, and during a save it shows write progress and the result. In the web UI, a note name is entered and displayed **without the `.txt` extension** — it is added automatically; names with paths or invalid characters are rejected.

## Notes and limits

- The note title on screen is the **filename without `.txt`**, not the first line of text.
- Maximum note size is **16 KB** in UTF-8.
- Maximum of **64** notes.
- Note name (without `.txt`) is up to **59 bytes** in UTF-8, so the full filename fits the LittleFS limit (63 bytes + terminating NUL).
- The list is sorted by filename.
- When a limit is exceeded, the web UI and the device show a clear error.
- Supported characters: Latin letters, digits, basic punctuation, Russian letters `А–Я`, `а–я`, `Ё`, `ё`, plus:
  - arrows `← ↑ → ↓ ↔ ↕ ⇐ ⇒ ⇔ ⇑ ⇓ ▲ ▼ ◀ ▶` and markers `• ✓ ✔ ✗ ✘ ● ○ ■ ▬ ◆`;
  - math `± × ÷ ≈ ≠ ≤ ≥ ∞ √ ° µ ∈ ∉ ≡ − ∩ ∪ ⊂ ⊃ ⊆ ⊇ ⊥ ∥ ∀ ∃ ∅ ∇ ∧ ∨ ∓ ∔ ∑ ∏ ½ ¼ ¾`;
  - superscripts `⁰ ¹ ² ³ ⁴ ⁵ ⁶ ⁷ ⁸ ⁹ ⁱ ⁺ ⁻ ⁼ ⁽ ⁾ ⁿ` and subscripts `₀ ₁ ₂ ₃ ₄ ₅ ₆ ₇ ₈ ₉ ₊ ₋ ₌ ₍ ₎ ₐ ₑ ₒ ₓ ₔ ₕ ₖ ₗ ₘ ₚ`;
  - Greek letters `Α–Ω` and `α–ω` (including `ς`), plus variants `ϑ ϕ ϰ ϱ ϵ`;
  - typography `— – « » “ ” ‘ ’ … · № © ® ™`;
  - box drawing `─ │ ┌ ┐ └ ┘ ├ ┤ ┬ ┴ ┼`, `═ ║ ╔ ╗ ╚ ╝ ╠ ╣ ╦ ╩ ╬`, `╭ ╮ ╯ ╰`.

  Symbols `∑` and `∏` are missing from Terminus and drawn by hand. Unknown symbols and emoji are replaced with `?`.

## Note markup

Notes support simple Markdown-style markup:

- `**bold**` or `__bold__` — bold style (synthetic: the glyph is drawn with a 1 px shift); the text color does not change;
- `` `code` `` — highlighted with the code color (`Theme::kCode`), different from regular text;
- a line like `# Heading` (1–6 hash marks) — a bold heading in the regular text color, hash marks are not shown;
- a line like `- item`, `* item` or `+ item` — the list marker is replaced with `•`.

Other Markdown (tables, links, images) is not parsed: text is shown as is and wrapped at 21 characters. Box drawing can be used to draw tables manually, but on a 160×128 screen wide tables will wrap. In panic mode markup is not processed — noise is shown instead.

## AI note generation

The repository includes a ready-to-use prompt in [`PROMPT.md`](PROMPT.md) (Russian version: [`PROMPT.ru.md`](PROMPT.ru.md)). Attach it to a request in an AI chat and describe the topic you need — the file lists all supported symbols, screen limits (21×9), markup rules and the response format, so the model returns a ready note text without extra formatting or unsupported characters.

A check note with all 357 visible font glyphs is in `data/notes/00_symbols_check.txt`.

## Configuration

- Pins, button timings, limits and AP settings are in `src/config.h`.
- UI colors are in `src/theme.h` (RGB565 format): `kText` — regular text, bold text and headings, `kCode` — inline code, `kInfo` — informational notices and save percentage.
- The web UI is in `src/web_ui.h` (one copy, embedded in the firmware). The interface language defaults to the browser language and can be switched with the EN/RU buttons; the choice is stored in browser `localStorage`.
- The font is in `src/font_cyrillic.h` (generated by `tools/generate_fonts.py` from Terminus 12px `ter-u12n.bdf`; `∑` and `∏` are drawn by hand; see `THIRD_PARTY_NOTICES.md`).

## Project structure

```text
src/
  main.cpp           mode logic, panic mode, NVS, event handling
  config.h           pins, timings, limits, AP SSID/password
  theme.h            UI colors
  input_buttons.*    debounce, autoscroll, combos, triple click, unmask
  storage_fs.*       LittleFS, chunked read/write with progress
  ui_display.*       TFT screen rendering
  font_cyrillic.h    bitmap font (OFL-1.1)
  web_portal.*       Wi-Fi AP, HTTP API, save progress
  web_ui.h           embedded HTML page of the portal (EN/RU)
data/notes/          sample notes (RU/EN) and font check 00_symbols_check.txt
docs/images/         device photos and wiring diagram
tools/
  generate_fonts.py  generate the font from Terminus BDF (optional)
PROMPT.md            AI note generation prompt (English)
PROMPT.ru.md         AI note generation prompt (Russian)
THIRD_PARTY_NOTICES.md / THIRD_PARTY_NOTICES.ru.md
licenses/            OFL-1.1 text and bilingual license overview
partitions_custom.csv
platformio.ini
```

## Security

Panic mode is reversible visual masking, **not encryption**. It does not protect files in LittleFS from anyone with physical access to the board and the ability to reflash it. The Wi-Fi AP password is set in the source code and intended for local use; change it in `src/config.h` if needed.

## License

The project is distributed under **GNU GPL v3 (GPL-3.0-only)** — see [LICENSE](LICENSE). Third-party components and the font are described in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md); a bilingual overview is in [licenses/README.md](licenses/README.md).

Copyright (C) 2026 [Bayunes1k](https://github.com/Bayunes1k)
