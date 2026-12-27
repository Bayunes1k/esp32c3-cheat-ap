#!/usr/bin/env python3
# Copyright (C) 2026 Bayunes1k
# SPDX-License-Identifier: GPL-3.0-only
"""Generate src/font_cyrillic.h from Terminus Font (BDF).

Usage:
    python3 tools/generate_fonts.py --bdf /path/to/ter-u12n.bdf \
        --out src/font_cyrillic.h

The script takes basic ASCII, Russian letters and additional symbols
(box drawing, arrows, math, subscripts, Greek alphabet, markers) from
Terminus 12px (6x12). Symbols missing in Terminus (∑, ∏) are defined in
CUSTOM_GLYPHS.

Генератор src/font_cyrillic.h из Terminus Font (BDF).

Использование:
    python3 tools/generate_fonts.py --bdf /path/to/ter-u12n.bdf \
        --out src/font_cyrillic.h

Скрипт берёт из Terminus 12px (6x12) базовый ASCII, русские буквы и
дополнительные символы (псевдографика, стрелки, математика, индексы,
греческий алфавит, маркеры). Символы, которых нет в Terminus (∑, ∏),
заданы в CUSTOM_GLYPHS.
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_BDF = Path("ter-u12n.bdf")
DEFAULT_OUT = ROOT / "src" / "font_cyrillic.h"

# Base extra symbols: codes 0x03..0x1F and 0xC1..0xFD
# (0x01/0x02 are reserved for style toggles).
# Базовые дополнительные символы: коды 0x03..0x1F и 0xC1..0xFD
# (0x01/0x02 заняты переключателями стиля).
BASE_EXTRA_CODEPOINTS = [
    # Typography and punctuation / Типографика и пунктуация
    0x00A9,  # ©
    0x00AB,  # «
    0x00AE,  # ®
    0x00B7,  # ·
    0x00BB,  # »
    0x2013,  # –
    0x2014,  # —
    0x2018,  # ‘
    0x2019,  # ’
    0x201C,  # “
    0x201D,  # ”
    0x2022,  # •
    0x2026,  # …
    0x2116,  # №
    0x2122,  # ™
    # Arrows and triangles / Стрелки и треугольники
    0x2190,  # ←
    0x2191,  # ↑
    0x2192,  # →
    0x2193,  # ↓
    0x2194,  # ↔
    0x21D0,  # ⇐
    0x21D2,  # ⇒
    0x21D4,  # ⇔
    0x25B2,  # ▲
    0x25B6,  # ▶
    0x25BC,  # ▼
    0x25C0,  # ◀
    # Markers and icons / Маркеры и значки
    0x25A0,  # ■
    0x25AC,  # ▬
    0x25C6,  # ◆
    0x25CB,  # ○
    0x25CF,  # ●
    0x2713,  # ✓
    0x2714,  # ✔
    0x2717,  # ✗
    0x2718,  # ✘
    # Math and special symbols / Математика и спецсимволы
    0x00B0,  # °
    0x00B1,  # ±
    0x00B2,  # ²
    0x00B3,  # ³
    0x00B5,  # µ
    0x00BC,  # ¼
    0x00BD,  # ½
    0x00BE,  # ¾
    0x00D7,  # ×
    0x00F7,  # ÷
    0x0394,  # Δ
    0x03A9,  # Ω
    0x03C0,  # π
    0x2208,  # ∈
    0x2212,  # −
    0x221A,  # √
    0x221E,  # ∞
    0x2225,  # ∥
    0x2229,  # ∩
    0x222A,  # ∪
    0x2248,  # ≈
    0x2260,  # ≠
    0x2261,  # ≡
    0x2264,  # ≤
    0x2265,  # ≥
    0x2282,  # ⊂
    0x2283,  # ⊃
    0x22A5,  # ⊥
    # Box drawing: single lines / Псевдографика: одинарные линии
    0x2500,  # ─
    0x2502,  # │
    0x250C,  # ┌
    0x2510,  # ┐
    0x2514,  # └
    0x2518,  # ┘
    0x251C,  # ├
    0x2524,  # ┤
    0x252C,  # ┬
    0x2534,  # ┴
    0x253C,  # ┼
    # Box drawing: double lines / Псевдографика: двойные линии
    0x2550,  # ═
    0x2551,  # ║
    0x2554,  # ╔
    0x2557,  # ╗
    0x255A,  # ╚
    0x255D,  # ╝
    0x2560,  # ╠
    0x2563,  # ╣
    0x2566,  # ╦
    0x2569,  # ╩
    0x256C,  # ╬
    # Box drawing: rounded corners / Псевдографика: скруглённые углы
    0x256D,  # ╭
    0x256E,  # ╮
    0x256F,  # ╯
    0x2570,  # ╰
]

# Extended symbols: emitted as a two-byte sequence 0xFE <index>
# from the second font, FontCyrillicExt.
# Расширенные символы: выводятся двухбайтовой последовательностью
# 0xFE <индекс> из второго шрифта FontCyrillicExt.
EXT_EXTRA_CODEPOINTS = [
    # Superscripts; ² and ³ are already in the base set / Верхние индексы (степени); ² и ³ уже есть в базовом наборе
    0x00B9,  # ¹
    0x2070,  # ⁰
    0x2071,  # ⁱ
    0x2074,  # ⁴
    0x2075,  # ⁵
    0x2076,  # ⁶
    0x2077,  # ⁷
    0x2078,  # ⁸
    0x2079,  # ⁹
    0x207A,  # ⁺
    0x207B,  # ⁻
    0x207C,  # ⁼
    0x207D,  # ⁽
    0x207E,  # ⁾
    0x207F,  # ⁿ
    # Subscripts / Нижние индексы
    0x2080,  # ₀
    0x2081,  # ₁
    0x2082,  # ₂
    0x2083,  # ₃
    0x2084,  # ₄
    0x2085,  # ₅
    0x2086,  # ₆
    0x2087,  # ₇
    0x2088,  # ₈
    0x2089,  # ₉
    0x208A,  # ₊
    0x208B,  # ₋
    0x208C,  # ₌
    0x208D,  # ₍
    0x208E,  # ₎
    0x2090,  # ₐ
    0x2091,  # ₑ
    0x2092,  # ₒ
    0x2093,  # ₓ
    0x2094,  # ₔ
    0x2095,  # ₕ
    0x2096,  # ₖ
    0x2097,  # ₗ
    0x2098,  # ₘ
    0x209A,  # ₚ
    # Greek alphabet (Δ, Ω, π are already in the base set) / Греческий алфавит (Δ, Ω, π уже есть в базовом наборе)
    0x0391,  # Α
    0x0392,  # Β
    0x0393,  # Γ
    0x0395,  # Ε
    0x0396,  # Ζ
    0x0397,  # Η
    0x0398,  # Θ
    0x0399,  # Ι
    0x039A,  # Κ
    0x039B,  # Λ
    0x039C,  # Μ
    0x039D,  # Ν
    0x039E,  # Ξ
    0x039F,  # Ο
    0x03A0,  # Π
    0x03A1,  # Ρ
    0x03A3,  # Σ
    0x03A4,  # Τ
    0x03A5,  # Υ
    0x03A6,  # Φ
    0x03A7,  # Χ
    0x03A8,  # Ψ
    0x03B1,  # α
    0x03B2,  # β
    0x03B3,  # γ
    0x03B4,  # δ
    0x03B5,  # ε
    0x03B6,  # ζ
    0x03B7,  # η
    0x03B8,  # θ
    0x03B9,  # ι
    0x03BA,  # κ
    0x03BB,  # λ
    0x03BC,  # μ
    0x03BD,  # ν
    0x03BE,  # ξ
    0x03BF,  # ο
    0x03C1,  # ρ
    0x03C2,  # ς
    0x03C3,  # σ
    0x03C4,  # τ
    0x03C5,  # υ
    0x03C6,  # φ
    0x03C7,  # χ
    0x03C8,  # ψ
    0x03C9,  # ω
    0x03D1,  # ϑ
    0x03D5,  # ϕ
    0x03F0,  # ϰ
    0x03F1,  # ϱ
    0x03F5,  # ϵ
    # Additional math, logic and arrows / Дополнительная математика, логика и стрелки
    0x2195,  # ↕
    0x21D1,  # ⇑
    0x21D3,  # ⇓
    0x2200,  # ∀
    0x2203,  # ∃
    0x2205,  # ∅
    0x2207,  # ∇
    0x2209,  # ∉
    0x2213,  # ∓
    0x2214,  # ∔
    0x2227,  # ∧
    0x2228,  # ∨
    0x2286,  # ⊆
    0x2287,  # ⊇
    0x220F,  # ∏ (missing in Terminus, drawn manually / нет в Terminus, рисуется вручную)
    0x2211,  # ∑ (missing in Terminus, drawn manually / нет в Terminus, рисуется вручную)
]

# Glyphs missing in Terminus: 12 rows of 6 pixels.
# Глифы, отсутствующие в Terminus: 12 строк по 6 пикселей.
CUSTOM_GLYPHS: dict[int, list[str]] = {
    0x220F: [  # ∏
        "......",
        "######",
        "#....#",
        "#....#",
        "#....#",
        "#....#",
        "#....#",
        "#....#",
        "#....#",
        "#....#",
        "#....#",
        "......",
    ],
    0x2211: [  # ∑
        "......",
        "######",
        ".#....",
        "..#...",
        "...#..",
        "...#..",
        "...#..",
        "...#..",
        "..#...",
        ".#....",
        "######",
        "......",
    ],
}

# Slots for base extra symbols (0x01/0x02 are style toggles).
# Слоты под базовые дополнительные символы (0x01/0x02 — переключатели стиля).
BASE_EXTRA_CODES = list(range(0x03, 0x20)) + list(range(0xC1, 0xFE))

GLYPH_WIDTH = 6
GLYPH_HEIGHT = 12
ADVANCE = 7
Y_OFFSET = -10
Y_ADVANCE = 14

FIRST_CODE = 0x03
LAST_CODE = 0xFD


def parse_bdf(path: Path) -> dict[int, tuple[int, int, list[int]]]:
    """Return {encoding: (dwidth, bbx_width, rows)} for BDF glyphs.
    Возвращает {encoding: (dwidth, bbx_width, rows)} для глифов BDF.
    """
    glyphs: dict[int, tuple[int, int, list[int]]] = {}
    encoding: int | None = None
    dwidth = 0
    bbx_width = 0
    rows: list[int] = []
    in_bitmap = False

    with path.open("r", encoding="ascii", errors="strict") as fh:
        for raw in fh:
            line = raw.strip()
            if line.startswith("ENCODING "):
                encoding = int(line.split()[1])
                rows = []
                dwidth = 0
                bbx_width = 0
                in_bitmap = False
            elif line.startswith("DWIDTH "):
                dwidth = int(line.split()[1])
            elif line.startswith("BBX "):
                bbx_width = int(line.split()[1])
            elif line == "BITMAP":
                in_bitmap = True
            elif line == "ENDCHAR":
                if encoding is not None and encoding >= 0:
                    glyphs[encoding] = (dwidth, bbx_width, rows)
                encoding = None
                in_bitmap = False
            elif in_bitmap:
                rows.append(int(line, 16))

    return glyphs


def art_to_rows(art: list[str]) -> list[int]:
    if len(art) != GLYPH_HEIGHT:
        raise ValueError(
            f"expected {GLYPH_HEIGHT} rows, got {len(art)} / "
            f"ожидалось {GLYPH_HEIGHT} строк, получено {len(art)}"
        )
    rows: list[int] = []
    for line in art:
        if len(line) != GLYPH_WIDTH:
            raise ValueError(
                f"row width must be {GLYPH_WIDTH}: {line!r} / "
                f"строка должна быть шириной {GLYPH_WIDTH}: {line!r}"
            )
        row = 0
        for col, ch in enumerate(line):
            if ch == "#":
                row |= 1 << (7 - col)
            elif ch != ".":
                raise ValueError(
                    f"invalid glyph character: {ch!r} / недопустимый символ в глифе: {ch!r}"
                )
        rows.append(row)
    return rows


def is_box_drawing(cp: int) -> bool:
    return 0x2500 <= cp <= 0x257F


def extend_box_row(row: int) -> int:
    """Add the 7th column by duplicating the rightmost pixel.

    The cursor advance is 7 px, while Terminus glyphs are 6 px wide. For box
    drawing the 7th column is filled so horizontal lines in neighbouring
    glyphs have no 1 px gap.

    Добавляет 7-й столбец, дублируя правый пиксель.

    Шаг курсора равен 7 px, а глифы Terminus — 6 px. Для псевдографики
    седьмой столбец заполняется, чтобы горизонтальные линии соседних
    символов не имели разрыва в 1 px.
    """
    return row | ((row >> 1) & 0x02)


def pack_glyph(rows: list[int], width: int = GLYPH_WIDTH) -> bytes:
    """Pack BDF rows into an Adafruit GFX bitstream (MSB-first).
    Упаковывает строки BDF в битовый поток Adafruit GFX (MSB-first).
    """
    if len(rows) != GLYPH_HEIGHT:
        raise ValueError(
            f"expected {GLYPH_HEIGHT} rows, got {len(rows)} / "
            f"ожидалось {GLYPH_HEIGHT} строк, получено {len(rows)}"
        )
    bits: list[int] = []
    for row in rows:
        for col in range(width):
            bits.append((row >> (7 - col)) & 1)
    out = bytearray()
    for i in range(0, len(bits), 8):
        byte = 0
        chunk = bits[i:i + 8]
        for bit in chunk:
            byte = (byte << 1) | bit
        byte <<= 8 - len(chunk)
        out.append(byte)
    return bytes(out)


def build_base_code_map() -> dict[int, int]:
    """Map base glyph code -> Unicode codepoint.
    Соответствие код базового глифа -> Unicode codepoint.
    """
    symbols = sorted(set(BASE_EXTRA_CODEPOINTS))
    if len(symbols) != len(BASE_EXTRA_CODEPOINTS):
        raise ValueError(
            "duplicates in BASE_EXTRA_CODEPOINTS / "
            "в BASE_EXTRA_CODEPOINTS есть дубликаты"
        )
    if len(symbols) != len(BASE_EXTRA_CODES):
        raise ValueError(
            f"expected {len(BASE_EXTRA_CODES)} base symbols, "
            f"got {len(symbols)} / "
            f"базовых символов должно быть {len(BASE_EXTRA_CODES)}, "
            f"получено {len(symbols)}"
        )

    code_map: dict[int, int] = {}
    for cp in range(0x20, 0x7F):
        code_map[cp] = cp
    code_map[0x7F] = 0x0401
    for i in range(32):
        code_map[0x80 + i] = 0x0410 + i
        code_map[0xA0 + i] = 0x0430 + i
    code_map[0xC0] = 0x0451
    for code, cp in zip(BASE_EXTRA_CODES, symbols):
        code_map[code] = cp
    return code_map


def glyph_rows_for(cp: int, bdf: dict[int, tuple[int, int, list[int]]]) -> list[int]:
    if cp in CUSTOM_GLYPHS:
        return art_to_rows(CUSTOM_GLYPHS[cp])
    if cp not in bdf:
        raise ValueError(
            f"BDF has no glyph U+{cp:04X} / в BDF нет символа U+{cp:04X}"
        )
    dwidth, bbx_width, rows = bdf[cp]
    if dwidth != GLYPH_WIDTH or bbx_width != GLYPH_WIDTH:
        raise ValueError(
            f"U+{cp:04X}: unexpected metrics dwidth={dwidth}, bbx={bbx_width} / "
            f"U+{cp:04X}: неожиданные метрики dwidth={dwidth}, bbx={bbx_width}"
        )
    return rows


def format_char(cp: int) -> str:
    if 0x20 <= cp <= 0x7E:
        return f"'{chr(cp)}'"
    return f"U+{cp:04X} ({chr(cp)})"


def emit_bitmaps(name: str, bitmaps: bytes) -> str:
    out = f"static const uint8_t {name}[] PROGMEM = {{\n"
    for i in range(0, len(bitmaps), 12):
        chunk = bitmaps[i:i + 12]
        out += "  " + ", ".join(f"0x{b:02X}" for b in chunk) + ",\n"
    out += "};\n\n"
    return out


def emit_glyphs(name: str, lines: list[str]) -> str:
    out = f"static const GFXglyph {name}[] PROGMEM = {{\n"
    out += "\n".join(lines)
    out += "\n};\n\n"
    return out


def generate(bdf: Path) -> str:
    bdf_glyphs = parse_bdf(bdf)
    base_code_map = build_base_code_map()

    base_bitmaps = bytearray()
    base_glyph_lines: list[str] = []
    for code in sorted(base_code_map):
        cp = base_code_map[code]
        rows = glyph_rows_for(cp, bdf_glyphs)
        width = GLYPH_WIDTH
        packed_rows = rows
        if is_box_drawing(cp):
            width = ADVANCE
            packed_rows = [extend_box_row(row) for row in rows]
        packed = pack_glyph(packed_rows, width)
        offset = len(base_bitmaps)
        base_bitmaps.extend(packed)
        base_glyph_lines.append(
            f"  {{ {offset}, {width}, {GLYPH_HEIGHT}, {ADVANCE}, 0, {Y_OFFSET} }}, "
            f"// 0x{code:02X} {format_char(cp)}"
        )

    ext_symbols = sorted(set(EXT_EXTRA_CODEPOINTS))
    if len(ext_symbols) != len(EXT_EXTRA_CODEPOINTS):
        raise ValueError(
            "duplicates in EXT_EXTRA_CODEPOINTS / "
            "в EXT_EXTRA_CODEPOINTS есть дубликаты"
        )
    overlap = sorted(set(ext_symbols) & set(base_code_map.values()))
    if overlap:
        raise ValueError(
            "symbols in both base and extended sets: "
            + ", ".join(f"U+{cp:04X}" for cp in overlap)
            + " / символы есть и в базовом, и в расширенном наборе: "
            + ", ".join(f"U+{cp:04X}" for cp in overlap)
        )
    if len(ext_symbols) > 256:
        raise ValueError(
            f"too many extended symbols: {len(ext_symbols)} > 256 / "
            f"слишком много расширенных символов: {len(ext_symbols)} > 256"
        )

    ext_bitmaps = bytearray()
    ext_glyph_lines: list[str] = []
    symbol_lines: list[str] = []
    for code, cp in sorted(base_code_map.items()):
        if cp >= 0x20 and cp not in BASE_EXTRA_CODEPOINTS and cp not in (0x0401, 0x0451):
            continue
        if cp in BASE_EXTRA_CODEPOINTS:
            symbol_lines.append(
                f"  {{ 0x{cp:04X}, 0x{code:02X} }}, // {format_char(cp)}"
            )
    for index, cp in enumerate(ext_symbols):
        rows = glyph_rows_for(cp, bdf_glyphs)
        packed = pack_glyph(rows, GLYPH_WIDTH)
        offset = len(ext_bitmaps)
        ext_bitmaps.extend(packed)
        ext_glyph_lines.append(
            f"  {{ {offset}, {GLYPH_WIDTH}, {GLYPH_HEIGHT}, {ADVANCE}, 0, {Y_OFFSET} }}, "
            f"// 0x{index:02X} {format_char(cp)}"
        )
        symbol_lines.append(
            f"  {{ 0x{cp:04X}, 0x{0x100 | index:04X} }}, // {format_char(cp)}"
        )

    symbol_lines.sort(key=lambda line: int(line.split("0x")[1].split(",")[0], 16))

    header = """\
