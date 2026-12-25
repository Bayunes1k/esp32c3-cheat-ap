#!/usr/bin/env python3
# Copyright (C) 2026 Bayunes1k
# SPDX-License-Identifier: GPL-3.0-only
"""Генератор src/font_cyrillic.h из Terminus Font (BDF).

Использование:
    python3 tools/generate_fonts.py --bdf /path/to/ter-u12n.bdf \
        --out src/font_cyrillic.h

Скрипт берёт из Terminus 12px (6x12) базовый ASCII, русские буквы и
дополнительные символы (псевдографика, стрелки, математика, маркеры).
Точный список дополнительных символов задан в EXTRA_CODEPOINTS.
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_BDF = Path("ter-u12n.bdf")
DEFAULT_OUT = ROOT / "src" / "font_cyrillic.h"

# Дополнительные символы (Unicode). Коды глифов в прошивке:
#   0x03..0x1F и 0xC1..0xFD (всего 92 слота; 0x01/0x02 заняты переключателями
#   стиля). Список сортируется по коду, поэтому таблица поиска упорядочена.
EXTRA_CODEPOINTS = [
    # Типографика и пунктуация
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
    # Стрелки и треугольники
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
    # Маркеры и значки
    0x25A0,  # ■
    0x25AC,  # ▬
    0x25C6,  # ◆
    0x25CB,  # ○
    0x25CF,  # ●
    0x2713,  # ✓
    0x2714,  # ✔
    0x2717,  # ✗
    0x2718,  # ✘
    # Математика и спецсимволы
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
    # Псевдографика: одинарные линии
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
    # Псевдографика: двойные линии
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
    # Псевдографика: скруглённые углы
    0x256D,  # ╭
    0x256E,  # ╮
    0x256F,  # ╯
    0x2570,  # ╰
]

# Слоты под дополнительные символы (0x01/0x02 — служебные переключатели).
EXTRA_CODES = list(range(0x03, 0x20)) + list(range(0xC1, 0xFE))

GLYPH_WIDTH = 6
GLYPH_HEIGHT = 12
ADVANCE = 7
Y_OFFSET = -10
Y_ADVANCE = 14

FIRST_CODE = 0x03
LAST_CODE = 0xFD


def parse_bdf(path: Path) -> dict[int, tuple[int, int, list[int]]]:
    """Возвращает {encoding: (dwidth, bbx_width, rows)} для глифов BDF."""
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


def is_box_drawing(cp: int) -> bool:
    return 0x2500 <= cp <= 0x257F


def extend_box_row(row: int) -> int:
    """Добавляет 7-й столбец, дублируя правый пиксель.

    Шаг курсора равен 7 px, а глифы Terminus — 6 px. Для псевдографики
    седьмой столбец заполняется, чтобы горизонтальные линии соседних
    символов не имели разрыва в 1 px.
    """
    return row | ((row >> 1) & 0x02)


def pack_glyph(rows: list[int], width: int = GLYPH_WIDTH) -> bytes:
    """Упаковывает строки BDF в битовый поток Adafruit GFX (MSB-first)."""
    if len(rows) != GLYPH_HEIGHT:
        raise ValueError(f"ожидалось {GLYPH_HEIGHT} строк, получено {len(rows)}")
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


def build_code_map() -> dict[int, int]:
    """Соответствие код глифа -> Unicode codepoint."""
    symbols = sorted(set(EXTRA_CODEPOINTS))
    if len(symbols) != len(EXTRA_CODEPOINTS):
        raise ValueError("в EXTRA_CODEPOINTS есть дубликаты")
    if len(symbols) > len(EXTRA_CODES):
        raise ValueError(
            f"слишком много дополнительных символов: {len(symbols)} > {len(EXTRA_CODES)}"
        )

    code_map: dict[int, int] = {}
    for cp in range(0x20, 0x7F):
        code_map[cp] = cp
    code_map[0x7F] = 0x0401
    for i in range(32):
        code_map[0x80 + i] = 0x0410 + i
        code_map[0xA0 + i] = 0x0430 + i
    code_map[0xC0] = 0x0451
    for code, cp in zip(EXTRA_CODES, symbols):
        code_map[code] = cp
    return code_map


def format_char(cp: int) -> str:
    if 0x20 <= cp <= 0x7E:
        return f"'{chr(cp)}'"
    return f"U+{cp:04X} ({chr(cp)})"


def generate(bdf: Path) -> str:
    glyphs = parse_bdf(bdf)
    code_map = build_code_map()
    missing = sorted(cp for cp in code_map.values() if cp not in glyphs)
    if missing:
        raise ValueError(
            "в BDF нет символов: " + ", ".join(f"U+{cp:04X}" for cp in missing)
        )

    used_codes = sorted(code_map)
    if used_codes != list(range(FIRST_CODE, LAST_CODE + 1)):
        raise ValueError("коды глифов должны непрерывно покрывать 0x03..0xFD")

    bitmaps = bytearray()
    glyph_lines: list[str] = []
    for code in used_codes:
        cp = code_map[code]
        dwidth, bbx_width, rows = glyphs[cp]
        if dwidth != GLYPH_WIDTH or bbx_width != GLYPH_WIDTH:
            raise ValueError(
                f"U+{cp:04X}: неожиданные метрики dwidth={dwidth}, bbx={bbx_width}"
            )
        width = GLYPH_WIDTH
        packed_rows = rows
        if is_box_drawing(cp):
            width = ADVANCE
            packed_rows = [extend_box_row(row) for row in rows]
        packed = pack_glyph(packed_rows, width)
        offset = len(bitmaps)
        bitmaps.extend(packed)
        glyph_lines.append(
            f"  {{ {offset}, {width}, {GLYPH_HEIGHT}, {ADVANCE}, 0, {Y_OFFSET} }}, "
            f"// 0x{code:02X} {format_char(cp)}"
        )

    symbols = sorted(set(EXTRA_CODEPOINTS))
    symbol_lines = []
    for code, cp in zip(EXTRA_CODES, symbols):
        symbol_lines.append(f"  {{ 0x{cp:04X}, 0x{code:02X} }}, // {format_char(cp)}")

    header = f"""\
