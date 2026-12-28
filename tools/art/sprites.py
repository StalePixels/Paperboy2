"""Paints the sprites: art/sprites/*.png and art/girl/ride.png.

A sprite has one group of 16 colours, because it is a 4-bit hardware sprite. In
each group, colour 3 is not used: it is the transparent one.

The original has only lines. What the lines enclose is filled, by zones: a zone
is a rectangle with a material. A pixel after a line is lighter, one before a
line is darker. A line takes the dark tone of its zone when the zone says so.
"""
from common import CLEAR, original, rgb, save

GROUPS = [
    # 0 the boy
    dict(k='000', cap='300 500 733', skin='421 531 753', coat='302 505 727', blue='013 025 147', metal='333 555'),
    # 1 the girl
    dict(k='000', cap='430 650 772', skin='421 531 753', coat='012 024 146', blue='402 604 736', metal='333 555'),
    # 2 the dog, the cowboy, the sofa
    dict(k='000', brown='210 420 631', tan='530 652 764', red='300 500 710', blue='013 136', white='555 777', grey='333'),
    # 3 to 6 the car, in the four colours of the original
    dict(k='000', body='530 640 760 775', glass='012 135 467', metal='222 444 666', lamp='730', white='777', dark='111 112'),
    dict(k='000', body='020 040 160 373', glass='012 135 467', metal='222 444 666', lamp='730', white='777', dark='111 112'),
    dict(k='000', body='023 045 157 477', glass='012 135 467', metal='222 444 666', lamp='730', white='777', dark='111 112'),
    dict(k='000', body='200 400 610 743', glass='012 135 467', metal='222 444 666', lamp='730', white='777', dark='111 112'),
    # 7 papers, ghosts, glass, water
    dict(k='000', white='445 556 667 777', print='334', gold='530 640 762', red='500 710', water='035 146 257 567'),
    # 8 the hatch and what lives in it
    dict(k='000', wood='210 320 431 542', green='020 130 251 462', eye='770', red='600', white='777', dark='001 111'),
    # 9 people
    dict(k='000', skin='421 642 753', green='020 040 152', blue='012 024 136', white='444 666 777', red='500', grey='222'),
    # 10 bin, tyre, pram
    dict(k='000', metal='111 222 334 445 556 777', navy='012 024 146', pink='735', skin='642 754', gold='640', brown='320'),
]


class Colours:
    def __init__(self):
        self.colours = [(0, 0, 0)] * 256
        self.group = []
        for g, materials in enumerate(GROUPS):
            at, names = g * 16, {}
            for name, text in materials.items():
                names[name] = []
                for c in text.split():
                    if at % 16 == 3:
                        at += 1
                    assert at < g * 16 + 16, g
                    self.colours[at] = rgb(c)
                    names[name].append(at)
                    at += 1
            self.group.append(names)
        self.colours[CLEAR] = (255, 0, 255)

    def flat(self):
        return [v for c in self.colours for v in c]


PALETTE = Colours()

HOLE = None         # a zone with nothing in it: what is behind shows
ALL = (0, 24, 0, 24)

