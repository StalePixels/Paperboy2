"""Paints the 256 tiles of the map: art/tiles/*.png, and the newspaper's title.

Each pixel of a tile has a colour of the original. A colour is a material, by
default from DEFAULT, or from OVER for some tiles. Black is a line: it takes the
dark tone of the material beside it, unless the tile says that black is a
material of its own. A chequered area is a middle tone. Then light comes from
the top left: a pixel after a line is lighter, a pixel before a line is darker.
"""
import os

from common import ROOT, Palette, attribute, original, save

RAMPS = [
    ('asphalt', '111 112 222 333 334 444'),
    ('paving', '222 333 443 444 554 555 665 666'),
    ('grass', '010 020 030 130 140 250 260 371'),
    ('hedge', '010 011 020 030 130 141 251 362'),
    ('dirt', '210 311 321 431 532 542 653 764'),
    ('sand', '321 431 542 653 763 764 775'),
    ('wall', '334 445 555 665 766 776 777'),
    ('shade', '222 333 433 444 554 665'),
    ('roof', '200 300 400 510 520 631 742'),
    ('tile', '100 200 300 400 410 520 631'),
    ('wood', '210 320 430 540 650 751 762 773'),
    ('water', '002 013 024 035 136 247 467 777'),
    ('door', '001 002 013 024 135 246'),
    ('glass', '001 012 123 235 356 567 777'),
    ('bark', '100 210 310 420 531 642 753'),
    ('leaf', '020 120 230 340 451 561 662 773'),
    ('stone', '111 222 333 334 445 556 667 777'),
    ('dark', '000 111 112 122 223 233 334'),
    ('slate', '001 011 112 122 123 234 345'),
    ('cone', '200 410 520 620 730 741 764'),
    ('white', '333 444 555 666 777'),
    ('red', '200 300 500 600 710 733'),
    ('gold', '310 420 530 640 750 761 773'),
    ('metal', '001 112 223 334 445 556 677'),
    ('cyan', '012 023 034 145 256 467'),
    ('ink', '000 111 222 333'),
    ('paper', '333 444 554 665 666 776 777'),
]
PALETTE = Palette(RAMPS)

# The base level of a material, and the level of a line in it.
BASE = {'asphalt': (3, 1), 'paving': (5, 2), 'grass': (4, 2), 'hedge': (4, 1), 'dirt': (5, 2),
        'sand': (4, 2), 'wall': (5, 1), 'shade': (4, 1), 'roof': (4, 1), 'tile': (3, 1),
        'wood': (5, 1), 'water': (3, 1), 'door': (3, 1), 'glass': (2, 0), 'bark': (4, 0),
        'leaf': (4, 1), 'stone': (4, 1), 'dark': (3, 0), 'slate': (3, 1), 'cone': (4, 1),
        'white': (3, 0), 'red': (3, 0), 'gold': (4, 1), 'metal': (4, 0), 'cyan': (4, 1),
        'ink': (1, 0), 'paper': (5, 0)}

# Colours of the original, 8 and up bright.
DEFAULT = {1: 'water', 9: 'water', 2: 'tile', 10: 'roof', 3: 'gold', 11: 'gold', 4: 'grass', 12: 'grass',
           5: 'cyan', 13: 'cyan', 6: 'dirt', 14: 'wood', 7: 'paving', 15: 'wall'}


def tiles(*parts):
    out = []
    for p in parts:
        if isinstance(p, tuple):
            out += range(p[0], p[1] + 1)
        else:
            out.append(p)
    return out


OVER = {}


def over(which, **colours):
    """c7='asphalt' sets a colour, black='slate' makes black a material."""
    for t in which:
        OVER.setdefault(t, {}).update({('black' if k == 'black' else int(k[1:])): v for k, v in colours.items()})


