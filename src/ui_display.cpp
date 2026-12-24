#include "ui_display.h"
#include "config.h"
#include "storage_fs.h"
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <vector>

#define USE_CUSTOM_CYRILLIC_FONT
#include "font_cyrillic.h"

namespace {
Adafruit_ST7735 tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

static constexpr uint16_t COLOR_NAVY      = 0x000F;
static constexpr uint16_t COLOR_MAROON    = 0x7800;
static constexpr uint16_t COLOR_DARKGREY  = 0x7BEF;
static constexpr uint16_t COLOR_LIGHTGREY = 0xC618;

static constexpr int CHAR_W      = 7;
static constexpr int LINE_STEP_Y = 12;
static constexpr int MARGIN_X    = 4;
static constexpr int HEADER_H    = 18;
static constexpr int HEADER_BASE_Y = 13;
static constexpr int BODY_TOP_Y  = 31;
static constexpr int BODY_MAX_H  = TFT_HEIGHT - BODY_TOP_Y - 14;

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

void appendDisplayGlyph(String& out, uint32_t cp) {
#ifdef USE_CUSTOM_CYRILLIC_FONT
  if (cp >= 0x20 && cp <= 0x7E) {
    out += static_cast<char>(cp);
  } else if (cp == 0x0401) { // Ё -> 127
    out += static_cast<char>(127);
  } else if (cp >= 0x0410 && cp <= 0x042F) { // А..Я -> 128..159
    out += static_cast<char>(128 + (cp - 0x0410));
  } else if (cp >= 0x0430 && cp <= 0x044F) { // а..я -> 160..191
    out += static_cast<char>(160 + (cp - 0x0430));
  } else if (cp == 0x0451) { // ё -> 192
    out += static_cast<char>(192);
  } else if (cp == 0x2014 || cp == 0x2013) {
    out += '-';
  } else if (cp == 0x00AB || cp == 0x00BB) {
    out += '"';
  } else {
    out += '?';
  }
#else
  if (cp < 0x80) {
    out += static_cast<char>(cp);
  } else {
    out += '?';
  }
#endif
}

String utf8SubstringGlyphs(const String& s, size_t maxChars) {
  String out;
  size_t idx = 0;
  size_t count = 0;
  while (idx < s.length() && count < maxChars) {
    uint32_t cp = nextUtf8Codepoint(s, idx);
    if (cp == 0) break;
    appendDisplayGlyph(out, cp);
    count++;
  }
  return out;
}

void wrapUtf8Lines(const String& rawText, size_t maxCharsPerLine, std::vector<String>& outLines) {
  outLines.clear();
  if (maxCharsPerLine == 0) maxCharsPerLine = 1;

  String text = rawText;
  text.replace("\r\n", "\n");
  text.replace('\r', '\n');

  int start = 0;
  while (start <= static_cast<int>(text.length())) {
    int nl = text.indexOf('\n', start);
    String para = (nl >= 0) ? text.substring(start, nl) : text.substring(start);

    if (para.length() == 0) {
      outLines.push_back("");
    } else {
      std::vector<uint32_t> cps;
      size_t idx = 0;
      while (idx < para.length()) {
        uint32_t cp = nextUtf8Codepoint(para, idx);
        if (cp == 0) break;
        cps.push_back(cp);
      }

      size_t pos = 0;
      while (pos < cps.size()) {
        while (pos < cps.size() && cps[pos] == ' ') {
          pos++;
        }
        if (pos >= cps.size()) break;

        size_t rem = cps.size() - pos;
        if (rem <= maxCharsPerLine) {
          String line;
          for (size_t k = pos; k < cps.size(); k++) appendDisplayGlyph(line, cps[k]);
          outLines.push_back(line);
          break;
        }

        size_t endIdx = pos + maxCharsPerLine;
        size_t spaceIdx = endIdx;
        bool foundSpace = false;
        while (spaceIdx > pos) {
          if (cps[spaceIdx] == ' ') {
            foundSpace = true;
            break;
          }
          spaceIdx--;
        }

        if (foundSpace && spaceIdx > pos) {
          String line;
          for (size_t k = pos; k < spaceIdx; k++) appendDisplayGlyph(line, cps[k]);
          outLines.push_back(line);
          pos = spaceIdx + 1;
        } else {
          String line;
          for (size_t k = pos; k < endIdx; k++) appendDisplayGlyph(line, cps[k]);
          outLines.push_back(line);
          pos = endIdx;
        }
      }
    }

    if (nl < 0) break;
    start = nl + 1;
  }
}

void applyBodyFont() {
#ifdef USE_CUSTOM_CYRILLIC_FONT
  tft.setFont(&FontCyrillic);
  tft.setTextSize(1);
#else
  tft.setFont(nullptr);
  tft.setTextSize(1);
#endif
}

// Применяем FontCyrillic и в шапке, чтобы кириллица в заголовке не превращалась в кракозябры
void drawHeader(const String& title, uint16_t bgColor, uint16_t fgColor) {
  tft.fillRect(0, 0, TFT_WIDTH, HEADER_H, bgColor);
#ifdef USE_CUSTOM_CYRILLIC_FONT
  tft.setFont(&FontCyrillic);
  tft.setTextSize(1);
  tft.setTextColor(fgColor, bgColor);
  tft.setCursor(MARGIN_X, HEADER_BASE_Y);
  size_t maxTitleChars = static_cast<size_t>((TFT_WIDTH - MARGIN_X * 2) / CHAR_W);
  tft.print(utf8SubstringGlyphs(title, maxTitleChars));
#else
  tft.setFont(nullptr);
  tft.setTextSize(1);
  tft.setTextColor(fgColor, bgColor);
  tft.setCursor(MARGIN_X, 5);
  size_t maxTitleChars = static_cast<size_t>((TFT_WIDTH - MARGIN_X * 2) / 6);
  tft.print(utf8SubstringGlyphs(title, maxTitleChars));
#endif
}
} // namespace