# Zones: (first row, end row, first column, end column, material for the fill,
# material for the lines or 0 for black). The first zone that has the pixel counts.
Z = {
    0x00: (0, [(0, 4, 0, 24, 'cap', 'cap'), (6, 9, 5, 8, 'skin', 0), (6, 9, 17, 20, 'skin', 0), (4, 11, 0, 24, 'coat', 'coat'), (11, 16, 0, 24, 'blue', 'blue'), (16, 24, 0, 24, 'metal', 0)]),
    0x02: (0, [(0, 4, 0, 24, 'cap', 'cap'), (5, 8, 17, 20, 'skin', 0), (4, 11, 0, 17, 'coat', 'coat'), (11, 15, 7, 16, 'blue', 'blue'), (8, 18, 16, 20, 'metal', 0), (15, 24, 0, 24, HOLE, 0)]),
    0x04: (0, [(0, 4, 0, 24, 'cap', 'cap'), (4, 7, 15, 20, 'skin', 0), (4, 10, 0, 16, 'coat', 'coat'), (10, 13, 6, 15, 'blue', 'blue'), (6, 18, 16, 24, HOLE, 0), (13, 16, 6, 14, 'metal', 0), (16, 24, 0, 24, HOLE, 0)]),
    0x06: (0, [(0, 3, 0, 24, 'cap', 'cap'), (3, 5, 10, 17, 'skin', 0), (4, 10, 5, 13, 'coat', 'coat'), (9, 13, 5, 16, 'blue', 'blue'), (10, 19, 16, 24, HOLE, 0), (13, 24, 0, 24, HOLE, 0)]),
    0x08: (0, [(0, 4, 0, 24, 'cap', 'cap'), (4, 7, 13, 17, 'skin', 0), (4, 10, 0, 14, 'coat', 'coat'), (10, 13, 5, 14, 'blue', 'blue'), (6, 15, 16, 24, HOLE, 0), (13, 16, 5, 14, 'metal', 0), (16, 24, 0, 24, HOLE, 0)]),
    0x09: (0, [(8, 14, 14, 24, HOLE, 0), (0, 9, 0, 24, 'metal', 0), (9, 14, 6, 13, 'coat', 'coat'), (14, 19, 3, 14, 'blue', 'blue'), (18, 24, 0, 24, 'cap', 'cap')]),
    0x0A: (7, [ALL + ('gold', 'burst')]),
    0x0B: (2, [(0, 7, 3, 13, 'blue', 0), (0, 13, 0, 4, 'white', 0), (6, 16, 3, 8, 'blue', 'blue'), ALL + ('tan', 'brown')]),
    0x0C: (7, [ALL + ('white', 'print')]),
    0x0D: (2, [(0, 7, 8, 24, 'red', 'red'), (3, 8, 0, 9, 'tan', 'brown'), ALL + ('tan', 'brown')]),
    0x0E: (2, [ALL + ('tan', 'brown')]),
    0x10: (2, [(0, 4, 0, 24, 'brown', 'brown'), (4, 8, 9, 15, 'tan', 0), (4, 9, 0, 6, 'tan', 0), (4, 9, 18, 24, 'tan', 0), (7, 13, 0, 24, 'red', 'red'), (13, 21, 0, 24, 'blue', 0), (21, 24, 0, 24, 'brown', 'brown')]),
    0x11: (2, [(0, 4, 0, 24, 'brown', 'brown'), (4, 7, 8, 16, 'tan', 0), (7, 14, 0, 6, 'tan', 0), (7, 13, 0, 24, 'red', 'red'), (13, 20, 0, 24, 'blue', 0), (20, 24, 0, 24, 'brown', 'brown')]),
    0x13: (7, [ALL + ('water', 'white')]),
    0x15: (7, [ALL + ('water', 'water')]),
    0x16: (7, [ALL + ('white', 0)]),
    0x17: (2, [(0, 7, 1, 23, 'red', 'red'), (7, 9, 1, 23, 'red', 'red'), ALL + ('red', 'red')]),
    0x18: (7, [(2, 11, 0, 24, 'white', 'print'), ALL + ('white', 'print')]),
    0x19: (10, [(0, 24, 20, 24, 'gold', 0), (4, 22, 11, 20, 'brown', 'brown'), ALL + ('brown', 'brown')]),
    0x1A: (9, [(0, 14, 0, 8, 'grey', 0), (3, 7, 9, 13, 'grey', 0), (3, 9, 13, 17, 'skin', 0), (8, 14, 6, 14, 'green', 0), (13, 21, 0, 24, 'blue', 0), (21, 24, 0, 24, 'grey', 0)]),
    0x1D: (8, [ALL + ('wood', 'dark')]),
    0x1E: (8, [(2, 14, 2, 24, 'wood', 'wood'), ALL + ('wood', 'dark')]),
    0x20: (8, [(4, 14, 0, 9, 'green', 0), (13, 21, 4, 12, 'green', 'green'), (17, 20, 12, 18, 'white', 0), (2, 20, 6, 24, 'wood', 'wood'), ALL + ('green', 'dark')]),
    0x21: (8, [(10, 20, 0, 8, 'green', 0), (16, 20, 8, 15, 'white', 0), (2, 16, 5, 24, 'wood', 'wood'), ALL + ('green', 'dark')]),
    0x28: (7, [(5, 8, 10, 14, 'white', 'red'), ALL + ('white', 'print')]),
    0x2A: (10, [(3, 9, 0, 24, 'metal', 0), ALL + ('metal', 0)]),
    0x2B: (10, [ALL + ('metal', 0)]),
    0x2C: (9, [(0, 9, 0, 9, 'skin', 0), (0, 5, 12, 21, 'skin', 0), (5, 9, 12, 21, 'grey', 0), (8, 13, 0, 11, 'red', 0), (8, 14, 10, 24, 'green', 0), (13, 20, 0, 24, 'blue', 0), ALL + ('white', 0)]),
    0x2D: (9, [(0, 3, 0, 24, 'skin', 0), (3, 7, 4, 8, 'skin', 0), (0, 9, 8, 18, 'skin', 0), (8, 13, 0, 10, 'red', 0), (8, 14, 8, 24, 'green', 0), (13, 20, 0, 24, 'blue', 0), ALL + ('white', 0)]),
    0x2F: (10, [(8, 15, 0, 6, 'metal', 0), (5, 10, 4, 12, 'skin', 0), (2, 10, 0, 24, 'navy', 'navy'), (11, 16, 7, 24, 'pink', 0), (17, 24, 0, 24, 'metal', 0), ALL + ('navy', 'navy')]),
    0x30: (10, [ALL + ('metal', 0)]),
    0x31: (9, [(13, 24, 11, 24, 'grey', 0), (0, 3, 0, 24, 'red', 'red'), (3, 7, 0, 24, 'skin', 0), (6, 13, 0, 24, 'green', 0), (13, 21, 0, 24, 'blue', 0), ALL + ('grey', 0)]),
    0x32: (9, [(0, 3, 0, 24, 'red', 'red'), (3, 7, 0, 24, 'skin', 0), (8, 12, 0, 7, 'skin', 0), (6, 13, 0, 24, 'green', 0), (13, 20, 0, 24, 'blue', 0), ALL + ('grey', 0)]),
    0x34: (10, [ALL + ('metal', 0)]),
}
SAME = {0x01: 0x00, 0x03: 0x02, 0x05: 0x04, 0x07: 0x06, 0x0F: 0x0E, 0x12: 0x11, 0x14: 0x13, 0x1B: 0x19, 0x1C: 0x1A,
        0x1F: 0x1E, 0x29: 0x28, 0x2E: 0x2D, 0x33: 0x32}


