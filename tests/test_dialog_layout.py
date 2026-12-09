#!/usr/bin/env python3
"""Regression: nameplate centers, A-button clearance, Vietnamese demo line lengths."""
from pathlib import Path
from PIL import Image
import json
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / 'src/dialogsystem.cpp').read_text(encoding='utf-8')
MAIN = (ROOT / 'src/main.cpp').read_text(encoding='utf-8')
WIDTHS = json.loads((ROOT / 'font/vfont_project.json').read_text(encoding='utf-8'))['widths']


def helper_values(name):
    m = re.search(r'int ' + name + r'\(dialog_box_type box\).*?\{(.*?)\}', SOURCE, re.S)
    assert m, f'Missing {name}'
    vals = re.search(r'return left_side\(box\) \? (-?\d+) : (-?\d+);', m.group(1))
    assert vals, f'Cannot parse values of {name}'
    return tuple(int(x) for x in vals.groups())


names = helper_values('name_center_x')
starts = helper_values('text_start_x')
ends = helper_values('text_end_x')
buttons = helper_values('indicator_x')
assert names == (-45, 44), names
assert starts == (-64, -114), starts
assert ends == (96, 48), ends
assert buttons == (108, 60), buttons
assert '_avatar_top->set_horizontal_flip(true);' in SOURCE
assert '_avatar_bottom->set_horizontal_flip(true);' in SOURCE
assert 'if(! is_left)' in SOURCE

for side, value in (('left', names[0]), ('right', names[1])):
    im = Image.open(ROOT / f'graphics/speech_{side}bg.bmp').convert('RGB')
    # Transparent and nameplate BG are from the source 256x256 image.
    screen = im.crop((8, 48, 248, 208))
    pure_white = [x for x in range(240) if screen.getpixel((x, 114)) == (255, 255, 255)]
    assert pure_white
    assert value + 120 == (min(pure_white) + max(pure_white)) // 2

for i in range(2):
    btn_left = buttons[i] - 8
    assert btn_left - ends[i] == 4, (i, btn_left, ends[i])
    assert ends[i] > starts[i]

# Demo strings deliberately fill the first line close to ASpr without overlap.
right_line = 'Vâng! Em đã thấy cả avatar và'
left_line = 'Chào Ritsu! Em hãy nhấn A để'
shout_line = 'Tuyệt vời! Chữ màu đỏ cũng'
for line, side in ((right_line, 1), (left_line, 0), (shout_line, 0)):
    width = sum(WIDTHS[ch] for ch in line)
    assert width <= ends[side] - starts[side], (line, width)
    assert buttons[side] - 8 - (starts[side] + width) >= 4

assert 'Vâng! Em đã thấy cả avatar và\\ntên nhân vật.' in MAIN
assert 'Chào Ritsu! Em hãy nhấn A để\\nxem đoạn hội thoại.' in MAIN
assert 'Tuyệt vời! \\\\e(Chữ màu đỏ) cũng\\nhoạt động rồi!' in MAIN
print('Dialog layout: centered both names, mirrored right avatar, 4px ASpr clearance PASSED')