void uiInit() {
  SPI.begin(PIN_TFT_SCK, -1, PIN_TFT_MOSI, PIN_TFT_CS);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.setTextWrap(false);
  tft.fillScreen(ST77XX_BLACK);
}

void uiShowBoot(const char* statusText) {
  tft.fillScreen(ST77XX_BLACK);
  drawHeader("CHEAT-SHEET C3", COLOR_NAVY, ST77XX_CYAN);
  applyBodyFont();
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(MARGIN_X, BODY_TOP_Y);
  tft.print(utf8SubstringGlyphs(String(statusText), 22));
}

void uiDrawList(size_t selectedIndex, size_t totalCount, const String& selectedTitle) {
  tft.fillScreen(ST77XX_BLACK);
  char hdr[32];
  if (totalCount == 0) {
    snprintf(hdr, sizeof(hdr), "NOTES (0/0)");
    drawHeader(hdr, COLOR_MAROON, ST77XX_WHITE);
    applyBodyFont();
    tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);
    tft.setCursor(MARGIN_X, BODY_TOP_Y);
    tft.print("No .txt notes");
    return;
  }

  snprintf(hdr, sizeof(hdr), "NOTES (%u/%u)",
           static_cast<unsigned>(selectedIndex + 1),
           static_cast<unsigned>(totalCount));
  drawHeader(hdr, ST77XX_BLUE, ST77XX_WHITE);

  size_t maxChars = static_cast<size_t>((TFT_WIDTH - MARGIN_X * 2) / CHAR_W) - 2;
  std::vector<String> lines;
  wrapUtf8Lines(selectedTitle, maxChars, lines);

  applyBodyFont();
  tft.setTextColor(ST77XX_GREEN, ST77XX_BLACK);
  int y = BODY_TOP_Y;
  for (size_t i = 0; i < lines.size() && i < 5; i++) {
    tft.setCursor(MARGIN_X, y);
    if (i == 0) {
      tft.print("> ");
    } else {
      tft.print("  ");
    }
    tft.print(lines[i]);
    y += LINE_STEP_Y;
  }

  tft.setFont(nullptr);
  tft.setTextSize(1);
  tft.drawFastHLine(0, TFT_HEIGHT - 14, TFT_WIDTH, COLOR_DARKGREY);
  tft.setTextColor(COLOR_LIGHTGREY, ST77XX_BLACK);
  tft.setCursor(MARGIN_X, TFT_HEIGHT - 10);
  tft.print("Up:Next  Mid:Open  Dn:Prev");
}

