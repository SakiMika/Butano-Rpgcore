#!/usr/bin/env python3
"""Rebuild only Vietnamese dialogue fonts from the retained editable vfont source.

Converted map/portrait/dialog BMP assets are intentionally not recreated here;
source files required for the original one-time conversion are excluded from v13.
"""
from __future__ import annotations
import json
import struct
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
GRAPHICS = ROOT / 'graphics'
FONT = ROOT / 'font'

def save_bmp4(path: Path, width: int, height: int, pixels: list[list[int]], palette: list[tuple[int,int,int]]) -> None:
    assert width % 2 == 0
    assert len(pixels) == height and all(len(row) == width for row in pixels)
    assert len(palette) <= 16
    full_palette = (palette + [(0, 0, 0)] * 16)[:16]
    row_stride = ((width * 4 + 31) // 32) * 4
    packed = bytearray()
    for row in reversed(pixels):
        record = bytearray(((row[i] & 0xF) << 4) | (row[i + 1] & 0xF) for i in range(0, width, 2))
        record += bytes(row_stride - len(record))
        packed += record
    offset = 14 + 40 + 16 * 4
    header = struct.pack('<2sIHHI', b'BM', offset + len(packed), 0, 0, offset)
    info = struct.pack('<IiiHHIIiiII', 40, width, height, 1, 4, 0, len(packed), 2835, 2835, 16, 0)
    colors = bytes(v for r,g,b in full_palette for v in (b,g,r,0))
    path.write_bytes(header + info + colors + packed)



def generate_font() -> None:
    project = json.loads((FONT / 'vfont_project.json').read_text(encoding='utf-8'))
    chars = project['chars']
    assert chars[:95] == ''.join(map(chr, range(32,127)))
    assert len(chars) == len(project['widths']) and len(set(chars)) == len(chars)
    assert project['cell_width'] == 8 and project['cell_height'] == 14
    original = Image.open(FONT / 'vfont.gif')
    assert original.size == (128, 210)
    # Butano maps ASCII '!' (0x21) to sprite graphic index zero.
    # The width array DOES include space (ASCII 0x20) at index zero, but
    # space is not a graphics frame: Butano advances by widths[0] instead.
    # Unicode sprites follow all 94 printable ASCII frames, so including
    # a space frame causes EVERY rendered glyph to point at the previous one.
    glyph_chars = chars[1:]
    count = len(glyph_chars)
    height = count * 16
    pixels = [[0] * 8 for _ in range(height)]
    for index, char in enumerate(glyph_chars):
        source_index = index + 1   # skip the source GIF's space cell
        origin_x = (source_index % 16) * 8
        origin_y = (source_index // 16) * 14
        for yy in range(14):
            for xx in range(8):
                if original.getpixel((origin_x + xx, origin_y + yy)):
                    pixels[index * 16 + yy + 1][xx] = 1
    save_bmp4(GRAPHICS / 'dialog_font.bmp', 8, height, pixels, [(255,0,255), (28,28,37)])
    (GRAPHICS / 'dialog_font.json').write_text(
        '{"type":"sprite","height":16,"bpp_mode":"bpp_4","colors_count":16}\n',encoding='ascii')
    red_pixels = [[0] * 8 for _ in range(16)]
    red_pixels[3][3] = 1
    save_bmp4(GRAPHICS / 'dialog_font_red_palette.bmp', 8,16,red_pixels,
              [(255,0,255),(224,35,45)])
    (GRAPHICS / 'dialog_font_red_palette.json').write_text(
        '{"type":"sprite","height":16,"bpp_mode":"bpp_4","colors_count":16}\n',encoding='ascii')

    unicode_values = chars[95:]
    widths = [int(project['widths'][char]) for char in chars]
    header = [
        '#ifndef RPG_DIALOG_FONT_H', '#define RPG_DIALOG_FONT_H',
        '#include "bn_sprite_font.h"', '#include "bn_utf8_characters_map.h"',
        '#include "bn_sprite_items_dialog_font.h"',
        'namespace rpg {',
        'constexpr bn::utf8_character dialog_utf8_glyphs[] = {',
    ]
    header += [f'    {json.dumps(c, ensure_ascii=False)},' for c in unicode_values]
    header += [
        '};', 'constexpr int8_t dialog_glyph_widths[] = {',
    ]
    for i in range(0,len(widths),16):
        header.append('    ' + ', '.join(map(str,widths[i:i+16])) + ',')
    header += [
        '};',
        'constexpr bn::span<const bn::utf8_character> dialog_utf8_span(dialog_utf8_glyphs);',
        'constexpr auto dialog_utf8_map = bn::utf8_characters_map<dialog_utf8_span>();',
        'constexpr bn::sprite_font dialog_font(',
        '    bn::sprite_items::dialog_font, dialog_utf8_map.reference(), dialog_glyph_widths);',
        '} // namespace rpg', '#endif', ''
    ]
    (ROOT / 'include' / 'rpg_dialog_font.h').write_text('\n'.join(header), encoding='utf-8')
    print(f'Generated Vietnamese dialog font with {count} 8x16 glyph frames (! through ~ and {len(unicode_values)} UTF-8 extras; no sprite for space)')



if __name__ == '__main__':
    generate_font()
