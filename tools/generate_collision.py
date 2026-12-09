#!/usr/bin/env python3
"""Validate maps/ktx_inside_collision.txt and produce C++ collision data."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'maps' / 'ktx_inside_collision.txt'
OUTPUT = ROOT / 'include' / 'rpg_collision_data.h'
WIDTH = 16
HEIGHT = 16

def main() -> int:
    rows = []
    for line_number, line in enumerate(SOURCE.read_text(encoding='utf-8-sig').splitlines(), 1):
        if not line.strip():
            continue
        columns = [entry.strip() for entry in line.split(',')]
        # The original input file has a trailing comma on each line.
        if columns[-1] == '':
            columns.pop()
        if len(columns) != WIDTH:
            raise ValueError(f'Line {line_number}: expected {WIDTH} columns, got {len(columns)}')
        if any(value not in ('0', '1') for value in columns):
            raise ValueError(f'Line {line_number}: collision must contain only 0 or 1')
        rows.append([int(value) for value in columns])

    if len(rows) != HEIGHT:
        raise ValueError(f'Expected {HEIGHT} rows, got {len(rows)}')

    body = '\n'.join('    { ' + ', '.join(map(str, row)) + ' },' for row in rows)
    generated = f"""// AUTO-GENERATED: tools/generate_collision.py (do not edit manually).
// Grid layout: collision_grid[y][x]. 0 = walkable; 1 = blocked.
#ifndef RPG_COLLISION_DATA_H
#define RPG_COLLISION_DATA_H
namespace rpg
{{
    constexpr int collision_width = {WIDTH};
    constexpr int collision_height = {HEIGHT};
    constexpr unsigned char collision_grid[collision_height][collision_width] = {{
{body}
    }};
}}
#endif
"""
    # Keep generated header identical if no values changed (avoids rebuild loops).
    if not OUTPUT.exists() or OUTPUT.read_text(encoding='utf-8') != generated:
        OUTPUT.write_text(generated, encoding='utf-8')
        print(f'Collision header updated: {OUTPUT}')
    else:
        print('Collision header unchanged (16x16).')
    return 0

if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        print(f'Collision generation failed: {error}', file=sys.stderr)
        sys.exit(1)