void uiDrawReader(const String& title, const String& body, size_t scrollOffset) {
  tft.fillScreen(ST77XX_BLACK);
  drawHeader(title, ST77XX_BLUE, ST77XX_WHITE);

  size_t maxChars = static_cast<size_t>((TFT_WIDTH - MARGIN_X * 2) / CHAR_W);
  std::vector<String> lines;
  wrapUtf8Lines(body, maxChars, lines);

  int visibleLines = BODY_MAX_H / LINE_STEP_Y;
  if (visibleLines < 1) visibleLines = 1;

  size_t totalLines = lines.size() > 0 ? lines.size() : 1;
  size_t maxOffset = (totalLines > static_cast<size_t>(visibleLines))
                         ? (totalLines - static_cast<size_t>(visibleLines))
                         : 0;
  size_t startLine = (scrollOffset > maxOffset) ? maxOffset : scrollOffset;

  applyBodyFont();
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  int y = BODY_TOP_Y;
  for (int i = 0; i < visibleLines && (startLine + static_cast<size_t>(i)) < lines.size(); i++) {
    tft.setCursor(MARGIN_X, y);
    tft.print(lines[startLine + static_cast<size_t>(i)]);
    y += LINE_STEP_Y;
  }

  tft.setFont(nullptr);
  tft.setTextSize(1);
  tft.drawFastHLine(0, TFT_HEIGHT - 12, TFT_WIDTH, COLOR_DARKGREY);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(MARGIN_X, TFT_HEIGHT - 9);

  // Свободное место в мегабайтах, процент заполнения и строка/всего строк
  const float freeMb = static_cast<float>(storageFreeBytes()) / (1024.0f * 1024.0f);
  const uint8_t usedPct = storageUsedPercent();

  char foot[44];
  snprintf(foot, sizeof(foot), "L:%u/%u %.2fMB %u%%",
           static_cast<unsigned>(startLine + 1),
           static_cast<unsigned>(totalLines),
           freeMb,
           static_cast<unsigned>(usedPct));
  tft.print(foot);
}

void uiDrawApStatus(const char* ssid, const char* pass, const String& ipStr, int clientCount) {
  tft.fillScreen(ST77XX_BLACK);
  drawHeader("WI-FI AP EDITOR", ST77XX_MAGENTA, ST77XX_WHITE);

  tft.setFont(nullptr);
  tft.setTextSize(1);
  int y = 22;

  tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);
  tft.setCursor(MARGIN_X, y);
  tft.print("SSID: ");
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.print(ssid);
  y += 12;

  tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);
  tft.setCursor(MARGIN_X, y);
  tft.print("PASS: ");
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.print((pass && pass[0] != '\0') ? pass : "(open)");
  y += 12;

  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(MARGIN_X, y);
  tft.print("IP:   ");
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.print(ipStr);
  y += 12;

  tft.setTextColor(ST77XX_GREEN, ST77XX_BLACK);
  tft.setCursor(MARGIN_X, y);
  tft.print("Clients: ");
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.print(clientCount);

  tft.drawFastHLine(0, TFT_HEIGHT - 12, TFT_WIDTH, COLOR_DARKGREY);
  tft.setTextColor(COLOR_LIGHTGREY, ST77XX_BLACK);
  tft.setCursor(MARGIN_X, TFT_HEIGHT - 9);
  tft.print("Combo/Hold Mid: Exit AP");
}
