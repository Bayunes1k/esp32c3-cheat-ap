// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#include "ui_display.h"
#include "config.h"
#include "theme.h"
#include "storage_fs.h"
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <vector>

// Custom bitmap font with Cyrillic (generated from Terminus, OFL-1.1)
// Кастомный растровый шрифт с кириллицей (сгенерирован из Terminus, OFL-1.1)
#include "font_cyrillic.h"

namespace {
Adafruit_ST7735 tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

// Cache of the current note in reader mode: text is wrapped into lines once
// when the note is opened or panic mode changes, while scrolling only redraws
// the visible window. This keeps autoscroll speed independent of note size.
// Кэш текущей заметки в режиме чтения: текст переносится по строкам один раз
// при открытии заметки/смене паники, а прокрутка только перерисовывает
// видимое окно. Так скорость автоскролла не зависит от размера заметки.
String g_readerTitle;
std::vector<String> g_readerLines;

// Service bytes in display strings: toggle the style of the following text.
// They are not glyphs themselves, so they are not in the font.
// Служебные байты в строках дисплея: переключают стиль следующего текста.
// Сами по себе глифами не являются, поэтому в шрифте их нет.
static constexpr uint8_t GLYPH_BOLD_TOGGLE = 0x01;
static constexpr uint8_t GLYPH_CODE_TOGGLE = 0x02;

static constexpr uint8_t STYLE_BOLD = 0x01;
static constexpr uint8_t STYLE_CODE = 0x02;

// Prefix of a two-byte extended glyph code: 0xFE <index in FontCyrillicExt>.
// Префикс двухбайтового кода расширенного глифа: 0xFE <индекс в FontCyrillicExt>.
static constexpr uint8_t GLYPH_EXT_PREFIX = 0xFE;

struct StyledGlyph {
  uint16_t glyph;
  uint8_t style;
};

// FontCyrillic metrics: 6 px wide, 7 px advance, 12 px high, yOffset = -10.
// Метрики FontCyrillic: ширина 6 px, шаг 7 px, высота 12 px, yOffset = -10.
static constexpr int CHAR_W      = 7;
static constexpr int LINE_STEP_Y = 12;
static constexpr int FONT_ASCENT = 10;
static constexpr int MARGIN_X    = 4;
static constexpr int HEADER_H    = 18;
static constexpr int HEADER_BASE_Y = 13;
static constexpr int BODY_TOP_Y  = 29;   // Baseline of the first line; glyph top at y = 19 / Базовая линия первой строки; верх глифа на y = 19
static constexpr int FOOTER_SEP_Y  = 113;
static constexpr int FOOTER_BASE_Y = 125;
static constexpr int TEXT_COLS = (TFT_WIDTH - MARGIN_X * 2) / CHAR_W;

int readerVisibleLines() {
  int lines = (TFT_HEIGHT - (BODY_TOP_Y - FONT_ASCENT)) / LINE_STEP_Y;
  return (lines > 0) ? lines : 1;
}

int listVisibleLines() {
  int lines = (FOOTER_SEP_Y - (BODY_TOP_Y - FONT_ASCENT)) / LINE_STEP_Y;
  return (lines > 0) ? lines : 1;
}

uint32_t nextUtf8Codepoint(const String& s, size_t& idx) {
  if (idx >= s.length()) return 0;
  uint8_t c0 = static_cast<uint8_t>(s[idx]);
  if (c0 < 0x80) {
    idx += 1;
    return c0;
  }
  if ((c0 & 0xE0) == 0xC0 && idx + 1 < s.length()) {
    uint8_t c1 = static_cast<uint8_t>(s[idx + 1]);
    if ((c1 & 0xC0) == 0x80) {
      idx += 2;
      return ((static_cast<uint32_t>(c0 & 0x1F)) << 6) | (c1 & 0x3F);
    }
  }
  if ((c0 & 0xF0) == 0xE0 && idx + 2 < s.length()) {
    uint8_t c1 = static_cast<uint8_t>(s[idx + 1]);
    uint8_t c2 = static_cast<uint8_t>(s[idx + 2]);
    if ((c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80) {
      idx += 3;
      return ((static_cast<uint32_t>(c0 & 0x0F)) << 12) |
             ((static_cast<uint32_t>(c1 & 0x3F)) << 6) |
             (c2 & 0x3F);
    }
  }
  idx += 1;
  return '?';
}

uint16_t findSymbolGlyph(uint32_t cp) {
  size_t lo = 0;
  size_t hi = sizeof(FontCyrillicSymbols) / sizeof(FontCyrillicSymbols[0]);
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    uint32_t value = FontCyrillicSymbols[mid].codepoint;
    if (value == cp) return FontCyrillicSymbols[mid].glyph;
    if (value < cp) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  return 0;
}

uint16_t displayGlyphFor(uint32_t cp) {
  if (cp == '\t' || cp == 0x00A0) { // tab and non-breaking space / табуляция и неразрывный пробел
    return ' ';
  } else if (cp >= 0x20 && cp <= 0x7E) {
    return static_cast<uint16_t>(cp);
  } else if (cp == 0x0401) { // Ё -> 127
    return 127;
  } else if (cp >= 0x0410 && cp <= 0x042F) { // А..Я -> 128..159
    return static_cast<uint16_t>(128 + (cp - 0x0410));
  } else if (cp >= 0x0430 && cp <= 0x044F) { // а..я -> 160..191
    return static_cast<uint16_t>(160 + (cp - 0x0430));
  } else if (cp == 0x0451) { // ё -> 192
    return 192;
  }
  uint16_t symbol = findSymbolGlyph(cp);
  return symbol ? symbol : static_cast<uint16_t>('?');
}

// Appends a glyph code to a display string: base codes use one byte,
// extended codes (0x0100..0x01FF) use two bytes: 0xFE and an index.
// Добавляет код глифа в строку дисплея: базовые коды занимают один байт,
// расширенные (0x0100..0x01FF) — два байта: 0xFE и индекс.
void appendGlyph(String& out, uint16_t glyph) {
  if (glyph >= 0x100) {
    out += static_cast<char>(GLYPH_EXT_PREFIX);
    out += static_cast<char>(glyph & 0xFF);
  } else {
    out += static_cast<char>(glyph);
  }
}

String utf8SubstringGlyphs(const String& s, size_t maxChars) {
  String out;
  size_t idx = 0;
  size_t count = 0;
  while (idx < s.length() && count < maxChars) {
    uint32_t cp = nextUtf8Codepoint(s, idx);
    if (cp == 0) break;
    appendGlyph(out, displayGlyphFor(cp));
    count++;
  }
  return out;
}

void buildPlainUnits(const String& para, std::vector<StyledGlyph>& units) {
  units.clear();
  size_t idx = 0;
  while (idx < para.length()) {
    uint32_t cp = nextUtf8Codepoint(para, idx);
    if (cp == 0) break;
    units.push_back({displayGlyphFor(cp), 0});
  }
}

bool findPair(const std::vector<uint32_t>& cps, size_t from, uint32_t a, uint32_t b) {
  for (size_t i = from; i + 1 < cps.size(); i++) {
    if (cps[i] == a && cps[i + 1] == b) return true;
  }
  return false;
}

bool findSingle(const std::vector<uint32_t>& cps, size_t from, uint32_t a) {
  for (size_t i = from; i < cps.size(); i++) {
    if (cps[i] == a) return true;
  }
  return false;
}

// Simple note markup:
//   **bold** / __bold__  — synthetic bold (1 px shift), same color as text;
//   `code`               — Theme::kCode color;
//   "# Heading"          — bold heading in text color (hash marks stripped);
//   "- item" / "* item"  — list marker replaced with •.
// Простая разметка для заметок:
//   **жирный** / __жирный__  — псевдожирный шрифт (сдвиг на 1 px), цвет как у текста;
//   `код`                    — цвет Theme::kCode;
//   "# Заголовок"            — жирный заголовок цвета текста (решётки убираются);
//   "- пункт" / "* пункт"    — маркер списка заменяется на •.
void buildMarkupUnits(const String& para, std::vector<StyledGlyph>& units) {
  units.clear();
  std::vector<uint32_t> cps;
  cps.reserve(para.length());
  size_t idx = 0;
  while (idx < para.length()) {
    uint32_t cp = nextUtf8Codepoint(para, idx);
    if (cp == 0) break;
    cps.push_back(cp);
  }

  uint8_t baseStyle = 0;
  size_t first = 0;
  while (first < cps.size() && (cps[first] == ' ' || cps[first] == '\t')) {
    first++;
  }

  size_t hashEnd = first;
  while (hashEnd < cps.size() && cps[hashEnd] == '#') hashEnd++;
  size_t hashCount = hashEnd - first;
  if (hashCount >= 1 && hashCount <= 6 &&
      (hashEnd == cps.size() || cps[hashEnd] == ' ' || cps[hashEnd] == '\t')) {
    baseStyle |= STYLE_BOLD;
    while (hashEnd < cps.size() &&
           (cps[hashEnd] == ' ' || cps[hashEnd] == '\t')) {
      hashEnd++;
    }
    cps.erase(cps.begin(), cps.begin() + static_cast<long>(hashEnd));
  } else if (first + 1 < cps.size() &&
             (cps[first] == '-' || cps[first] == '*' || cps[first] == '+') &&
             (cps[first + 1] == ' ' || cps[first + 1] == '\t')) {
    cps[first] = 0x2022; // •
  }

  uint8_t inlineStyle = 0;
  bool boldOpen = false;
  bool codeOpen = false;
  size_t i = 0;
  while (i < cps.size()) {
    uint32_t cp = cps[i];
    bool boldMarker = (cp == '*' || cp == '_') &&
                      i + 1 < cps.size() && cps[i + 1] == cp;
    if (boldMarker) {
      if (boldOpen) {
        boldOpen = false;
        inlineStyle &= static_cast<uint8_t>(~STYLE_BOLD);
        i += 2;
        continue;
      }
      if (findPair(cps, i + 2, cp, cp)) {
        boldOpen = true;
        inlineStyle |= STYLE_BOLD;
        i += 2;
        continue;
      }
    }
    if (cp == '`') {
      if (codeOpen) {
        codeOpen = false;
        inlineStyle &= static_cast<uint8_t>(~STYLE_CODE);
        i++;
        continue;
      }
      if (findSingle(cps, i + 1, '`')) {
        codeOpen = true;
        inlineStyle |= STYLE_CODE;
        i++;
        continue;
      }
    }

    units.push_back({displayGlyphFor(cp),
                     static_cast<uint8_t>(baseStyle | inlineStyle)});
    i++;
  }
}

String encodeStyledLine(const std::vector<StyledGlyph>& units, size_t begin, size_t end) {
  String line;
  line.reserve((end - begin) * 2 + 4);
  uint8_t current = 0;
  for (size_t i = begin; i < end; i++) {
    uint8_t target = units[i].style;
    uint8_t diff = static_cast<uint8_t>(target ^ current);
    if (diff & STYLE_BOLD) line += static_cast<char>(GLYPH_BOLD_TOGGLE);
    if (diff & STYLE_CODE) line += static_cast<char>(GLYPH_CODE_TOGGLE);
    current = target;
    appendGlyph(line, units[i].glyph);
  }
  if (current & STYLE_BOLD) line += static_cast<char>(GLYPH_BOLD_TOGGLE);
  if (current & STYLE_CODE) line += static_cast<char>(GLYPH_CODE_TOGGLE);
  return line;
}

void wrapUnits(const std::vector<StyledGlyph>& units, size_t maxCharsPerLine,
               std::vector<String>& outLines) {
  size_t pos = 0;
  while (pos < units.size()) {
    while (pos < units.size() && units[pos].glyph == ' ') pos++;
    if (pos >= units.size()) break;

    size_t rem = units.size() - pos;
    if (rem <= maxCharsPerLine) {
      outLines.push_back(encodeStyledLine(units, pos, units.size()));
      break;
    }

    size_t endIdx = pos + maxCharsPerLine;
    size_t spaceIdx = endIdx;
    bool foundSpace = false;
    while (spaceIdx > pos) {
      if (units[spaceIdx].glyph == ' ') {
        foundSpace = true;
        break;
      }
      spaceIdx--;
    }

    if (foundSpace && spaceIdx > pos) {
      outLines.push_back(encodeStyledLine(units, pos, spaceIdx));
      pos = spaceIdx + 1;
    } else {
      outLines.push_back(encodeStyledLine(units, pos, endIdx));
      pos = endIdx;
    }
  }
}

void wrapUtf8Lines(const String& rawText, size_t maxCharsPerLine,
                   std::vector<String>& outLines, bool parseMarkup = false) {
  outLines.clear();
  if (maxCharsPerLine == 0) maxCharsPerLine = 1;

  String text = rawText;
  text.replace("\r\n", "\n");
  text.replace('\r', '\n');

  std::vector<StyledGlyph> units;
  int start = 0;
  while (start <= static_cast<int>(text.length())) {
    int nl = text.indexOf('\n', start);
    String para = (nl >= 0) ? text.substring(start, nl) : text.substring(start);

    if (para.length() == 0) {
      outLines.push_back("");
    } else if (parseMarkup) {
      buildMarkupUnits(para, units);
      wrapUnits(units, maxCharsPerLine, outLines);
    } else {
      buildPlainUnits(para, units);
      wrapUnits(units, maxCharsPerLine, outLines);
    }

    if (nl < 0) break;
    start = nl + 1;
  }
}

void applyBodyFont() {
  tft.setFont(&FontCyrillic);
  tft.setTextSize(1);
}

// Draws a string of glyphs, honoring service style toggles.
// The custom Adafruit GFX font does not fill the background, so the caller
// must clear the screen area first (fillScreen/fillRect).
// Bold is synthetic: the glyph is drawn twice with a 1 px shift, because
// Terminus 6x12 has no separate bold face.
// Рисует строку глифов, учитывая служебные переключатели стиля.
// Кастомный шрифт Adafruit GFX не закрашивает фон, поэтому вызывающий код
// обязан предварительно очистить область экрана (fillScreen/fillRect).
// Жирный шрифт синтетический: глиф рисуется дважды со сдвигом на 1 px,
// потому что в Terminus 6x12 отдельного жирного начертания нет.
void printGlyphs(int x, int baselineY, const String& glyphs, uint16_t fg, uint16_t bg) {
  applyBodyFont();
  const size_t n = glyphs.length();
  size_t i = 0;
  uint8_t style = 0;
  while (i < n) {
    uint8_t b = static_cast<uint8_t>(glyphs[i]);
    if (b == GLYPH_BOLD_TOGGLE) {
      style ^= STYLE_BOLD;
      i++;
      continue;
    }
    if (b == GLYPH_CODE_TOGGLE) {
      style ^= STYLE_CODE;
      i++;
      continue;
    }

    const uint16_t color = (style & STYLE_CODE) ? Theme::kCode : fg;

    if (b == GLYPH_EXT_PREFIX) {
      if (i + 1 >= n) break;
      uint8_t index = static_cast<uint8_t>(glyphs[i + 1]);
      i += 2;
      tft.setFont(&FontCyrillicExt);
      tft.drawChar(x, baselineY, index, color, bg, 1);
      if (style & STYLE_BOLD) {
        tft.drawChar(x + 1, baselineY, index, color, bg, 1);
      }
      applyBodyFont();
      x += CHAR_W;
      continue;
    }

    char run[48];
    size_t runLen = 0;
    while (i < n && runLen < sizeof(run) - 1) {
      uint8_t c = static_cast<uint8_t>(glyphs[i]);
      if (c == GLYPH_BOLD_TOGGLE || c == GLYPH_CODE_TOGGLE ||
          c == GLYPH_EXT_PREFIX) {
        break;
      }
      if (c >= 0x03) {
        run[runLen++] = static_cast<char>(c);
      }
      i++;
    }
    if (runLen == 0) continue;
    run[runLen] = '\0';

    applyBodyFont();
    // Draw with drawChar, not tft.print: some font service codes
    // (e.g. 0x0A for µ and 0x0D for ¼) match '\n' and '\r', which
    // Adafruit_GFX::write() treats as newline/carriage return.
    // Рисуем через drawChar, а не tft.print: часть служебных кодов шрифта
    // (например, 0x0A для µ и 0x0D для ¼) совпадает с '\n' и '\r', которые
    // Adafruit_GFX::write() воспринимает как перевод строки/возврат каретки.
    for (size_t j = 0; j < runLen; j++) {
      uint8_t c = static_cast<uint8_t>(run[j]);
      int glyphX = x + static_cast<int>(j) * CHAR_W;
      tft.drawChar(glyphX, baselineY, c, color, bg, 1);
      if (style & STYLE_BOLD) {
        tft.drawChar(glyphX + 1, baselineY, c, color, bg, 1);
      }
    }
    x += static_cast<int>(runLen) * CHAR_W;
  }
}

void printUtf8(int x, int baselineY, const String& text, size_t maxChars, uint16_t fg, uint16_t bg) {
  printGlyphs(x, baselineY, utf8SubstringGlyphs(text, maxChars), fg, bg);
}

void drawHeader(const String& title, uint16_t bgColor, uint16_t fgColor,
                const String& rightText = String()) {
  tft.fillRect(0, 0, TFT_WIDTH, HEADER_H, bgColor);

  size_t rightCols = rightText.length();
  size_t titleCols = static_cast<size_t>(TEXT_COLS);
  if (rightCols > 0) {
    titleCols = (static_cast<size_t>(TEXT_COLS) > rightCols + 1)
                    ? (static_cast<size_t>(TEXT_COLS) - rightCols - 1)
                    : 1;
  }

  printGlyphs(MARGIN_X, HEADER_BASE_Y, utf8SubstringGlyphs(title, titleCols), fgColor, bgColor);

  if (rightCols > 0) {
    int rightX = TFT_WIDTH - MARGIN_X - static_cast<int>(rightCols) * CHAR_W;
    printGlyphs(rightX, HEADER_BASE_Y, rightText, fgColor, bgColor);
  }
}

String makeStorageFooterText() {
  const float freeMb = static_cast<float>(storageFreeBytes()) / (1024.0f * 1024.0f);
  const uint8_t usedPct = storageUsedPercent();
  char buf[32];
  snprintf(buf, sizeof(buf), "Free %.2fMB Used %u%%", freeMb,
           static_cast<unsigned>(usedPct));
  return String(buf);
}

void drawStorageFooter() {
  tft.drawFastHLine(0, FOOTER_SEP_Y, TFT_WIDTH, Theme::kSeparator);
  printUtf8(MARGIN_X, FOOTER_BASE_Y, makeStorageFooterText(), TEXT_COLS,
            Theme::kFooterText, Theme::kBackground);
}
} // namespace

void uiInit() {
  SPI.begin(PIN_TFT_SCK, -1, PIN_TFT_MOSI, PIN_TFT_CS);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.setTextWrap(false);
  tft.fillScreen(Theme::kBackground);
}

void uiShowBoot(const char* statusText) {
  tft.fillScreen(Theme::kBackground);
  drawHeader("CHEAT-SHEET C3", Theme::kHeaderBootBg, Theme::kHeaderBootFg);
  printUtf8(MARGIN_X, BODY_TOP_Y, String(statusText), TEXT_COLS,
            Theme::kText, Theme::kBackground);
}

void uiDrawList(size_t selectedIndex, size_t totalCount, const String& selectedTitle) {
  tft.fillScreen(Theme::kBackground);

  if (totalCount == 0) {
    drawHeader("NOTES (0/0)", Theme::kHeaderListEmptyBg, Theme::kHeaderListEmptyFg);
    printUtf8(MARGIN_X, BODY_TOP_Y, "No .txt notes", TEXT_COLS,
              Theme::kEmptyText, Theme::kBackground);
    drawStorageFooter();
    return;
  }

  char hdr[32];
  snprintf(hdr, sizeof(hdr), "NOTES (%u/%u)",
           static_cast<unsigned>(selectedIndex + 1),
           static_cast<unsigned>(totalCount));
  drawHeader(hdr, Theme::kHeaderListBg, Theme::kHeaderListFg);

  size_t maxChars = static_cast<size_t>(TEXT_COLS - 2);
  std::vector<String> lines;
  wrapUtf8Lines(selectedTitle, maxChars, lines);

  const int maxLines = listVisibleLines();
  int y = BODY_TOP_Y;
  for (size_t i = 0; i < lines.size() && static_cast<int>(i) < maxLines; i++) {
    printGlyphs(MARGIN_X, y, (i == 0) ? "> " : "  ", Theme::kSelectedText, Theme::kBackground);
    printGlyphs(MARGIN_X + 2 * CHAR_W, y, lines[i], Theme::kSelectedText, Theme::kBackground);
    y += LINE_STEP_Y;
  }

  drawStorageFooter();
}

void uiReaderPrepare(const String& title, const String& body, bool parseMarkup) {
  g_readerTitle = title;
  wrapUtf8Lines(body, static_cast<size_t>(TEXT_COLS), g_readerLines, parseMarkup);
}

size_t uiReaderMaxOffset() {
  size_t totalLines = g_readerLines.empty() ? 1 : g_readerLines.size();
  size_t visibleLines = static_cast<size_t>(readerVisibleLines());
  return (totalLines > visibleLines) ? (totalLines - visibleLines) : 0;
}

void uiDrawReader(size_t scrollOffset) {
  const size_t totalLines = g_readerLines.empty() ? 1 : g_readerLines.size();
  const size_t maxOffset = uiReaderMaxOffset();
  const size_t startLine = (scrollOffset > maxOffset) ? maxOffset : scrollOffset;

  char counter[24];
  snprintf(counter, sizeof(counter), "%u/%u",
           static_cast<unsigned>(startLine + 1),
           static_cast<unsigned>(totalLines));

  tft.fillScreen(Theme::kBackground);
  drawHeader(g_readerTitle, Theme::kHeaderReadBg, Theme::kHeaderReadFg, String(counter));

  const int visibleLines = readerVisibleLines();
  int y = BODY_TOP_Y;
  for (int i = 0; i < visibleLines &&
                  (startLine + static_cast<size_t>(i)) < g_readerLines.size(); i++) {
    printGlyphs(MARGIN_X, y, g_readerLines[startLine + static_cast<size_t>(i)],
                Theme::kText, Theme::kBackground);
    y += LINE_STEP_Y;
  }
}

void uiDrawApStatus(const char* ssid, const char* pass, const String& ipStr, int clientCount) {
  tft.fillScreen(Theme::kBackground);
  drawHeader("WI-FI AP EDITOR", Theme::kHeaderApBg, Theme::kHeaderApFg);

  auto drawField = [](const char* label, const String& value, int baselineY) {
    printGlyphs(MARGIN_X, baselineY, label, Theme::kLabel, Theme::kBackground);
    size_t labelChars = strlen(label);
    size_t maxValueChars = (static_cast<size_t>(TEXT_COLS) > labelChars)
                               ? (static_cast<size_t>(TEXT_COLS) - labelChars)
                               : 1;
    printGlyphs(MARGIN_X + static_cast<int>(labelChars) * CHAR_W, baselineY,
                utf8SubstringGlyphs(value, maxValueChars),
                Theme::kText, Theme::kBackground);
  };

  int y = BODY_TOP_Y;
  drawField("SSID: ", String(ssid ? ssid : ""), y);
  y += LINE_STEP_Y;
  drawField("PASS: ", String((pass && pass[0] != '\0') ? pass : "(open)"), y);
  y += LINE_STEP_Y;
  drawField("IP:   ", ipStr, y);
  y += LINE_STEP_Y;
  drawField("Clients: ", String(clientCount), y);

  tft.drawFastHLine(0, FOOTER_SEP_Y, TFT_WIDTH, Theme::kSeparator);
  printUtf8(MARGIN_X, FOOTER_BASE_Y, "COMBO/MID: EXIT AP", TEXT_COLS,
            Theme::kFooterText, Theme::kBackground);
}

namespace {
static constexpr int SAVE_BAR_X = 8;
static constexpr int SAVE_BAR_Y = 58;
static constexpr int SAVE_BAR_W = 144;
static constexpr int SAVE_BAR_H = 14;

void drawSaveBar(uint8_t percent) {
  if (percent > 100) percent = 100;
  tft.fillRect(SAVE_BAR_X, SAVE_BAR_Y, SAVE_BAR_W, SAVE_BAR_H, Theme::kProgressBorder);
  tft.fillRect(SAVE_BAR_X + 2, SAVE_BAR_Y + 2, SAVE_BAR_W - 4, SAVE_BAR_H - 4,
               Theme::kProgressTrack);
  int fillW = ((SAVE_BAR_W - 4) * static_cast<int>(percent)) / 100;
  if (fillW > 0) {
    tft.fillRect(SAVE_BAR_X + 2, SAVE_BAR_Y + 2, fillW, SAVE_BAR_H - 4,
                 Theme::kProgressFill);
  }

  // Redraw only the percentage area, not the whole screen.
  // Перерисовываем только область процента, не весь экран.
  tft.fillRect(0, 82, TFT_WIDTH, 18, Theme::kBackground);
  char pctText[8];
  snprintf(pctText, sizeof(pctText), "%u%%", static_cast<unsigned>(percent));
  int textLen = static_cast<int>(strlen(pctText));
  int textX = (TFT_WIDTH - textLen * CHAR_W) / 2;
  printGlyphs(textX, 94, pctText, Theme::kInfo, Theme::kBackground);
}
} // namespace

void uiDrawSaveProgress(const String& name, uint8_t percent) {
  tft.fillScreen(Theme::kBackground);
  drawHeader("SAVING NOTE", Theme::kHeaderApBg, Theme::kHeaderApFg);
  printUtf8(MARGIN_X, 37, name, TEXT_COLS, Theme::kText, Theme::kBackground);
  drawSaveBar(percent);
}

void uiDrawSaveProgressUpdate(uint8_t percent) {
  drawSaveBar(percent);
}

void uiDrawSaveResult(bool ok, const String& name, const String& detail) {
  tft.fillScreen(Theme::kBackground);
  drawHeader(ok ? "SAVED" : "SAVE ERROR",
             ok ? Theme::kSuccess : Theme::kError,
             Theme::kText);
  printUtf8(MARGIN_X, BODY_TOP_Y, name, TEXT_COLS, Theme::kText, Theme::kBackground);
  String message = ok ? String("Saved to LittleFS")
                      : (detail.isEmpty() ? String("Write failed") : detail);
  printUtf8(MARGIN_X, BODY_TOP_Y + LINE_STEP_Y,
            message,
            TEXT_COLS,
            ok ? Theme::kSuccess : Theme::kError,
            Theme::kBackground);
}

void uiDrawNotice(const String& title, const String& message, UiNoticeKind kind) {
  uint16_t headerBg = Theme::kHeaderReadBg;
  uint16_t bodyColor = Theme::kInfo;
  if (kind == UiNoticeKind::ERROR) {
    headerBg = Theme::kError;
    bodyColor = Theme::kError;
  } else if (kind == UiNoticeKind::SUCCESS) {
    headerBg = Theme::kSuccess;
    bodyColor = Theme::kSuccess;
  }

  tft.fillScreen(Theme::kBackground);
  drawHeader(title, headerBg, Theme::kText);

  std::vector<String> lines;
  wrapUtf8Lines(message, static_cast<size_t>(TEXT_COLS), lines);
  const int maxLines = readerVisibleLines();
  int y = BODY_TOP_Y;
  for (size_t i = 0; i < lines.size() && static_cast<int>(i) < maxLines; i++) {
    printGlyphs(MARGIN_X, y, lines[i], bodyColor, Theme::kBackground);
    y += LINE_STEP_Y;
  }
}