// Generated from Terminus Font 4.49.1 (ter-u12n.bdf) and custom glyphs by
// tools/generate_fonts.py.
// Copyright (C) 2020 Dimitar Toshkov Zhekov (Terminus Font).
// Custom glyphs: Copyright (C) 2026 Bayunes1k.
// The font data is licensed under the SIL Open Font License 1.1; see licenses/OFL-1.1.txt.
// SPDX-License-Identifier: OFL-1.1
#pragma once
#include <stdint.h>
#include <Adafruit_GFX.h>

// Glyph encoding in display strings:
//   0x01, 0x02 — style toggles (bold / code color), not glyphs;
//   0x03..0x1F, 0xC1..0xFD — base extra symbols (FontCyrillic);
//   0x20..0x7E — ASCII; 0x7F — Ё; 0x80..0xBF — А..Я and а..я; 0xC0 — ё;
//   0xFE <index> — extended symbol from FontCyrillicExt (two bytes).
// The font is monospaced: 7 px advance, 12 px high; regular glyphs are 6 px,
// while box-drawing glyphs are 7 px (no gaps in horizontal lines).
//
// Кодировка глифов в строках дисплея:
//   0x01, 0x02 — переключатели стиля (жирный / цвет кода), не глифы;
//   0x03..0x1F, 0xC1..0xFD — базовые дополнительные символы (FontCyrillic);
//   0x20..0x7E — ASCII; 0x7F — Ё; 0x80..0xBF — А..Я и а..я; 0xC0 — ё;
//   0xFE <индекс> — расширенный символ из FontCyrillicExt (два байта).
// Шрифт моноширинный: шаг курсора 7 px, высота 12 px; обычные глифы 6 px,
// а псевдографика — 7 px (без разрыва горизонтальных линий).