over(tiles(0x00, 0x04, 0x16), c7='asphalt')
over(tiles(0x4B, 0x42, 0x43, 0x48, 0x34, 0x38, 0x32, 0x8C, 0x55, 0x79, 0x8B, 0xBD), c7='shade')
over(tiles(0x36), c7='shade')
over(tiles((0x91, 0x9D), 0xA6, 0xA7, 0xD1, 0xD2, 0xD3, 0xD4, 0xBC, (0xB9, 0xBB)), c7='shade', c4='slate', c12='slate', black='slate')
over(tiles(0x9E, 0xA2, 0x95, 0x96), c7='shade')
over(tiles(0x98), c7='shade', c4='grass', c12='grass')
over(tiles(0xD2, 0xD4, 0xD1, 0xD3), c2='red', black='dark')
over(tiles(0xBC, 0xB9, 0xBA, 0xBB), c4='slate', c12='slate')
over(tiles(0xBE, 0xBF, 0xC0, 0xC1, 0xE6), black='glass')
over(tiles(0xEA, 0xEB), black='glass', c15='white')
over(tiles(0x6C, 0x6D, 0x6E, 0x6F), black='dark')
over(tiles(0xC9, 0xCA, 0xCB, 0xD5, 0xD6, 0xE5), c1='door', c9='door', c6='gold', c14='gold')
over(tiles((0x5F, 0x64)), c6='leaf', c14='leaf', c4='hedge', c12='grass')
over(tiles(0x60, 0x61, 0x63, 0x64, 0x65), c4='hedge')
over(tiles((0x62, 0x6B)), c2='bark', c10='bark')
over(tiles(0x64, 0x67, 0x6A), c2='bark', c10='bark', c14='bark', c6='bark')
over(tiles(0x06, 0x2B, 0x77, 0x7A, 0x7C), c12='hedge', c4='hedge')
over(tiles(0x8A, 0x4D, 0x50, 0x51, (0x5C, 0x5E), 0x72, 0x87, 0x88, 0x89, 0xD7, 0xD8, 0xD9), c15='white')
over(tiles(0x0B, 0x2A, (0xF3, 0xF6), 0xFA, 0xFB), c14='sand', c6='sand')
over(tiles(0xF6, 0xFA), c12='grass')
over(tiles(0x2C, 0xF4), c14='sand')
over(tiles(0x0E, 0x0F), c14='gold', black='ink')
over(tiles(0x0C, 0xF2), c14='sand', c10='cone', c2='cone')
over(tiles(0x0D, 0x1D), c14='sand', c10='red', c15='white', c2='red')
over(tiles(0x1B, 0x1F, 0x1C), c10='red', c2='red')
over(tiles(0xF7, 0xF8), c13='cyan', c5='cyan', c14='sand')
over(tiles(0x28, 0xC8, 0xFF, 0xD0), c10='red', c2='red', c13='cyan', c15='white')
over(tiles(0xFF), c13='cyan')
over(tiles(0x8D, 0x8E, 0x8F, 0x90), c15='stone', black='dark')
over(tiles(0x53, 0x54), c7='hedge')
over(tiles(0x41), black='metal')
over(tiles(0x4C, 0x56, 0x5B, 0xB8, 0x58, 0x40, 0xA3, 0xA4, 0xA8, 0xB5, 0xB7, 0xB6), c10='red', c2='red')
over(tiles(0x23, 0x27, 0x7F, 0x58, 0xA3, 0xA4, 0xA8, 0xB5, 0xB6, 0xB7, 0xD0), c15='stone', c7='stone')
over(tiles(0x5B, 0xB8), c10='dirt', c2='dirt')
over(tiles(0x06), black='hedge')
over(tiles(0x4C, 0x56, 0xD0), c10='bark', c2='bark')
over(tiles(0x46, 0x4E, 0x4F, 0x59, (0x80, 0x86), 0x21, 0xA0, 0xA1, (0xA9, 0xB7), 0xCE, 0xCF, 0xE9, 0xEE,
           0xF9, 0x37, 0x30, (0xFC, 0xFE)), c15='stone', c7='stone', c13='slate', c5='slate')