def dots(memory, at):
    return {(x, y): memory[at + y * 3 + (x >> 3)] >> (7 - x % 8) & 1 for y in range(24) for x in range(24)}


def outside(on, w, h):
    """The clear pixels that the edge reaches without crossing a line."""
    todo = [(x, y) for x in range(w) for y in range(h)
            if (x in (0, w - 1) or y in (0, h - 1)) and not on[x, y]]
    seen = set(todo)
    while todo:
        x, y = todo.pop()
        for q in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if q in on and not on[q] and q not in seen:
                seen.add(q)
                todo.append(q)
    return seen


def behind(memory, n):
    """The pixels of a sprite in cells where its attribute keeps the background, or is road."""
    keep = {}
    for y in range(24):
        for x in range(24):
            a = memory[0x9800 + 9 * n + (y >> 3) * 3 + (x >> 3)]
            keep[x, y] = a & 0x38 == 0 or a & 0x78 == 0x38
    return keep


def paint(memory, at, spec, solid=None):
    group, zones = spec
    names = PALETTE.group[group]
    on = dots(memory, at)
    out = outside(on, 24, 24)
    if solid:
        out = {q for q in out if solid[q]}
    pixels = []
    for y in range(24):
        for x in range(24):
            if (x, y) in out:
                pixels.append(CLEAR)
                continue
            fill, line = next(((z[4], z[5]) for z in zones if z[0] <= y < z[1] and z[2] <= x < z[3]), (HOLE, 0))
            if on[x, y] and line == 'burst':
                far = min((abs(a - x) + abs(b - y) for (a, b), v in on.items() if not v), default=9)
                pixels.append((names['red'][0], names['gold'][0], names['gold'][1], names['gold'][2])[min(3, far - 1)])
                continue
            if on[x, y]:
                lit = sum(on.get(q, 0) for q in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)))
                if not line:
                    c = names['k'][0]
                else:
                    ramp = names[line]
                    c = ramp[min(1, len(ramp) - 1)] if lit == 4 and (x + y) & 1 == 0 and len(ramp) > 2 else ramp[0]
                pixels.append(c)
                continue
            if fill is HOLE:
                pixels.append(CLEAR)
                continue
            ramp = names[fill]
            level = len(ramp) // 2 if len(ramp) > 2 else len(ramp) - 1
            if on.get((x, y - 1), 1) or on.get((x - 1, y), 1):
                level += 1
            elif on.get((x, y + 1), 1):
                level -= 1
            pixels.append(ramp[max(0, min(len(ramp) - 1, level))])
    return pixels


