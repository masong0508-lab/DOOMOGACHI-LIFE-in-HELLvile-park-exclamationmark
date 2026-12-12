#!/usr/bin/env python3
# doomo-generator
"""Bake the GBA Bone materials and sky into indexed ROM pixels."""
import argparse
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent

# The larger motifs keep eyes, mortar and window leading visible at 48 rays.
SKULL = (
    '   hhhhhhh   ',
    '  hhhhhhhhm  ',
    ' hhhhhhhmmms ',
    ' hhhhmmmmmsd ',
    ' hdddmmdddsd ',
    ' mdddmmdddsd ',
    ' mdddmsdddsd ',
    ' mmmmmddsssd ',
    '  mmmssssdd  ',
    '   smmssdd   ',
    '   smdmdsd   ',
    '   smmmmdd   ',
    '    ddddd    ',
)
SKULL_COLORS = {'h': ('BONE', 6), 'm': ('BONE', 5), 's': ('BONE', 3), 'd': ('WOOD', 1)}


def bone_wall(x, y):
    # A lancet frame surrounds a recessed skull plaque. Its main edges
    # are at least two full-resolution texels wide, including the jambs.
    dx = abs(2 * x - 31) // 2
    spring = 2 + dx // 2 + dx * dx // 90
    edge = min(14 - dx, y - spring)
    if y >= 25:
        if y < 28:
            return 'BONE', (6, 5, 2)[y - 25]
        return 'BONE', 2 if y > 28 and x % 8 < 3 else 3
    if edge < 0:
        return 'BONE', 2 if y % 5 == 0 or (x + y // 5 * 4) % 12 == 0 else 3
    if edge <= 2:
        return 'BONE', (2, 6 if x < 16 else 5, 3)[edge]
    if 9 <= x < 22 and 9 <= y < 22:
        ink = SKULL[y - 9][x - 9]
        if ink != ' ':
            return SKULL_COLORS[ink]
    return 'STONE', 1 if y < 17 else 2


def carved_mosaic(x, y):
    border = min(x, 31 - x, y, 31 - y)
    if border < 4:
        return 'BONE', (1, 5, 4, 1)[border]
    u, v = (x - 3) // 2, (y - 3) // 2
    if 0 <= u < 13 and 0 <= v < 13:
        ink = SKULL[v][u]
        if ink != ' ':
            return ('BONE', 7) if ink == 'h' else SKULL_COLORS[ink]
    return 'WOOD', 2 if y < 20 else 3


def stained_glass(x, y):
    u, v = min(x, 31 - x), min(y, 31 - y)
    border = min(u, v)
    if border < 3:
        return 'BONE', (1, 4, 2)[border]
    # The rosette has thick common lead lines and a small amber centre.
    d = abs(2 * x - 31) + abs(2 * y - 31)
    if d <= 10:
        return 'CANDY', 6 if y < 16 else 5
    if d <= 14 or u == 15 or v == 15:
        return 'WOOD', 1
    if d <= 28:
        return ('VAPE', 6) if (x < 16) == (y < 16) else ('SKY', 5)
    return 'VAPE', 4 if (x + y) % 32 < 16 else 5


def brick(x, y):
    u, v = (x + 8 * (y // 8)) % 16, y % 8
    if u == 0 or v == 0:
        return 'STONE', 0
    if v == 1 or u == 1:
        return 'FLESH', 4
    if v >= 6 or u == 15:
        return 'BLOOD', 2
    return 'BLOOD', 4 if (x + 8 * (y // 8)) // 16 % 2 else 3


def red_paving(x, y):
    # Dark clinker herringbone laid between the pale aisle and skull walls.
    course = (x // 4 - y // 4) % 4
    u, v = (y % 4, x % 4) if course >= 2 else (x % 4, y % 4)
    u += 4 * (3 - course if course >= 2 else course)
    if u == 0 or v == 0:
        return 'BLOOD', 2
    return 'BLOOD', 4 if v == 1 else 3


def coffered_vault(x, y):
    # Broad stone ribs and one recessed panel per tile keep the vault
    # distinct from the warmer skull masonry below it.
    u, v = min(x, 31 - x), min(y, 31 - y)
    rim = min(u, v, (u + v - 4) // 2)
    if rim < 2:
        return 'STONE', 3
    if rim < 5:
        return 'BONE', 4
    if rim < 7:
        return 'STONE', 1
    return 'STONE', 2


def bone_slab(x, y):
    # The horizontal side of the same stone has broad joints and a
    # worn face. The vertical side keeps the original carved reliefs.
    u, v = (x + 8 * (y // 16)) % 32, y % 16
    if u < 2 or v < 2:
        return 'WOOD', 2
    if u < 4 or v < 4:
        return 'WOOD', 5
    return 'WOOD', 4 if v < 13 and u < 29 else 3


def chapel_flagstone(x, y):
    # Terracotta keeps the red route visible beside the neutral steps.
    u, v = (x + 16 * (y // 16)) % 32, y % 16
    if u < 2 or v < 2:
        return 'BLOOD', 2
    if u < 4 or v < 4:
        return 'BLOOD', 5
    return 'BLOOD', 4 if v < 13 and u < 29 else 3


def sky(x, y):
    # Panoramic ash banks, a black eclipse and narrow ossuary towers. Work
    # in the GBA's 128x48 design grid. The renderer expands both axes 2x.
    near = 41 - abs((x + 7) % 32 - 16) // 4
    if y >= near:
        return 'BLOOD', 2 if y == near and x % 8 < 4 else 0
    for cx, top in ((4, 26), (15, 30), (31, 15), (34, 23), (65, 21),
                    (83, 17), (89, 25), (107, 27), (118, 24)):
        dx = abs(x - cx)
        if y >= top and dx <= min(2, (y - top) // 3):
            if x == cx and top + 8 <= y <= top + 10:
                return 'LAVA', 5
            return 'STONE', 2 if x < cx else 1
    if y >= 40 - abs((x - 1) % 32 - 16) // 3:
        return 'FLESH', 3
    sun = (4 * (x - 96)) ** 2 + (y - 22) ** 2
    if sun < 40:
        return 'STONE', 0
    if sun < 60:
        return 'CANDY', 6
    if sun < 85:
        return 'LAVA', 5
    roll = (abs((3 * x) % 128 - 64) - 32) // 8
    plume = abs((x + 5) % 32 - 16) // 3
    rim = 14 + roll + plume
    if plume > 1 and rim - plume <= y < rim:
        if y == rim - 1 and plume > 3:
            return 'FLESH', 4
        return 'STONE', 1
    height = y - roll // 2
    if height >= 34:
        return 'PEACH', 3
    if height >= 29:
        return 'PEACH', 2
    if height >= 23:
        return 'FLESH', 3
    if height >= 15:
        return 'FLESH', 2
    return 'VAPE', 1 if height >= 8 else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out-root', type=Path, default=ROOT)
    args = parser.parse_args()
    tiles = (bone_wall, carved_mosaic, stained_glass, brick, red_paving,
             coffered_vault, bone_slab, chapel_flagstone)
    lines = ['/* Generated by tools/gen_gba_bone_materials.py. */',
             '#define BONE_P(r, s) PAL_RAMP(RAMP_##r, s), PAL_RAMP(RAMP_##r, s)',
             '#define BONE_ROW(...) __VA_ARGS__, __VA_ARGS__,']
    for tile in tiles:
        lines.append(f'ALIGN4 static const uint8_t {tile.__name__}_pixels[DOOMO_TEX_SIZE_PX] = {{')
        for y in range(32):
            row = ','.join(f'BONE_P({r},{s})' for r, s in (tile(x, y) for x in range(32)))
            lines.append(f'    BONE_ROW({row})')
        lines.append('};')
    lines.append('ALIGN4 static const uint8_t bone_sky_pixels[256 * 96] = {')
    for y in range(48):
        row = [f'BONE_P({r},{s})' for r, s in (sky(x, y) for x in range(128))]
        chunks = [','.join(row[i:i + 16]) for i in range(0, len(row), 16)]
        lines.extend(['    BONE_ROW(' + ',\n             '.join(chunks) + ')'])
    lines += ['};', '#undef BONE_ROW', '#undef BONE_P']
    out = args.out_root / 'gba/src/bone_materials.inc'
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