// Generated from Terminus Font 4.49.1 (ter-u12n.bdf) by tools/generate_fonts.py.
// Copyright (C) 2020 Dimitar Toshkov Zhekov.
// The font data is licensed under the SIL Open Font License 1.1; see licenses/OFL-1.1.txt.
// SPDX-License-Identifier: OFL-1.1
#pragma once
#include <stdint.h>
#include <Adafruit_GFX.h>

// Кодировка глифов в строках дисплея (один байт — один символ):
//   0x01, 0x02 — служебные переключатели стиля (жирный / акцент), не глифы;
//   0x03..0x1F, 0xC1..0xFD — дополнительные символы (см. FontCyrillicSymbols);
//   0x20..0x7E — ASCII;
//   0x7F — Ё; 0x80..0xBF — А..Я и а..я; 0xC0 — ё.
// Шрифт моноширинный: шаг курсора 7 px, высота 12 px; обычные глифы 6 px,
// а псевдографика — 7 px (без разрыва горизонтальных линий).

static const uint8_t FontCyrillicBitmaps[] PROGMEM = {{
"""

    # 12 байт в строке, как в исходном файле.
    for i in range(0, len(bitmaps), 12):
        chunk = bitmaps[i:i + 12]
        header += "  " + ", ".join(f"0x{b:02X}" for b in chunk) + ",\n"
    header += "};\n\n"
    header += "static const GFXglyph FontCyrillicGlyphs[] PROGMEM = {\n"
    header += "\n".join(glyph_lines)
    header += "\n};\n\n"
    header += (
        "// Таблица соответствия Unicode -> код глифа; отсортирована по codepoint.\n"
        "struct FontSymbol {\n"
        "  uint16_t codepoint;\n"
        "  uint8_t glyph;\n"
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
"""
    return header


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bdf", type=Path, default=DEFAULT_BDF,
                        help="путь к ter-u12n.bdf (по умолчанию ./ter-u12n.bdf)")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT,
                        help="куда записать заголовок (по умолчанию src/font_cyrillic.h)")
    args = parser.parse_args()

    if not args.bdf.is_file():
        print(f"Не найден BDF: {args.bdf}", file=sys.stderr)
        return 1

    content = generate(args.bdf)
    args.out.write_text(content, encoding="utf-8", newline="\n")
    print(f"Записан {args.out} ({len(content)} байт)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