def car(memory):
    """Six sprites, 3 by 2, painted as one picture. Chequered areas are middle tones."""
    on, keep = {}, {}
    for n in range(6):
        for (x, y), v in behind(memory, 0x22 + n).items():
            keep[x + 24 * (n % 3), y + 24 * (n // 3)] = v
        for (x, y), v in dots(memory, 0x8800 + 72 * (0x22 + n)).items():
            on[x + 24 * (n % 3), y + 24 * (n // 3)] = v
    names = PALETTE.group[3]
    out = {q for q in outside(on, 72, 48) if keep[q]}
    result = {}
    for (x, y), v in on.items():
        around = [on.get(q, v) for q in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))]
        mixed = sum(a != v for a in around) >= 3
        wheel = y >= 36
        if (x, y) in out:
            c = CLEAR
        elif x < 24 and y < 26 and x < 16 and v == 0:
            c = names['glass'][2 if (x + y) % 9 < 2 else 1]
        elif mixed:
            c = names['body'][0] if y >= 26 else names['body'][3] if y < 12 else names['dark'][1]
        elif v:
            c = names['k'][0] if not (sum(around) == 4 and wheel) else names['dark'][0]
        elif wheel and y >= 38:
            c = names['metal'][2 if on.get((x - 1, y), 1) else 1]
        elif y < 3:
            c = names['body'][3]
        else:
            c = names['body'][3 if on.get((x, y - 1), 0) else 2 if y < 24 else 1]
        result[x, y] = c
    return {0x22 + n: [result[x + 24 * (n % 3), y + 24 * (n // 3)] for y in range(24) for x in range(24)] for n in range(6)}


def main():
    memory = original()
    done = car(memory)
    for n in range(53):
        if n not in done:
            done[n] = paint(memory, 0x8800 + 72 * n, Z[SAME.get(n, n)], behind(memory, n))
    for sheet, count in enumerate((14, 14, 14, 11)):
        save('sprites/%d' % sheet, (24, 24 * count), [p for n in range(count) for p in done[14 * sheet + n]], PALETTE)
    girl = []
    for n in range(10):
        girl += paint(memory, 0xEEC8 + 72 * n, (1, Z[SAME.get(n, n)][1]))
    save('girl/ride', (24, 240), girl, PALETTE)


if __name__ == '__main__':
    main()
