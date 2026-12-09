#!/usr/bin/env python3
"""Regression: Butano maps ASCII !->graphic 0, UTF-8->graphic 94+index.

A space only uses the first width value (not a graphic frame).  This checks
actual pixels and indexes for the full glyph set, not just the font's size.
"""
from pathlib import Path
from PIL import Image
import json
import re
import unicodedata

ROOT = Path(__file__).resolve().parents[1]
meta = json.loads((ROOT / 'font/vfont_project.json').read_text(encoding='utf-8'))
chars = meta['chars']
assert chars[:95] == ''.join(map(chr, range(32, 127)))
assert all(unicodedata.normalize('NFC', c) == c for c in chars)
source = Image.open(ROOT / 'font/vfont.gif')
output = Image.open(ROOT / 'graphics/dialog_font.bmp')
assert source.size == (128, 210)
assert output.size == (8, (len(chars) - 1) * 16)
assert output.mode == 'P'

header = (ROOT / 'include/rpg_dialog_font.h').read_text(encoding='utf-8')
utfs = re.search(r'dialog_utf8_glyphs\[\] = \{(.*?)\};', header, re.S)
assert utfs, 'UTF8 map missing'
utf8_values = re.findall(r'"([^"\n]+)"', utfs.group(1))
assert utf8_values == list(chars[95:]), 'UTF8 codepoints not in source order'
widths = re.search(r'dialog_glyph_widths\[\] = \{(.*?)\};', header, re.S)
assert widths, 'Font widths missing'
width_values = list(map(int, re.findall(r'-?\d+', widths.group(1))))
assert width_values == [meta['widths'][c] for c in chars], 'Width list must retain space at position 0'

for char in chars[1:]:
    index = ord(char) - ord('!') if ord(char) <= ord('~') else 94 + utf8_values.index(char)
    source_index = chars.index(char)
    assert index == source_index - 1, (char, index, source_index)
    x = (source_index % 16) * 8
    y = (source_index // 16) * 14
    original_pixels = source.crop((x, y, x + 8, y + 14))
    frame_pixels = output.crop((0, index * 16 + 1, 8, index * 16 + 15))
    assert frame_pixels.tobytes() == original_pixels.tobytes(), (
        f'Butano graphics index {index} points to incorrect glyph {char!r}'
    )
    # Widths are read at graphics_index+1, unlike the graphic frame index.
    assert width_values[index + 1] == meta['widths'][char]

for text in ('Cố Vấn', 'Bạn đã thấy chữ tiếng Việt.', 'Đây là một hội thoại.', 'Ritsu',
             'Hệ thống', 'Tuyệt vời! Chữ màu đỏ'):
    assert unicodedata.normalize('NFC', text) == text
    assert set(text) <= set(chars)
    indexes = [(ord(c) - 33 if ord(c) <= 126 else 94 + utf8_values.index(c))
               for c in text if c != ' ']
    assert all(0 <= i < len(chars) - 1 for i in indexes)

print(f'Butano font graphics mapping: {len(chars)-1} glyph frames / {len(chars)} widths / {len(utf8_values)} UTF-8 glyphs PASSED')