over(tiles(0xE9, 0x59, 0xAB, 0x21, 0x4E), black='slate')
over(tiles(0xDD, 0xDE, 0xDF, 0xE0, 0xE1, 0xE2, 0x4A), c15='wall')
over(tiles(0xC2, 0xC3, 0x7E), c2='tile', c10='tile')
over(tiles(0xE3, 0xE4, 0xE6, 0xE7), c10='roof')


# Tiles with the kerb: the part that is road.
ROAD = {n: {(x, y): f(x, y) for y in range(16) for x in range(16)} for n, f in {
    0x01: lambda x, y: x < y,
    0x04: lambda x, y: True,
    0x07: lambda x, y: y > 4,
    0x10: lambda x, y: x < y,
    0x12: lambda x, y: x < y,
    0x15: lambda x, y: x > y - 2,
    0x16: lambda x, y: y < 12,
    0x2D: lambda x, y: y > 4 or x < y,
}.items()}


def around(x, y):
    return [(x + i, y + j) for j in (-1, 0, 1) for i in (-1, 0, 1)
            if (i or j) and 0 <= x + i < 16 and 0 <= y + j < 16]


def paint(memory, n):
    bits = memory[0x6300 + 32 * n:0x6320 + 32 * n]
    attr = memory[0x8400 + 4 * n:0x8404 + 4 * n]
    colour = {}
    for y in range(16):
        for x in range(16):
            ink, paper = attribute(attr[(y >> 3) * 2 + (x >> 3)])
            colour[x, y] = ink if bits[y * 2 + (x >> 3)] >> (7 - x % 8) & 1 else paper
    names = dict(DEFAULT)
    names.update(OVER.get(n, {}))
    black = names.get('black')
    for (x, y), road in ROAD.get(n, {}).items():
        colour[x, y] = colour[x, y] and (16 if road else 7)
        # the shadow of the kerb lies on the road
    names[16] = 'asphalt'
    material = {}
    for p, c in colour.items():
        if c:
            material[p] = names[c]
    line = {}
    for (x, y), c in colour.items():
        if c:
            continue
        near = [material[q] for q in around(x, y) if colour[q]]
        if n in ROAD:
            near = ['asphalt' if ROAD[n][x, y] else 'paving']
        thick = sum(1 for q in around(x, y) if not colour[q])
        if black and (thick >= 4 or not near):
            line[x, y] = black
        elif near:
            line[x, y] = max(sorted(set(near)), key=near.count)
    for (x, y), c in colour.items():            # inside a black area
        if not c and (x, y) not in line:
            far = [(abs(a - x) + abs(b - y), a, b) for (a, b) in material]
            line[x, y] = material[min(far)[1:]] if far else (black or 'dark')

    def chequered(x, y):
        four = [(x + i, y + j) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))]
        four = [q for q in four if q in colour]
        eight = [q for q in ((x + 1, y + 1), (x - 1, y - 1), (x + 1, y - 1), (x - 1, y + 1)) if q in colour]
        c = colour[x, y]
        return (all((colour[q] == 0) != (c == 0) for q in four)
                and sum((colour[q] == 0) == (c == 0) for q in eight) >= len(eight) - 1)

    out = []
    for y in range(16):
        for x in range(16):
            c = colour[x, y]
            if c:
                name = material[x, y]
                level, dark = BASE[name]
                if chequered(x, y):
                    level = (level + dark + 1) // 2
                else:
                    if colour.get((x, y - 1), 1) == 0 or colour.get((x - 1, y), 1) == 0:
                        level += 1
                    elif colour.get((x, y + 1), 1) == 0:
                        level -= 1
            else:
                name = line[x, y]
                level, dark = BASE[name]
                if chequered(x, y):
                    level = (level + dark) // 2
                elif black == name:
                    lit = colour.get((x, y - 1), 0) or colour.get((x - 1, y), 0)
                    level = dark if lit else dark + 1
                else:
                    level = dark
            out.append(PALETTE.at(name, level))
    return special(n, out, colour)


