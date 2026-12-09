#!/usr/bin/env python3
"""Self-contained QA for exported Butano dialogue and NPC graphics."""
import json
import struct
import unicodedata
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
GFX = ROOT / 'graphics'
meta = json.loads((ROOT / 'font/vfont_project.json').read_text(encoding='utf-8'))
chars = meta['chars']
assert chars[:95] == ''.join(chr(n) for n in range(32, 127))
assert len(chars) == len(meta['widths']) == 238
assert len(set(chars)) == len(chars)


def check_bmp(name, size, expected_bpp, asset_type, height=None):
    bmp = GFX / (name + '.bmp')
    jsn = GFX / (name + '.json')
    im = Image.open(bmp)
    data = bmp.read_bytes()
    assert im.mode == 'P' and im.size == size, (name, im.size)
    assert struct.unpack_from('<H', data, 28)[0] == expected_bpp, name
    settings = json.loads(jsn.read_text(encoding='utf-8'))
    assert settings['type'] == asset_type, name
    assert settings['bpp_mode'] == 'bpp_' + str(expected_bpp), name
    if height is not None:
        assert settings['height'] == height, name
    assert im.getpalette()[:3] == [255, 0, 255], (name, im.getpalette()[:3])
    if expected_bpp == 4:
        assert max(im.tobytes()) < 16, name
    return im


bg_names = ('dialog', 'speech_leftbg', 'speech_rightbg', 'shout_leftbg',
            'shout_rightbg', 'think_leftbg', 'think_rightbg')
for name in bg_names:
    img = check_bmp(name, (256, 256), 4, 'regular_bg')
    assert max(img.tobytes()) <= 2, name

check_bmp('covan', (32, 288), 4, 'sprite', 32)
check_bmp('covan_avt', (64, 128), 4, 'sprite', 64)
check_bmp('ritsu_avt', (64, 128), 4, 'sprite', 64)
font = check_bmp('dialog_font', (8, (len(chars)-1)*16), 4, 'sprite', 16)
assert max(font.tobytes()) <= 1
check_bmp('dialog_font_red_palette', (8, 16), 4, 'sprite', 16)
aspr = check_bmp('aspr', (16, 32), 4, 'sprite', 16)
assert aspr.crop((0, 0, 16, 16)).tobytes() != aspr.crop((0, 16, 16, 32)).tobytes()

code = (ROOT / 'src/dialogsystem.cpp').read_text(encoding='utf-8')
main = (ROOT / 'src/main.cpp').read_text(encoding='utf-8')
assert '_avatar_top->set_bg_priority(1);' in code
assert '_avatar_bottom->set_bg_priority(1);' in code
assert '_avatar_top->set_horizontal_flip(true);' in code
assert '_avatar_bottom->set_horizontal_flip(true);' in code
assert '_bg->set_priority(0);' in code
assert '_overlay.set_priority(2);' in main
assert '_overlay.set_priority(0);' in main
assert '_indicator_button->set_bg_priority(0);' in code
assert 'bn::sprite_items::aspr' in code
assert 'npc_tile_x = 8;' in main and 'npc_tile_y = 11;' in main
assert 'if(_debug_visible)' in main and '_dialog.show(' in main

for phrase in ('Cố Vấn', 'Ritsu', 'Hệ thống', 'Chào Ritsu!', 'Đây là kiểu suy nghĩ',
               'Tuyệt vời!', 'Chữ màu đỏ'):
    assert phrase == unicodedata.normalize('NFC', phrase)
    assert set(phrase) <= set(chars), phrase
print('Self-contained dialog assets, UTF-8 and layering tests PASSED')
