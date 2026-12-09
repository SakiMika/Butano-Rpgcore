"""Check sprite and two BGs are valid and share a palette. Requires Pillow."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
GFX = ROOT / 'graphics'
sprite = Image.open(GFX / 'ritsu.bmp')
bg = Image.open(GFX / 'ktx_inside.bmp')
overlay = Image.open(GFX / 'ktx_inside_overlay.bmp')
assert sprite.mode == bg.mode == overlay.mode == 'P'
assert sprite.size == (16, 288)  # 9 sprite frames of 16x32
assert bg.size == overlay.size == (256, 256)
assert bg.getpalette() == overlay.getpalette(), 'BG and overlay must share 8bpp palette'
assert sprite.getpalette()[:3] == [255, 0, 255], 'Sprite transparent color must be palette entry 0'
assert bg.getpalette()[:3] == [255, 0, 255]
from struct import unpack_from
for name in ('collision_block.bmp', 'collision_foot.bmp'):
    path = GFX / name
    data = path.read_bytes()
    assert data[:2] == b'BM'
    assert unpack_from('<H', data, 28)[0] == 4, 'Debug sprite must be 4BPP'
    assert unpack_from('<I', data, 30)[0] == 0, 'BMP must be uncompressed'
    image = Image.open(path)
    assert image.size == (16, 16)
    assert image.getpalette()[:3] == [255, 0, 255], 'Transparent palette entry'
    assert max(image.tobytes()) < 16
print('RPG source and collision debug asset tests PASSED')