def special(n, out, colour):
    """Tiles with a texture of their own."""
    def put(x, y, name, level):
        out[y * 16 + x] = PALETTE.at(name, level)

    if n == 0x00:                               # the road: a few stones, no pattern to see
        for x, y in ((3, 2), (11, 5), (6, 9), (14, 12), (1, 13)):
            put(x, y, 'asphalt', 4)
        for x, y in ((8, 1), (2, 7), (13, 9), (9, 14)):
            put(x, y, 'asphalt', 2)
    if n == 0x4B:                               # a rendered wall in the shade
        for x, y in ((2, 3), (10, 6), (5, 11), (13, 14)):
            put(x, y, 'shade', 3)
    if n == 0x57:
        for x, y in ((4, 2), (12, 7), (7, 12)):
            put(x, y, 'wall', 4)
    if n == 0x22:                               # crests of the waves
        for (x, y), c in colour.items():
            if c == 15:
                put(x, y, 'water', 6)
            elif c and (x, y - 1) in colour and colour[x, y - 1] == 15:
                put(x, y, 'water', 2)
    if n in (0x21, 0x23, 0x24, 0x25, 0x27, 0x82, 0x84, 0x86, 0xB8):
        for (x, y), c in colour.items():
            if c == 15 and any(colour[q] in (1, 9) for q in around(x, y)) \
                    and sum(colour[q] == 15 for q in around(x, y)) < 3:
                put(x, y, 'water', 6)
    if n in (0xBE, 0xBF, 0xC0, 0xC1, 0xEA, 0xEB, 0xE6):     # light on the glass
        for (x, y), c in colour.items():
            if c == 15 and sum(colour[q] == 0 for q in around(x, y)) >= 5:
                put(x, y, 'glass', 5)
    return out


def main():
    memory = original()
    for sheet in range(8):
        pixels = []
        for n in range(32 * sheet, 32 * sheet + 32):
            pixels += paint(memory, n)
        save('tiles/%d' % sheet, (16, 512), pixels, PALETTE)
    pixels = []
    bits = memory[0xC151:0xC151 + 19 * 17]
    for y in range(19):
        for x in range(136):
            on = bits[y * 17 + (x >> 3)] >> (7 - x % 8) & 1
            pixels.append(PALETTE.at('ink', 1 if y < 10 else 0) if on else PALETTE.at('paper', 5))
    save('parts/title', (136, 19), pixels, PALETTE)


# The colours of text: the original's 0 to 7, each for the top, the middle and
# the bottom of a letter, then for a background.
TEXT = [('ink', 1, 0, 0, 0), ('water', 4, 3, 2, 1), ('red', 4, 3, 2, 2), ('gold', 3, 2, 1, 1),
        ('grass', 7, 6, 5, 3), ('cyan', 5, 4, 3, 2), ('gold', 6, 5, 4, 3), ('white', 4, 3, 2, 1)]


def header():
    lines = ['/* Indexes of the world palette. tools/art/tiles.py writes this file. */',
             '#ifndef COLOURS_H', '#define COLOURS_H', '', '#define TEXT_COLOURS { \\']
    for name, a, b, c, d in TEXT:
        lines.append('    { %d, %d, %d, %d }, \\' % tuple(PALETTE.at(name, v) for v in (a, b, c, d)))
    lines += ['}', '#define COL_PAGE %d' % PALETTE.at('paper', 5), '#define COL_EDGE %d' % PALETTE.at('paper', 2),
              '#define COL_RULE %d' % PALETTE.at('ink', 0), '#define COL_PRINT %d' % PALETTE.at('ink', 3),
              '#define COL_BLACK %d' % PALETTE.at('dark', 0), '', '#endif', '']
    with open(os.path.join(ROOT, 'src/game/colours.h'), 'w') as f:
        f.write('\n'.join(lines))


if __name__ == '__main__':
    header()
    main()