"""
    header += emit_bitmaps("FontCyrillicBitmaps", bytes(base_bitmaps))
    header += emit_glyphs("FontCyrillicGlyphs", base_glyph_lines)
    header += emit_bitmaps("FontCyrillicExtBitmaps", bytes(ext_bitmaps))
    header += emit_glyphs("FontCyrillicExtGlyphs", ext_glyph_lines)
    header += (
        "// Unicode -> glyph code table; sorted by codepoint.\n"
        "// Values 0x0100..0x01FF address FontCyrillicExt glyphs.\n"
        "// Таблица соответствия Unicode -> код глифа; отсортирована по codepoint.\n"
        "// Значения 0x0100..0x01FF адресуют глифы FontCyrillicExt.\n"
        "struct FontSymbol {\n"
        "  uint16_t codepoint;\n"
        "  uint16_t glyph;\n"
        "};\n\n"
        "static const FontSymbol FontCyrillicSymbols[] PROGMEM = {\n"
    )
    header += "\n".join(symbol_lines)
    header += "\n};\n\n"
    header += f"""\
static const GFXfont FontCyrillic PROGMEM = {{
  (uint8_t *)FontCyrillicBitmaps,
  (GFXglyph *)FontCyrillicGlyphs,
  0x{FIRST_CODE:02X}, 0x{LAST_CODE:02X}, {Y_ADVANCE}
}};

static const GFXfont FontCyrillicExt PROGMEM = {{
  (uint8_t *)FontCyrillicExtBitmaps,
  (GFXglyph *)FontCyrillicExtGlyphs,
  0x00, 0x{len(ext_symbols) - 1:02X}, {Y_ADVANCE}
}};
"""
    return header


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bdf", type=Path, default=DEFAULT_BDF,
                        help="path to ter-u12n.bdf (default ./ter-u12n.bdf) / "
                             "путь к ter-u12n.bdf (по умолчанию ./ter-u12n.bdf)")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT,
                        help="output header path (default src/font_cyrillic.h) / "
                             "куда записать заголовок (по умолчанию src/font_cyrillic.h)")
    args = parser.parse_args()

    if not args.bdf.is_file():
        print(f"BDF not found / Не найден BDF: {args.bdf}", file=sys.stderr)
        return 1

    content = generate(args.bdf)
    args.out.write_text(content, encoding="utf-8", newline="\n")
    print(f"Wrote {args.out} ({len(content)} bytes) / Записан {args.out} ({len(content)} байт)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
