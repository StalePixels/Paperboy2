"""Paints the panel: art/panel/screen.png, art/girl/face.png and art/parts/pieces.png.

The panel is shown as tiles of 8x8 with 4 bits, so each cell of 8x8 has the
colours of one group of 16. Colour 3 of a group is not used: it is the
transparent one. The program makes the tiles from the finished picture.
"""
from common import attribute, original, rgb, save

GROUPS = [
    # 0 the name of the game
    dict(k='000', logo='200 300 400 500 600 710 720 730 740 750 762', line='111'),
    # 1 the frames
    dict(k='000', gold='320 540 750 773', green='020 040 151 363', white='555 777'),
    # 2 words, digits, hearts
    dict(k='000', pink='303 505 726 747', cyan='156', heart='300 500 610 744', white='444 555 666 777'),
    # 3 the boy's head
    dict(k='000', sky='012 024 135', sun='750 773', cap='300 500 722', skin='531 642 754', hair='430 650', white='777'),
    # 4 the boy's coat
    dict(k='000', coat='202 404 515 737', white='445 667 777', skin='531 642 754', sky='012 024', hair='650'),
    # 5 the girl
    dict(k='000', back='403 514 636', hair='430 650 762 775', skin='531 642 754', coat='012 024 146', white='777'),
    # 6 the papers
    dict(k='000', blue='012 023', white='334 445 556 667 777'),
    # 7 the publisher's picture
    dict(k='000', gold='210 320 430 540 650 750 761 773', cyan='034 156 367'),
    # 8 messages over the street: the original's colours 0 to 7, with 3 at 8
    dict(k='000', blue='013', red='600', green='151', cyan='156', yellow='760', white='777', pink='616'),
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
        self.colours[227] = (255, 0, 255)

    def flat(self):
        return [v for c in self.colours for v in c]


PALETTE = Colours()
G = PALETTE.group


def level(ramp, n):
    return ramp[max(0, min(len(ramp) - 1, n))]


def shade(on, x, y):
    """-1 before a line, 1 after one, 0 elsewhere. `on` is true on a line."""
    if on(x, y - 1) or on(x - 1, y):
        return 1
    if on(x, y + 1) or on(x + 1, y):
        return -1
    return 0


def picture(bits, attr, w, h, colour):
    """bits(x, y), attr(cx, cy). colour(ink, paper, set, x, y, line) gives an index."""
    out = []
    for y in range(h):
        for x in range(w):
            ink, paper = attribute(attr(x >> 3, y >> 3))

            def line(u, v):
                if not (0 <= u < w and 0 <= v < h):
                    return False
                a, b = attribute(attr(u >> 3, v >> 3))
                return (a if bits(u, v) else b) == 0
            out.append(colour(ink, paper, bits(x, y), x, y, line))
    return out


def boy(ink, paper, on, x, y, line):
    """The portrait at column 1, row 7 of the panel; x and y are those of the portrait."""
    c = ink if on else paper
    head = G[3] if y < 32 or x >= 40 and y < 34 else G[4]
    s = shade(line, x, y)
    if y >= 32 and not (16 <= x < 40 and y < 40):
        head = G[4]
    if c == 0:
        return head['k'][0]
    k = c & 7
    if k == 1:
        return level(head['sky'], 1 + (head is G[3] and y < 12))
    if k == 2:
        return level(head['cap'], 1 + s) if head is G[3] else head['skin'][0]
    if k == 3:
        return level(G[4]['coat'], 2 + s) if head is G[4] else head['skin'][0]
    if k == 6:
        if x < 14 and y < 14:
            return level(head['sun'], 1)
        if x >= 34 and y < 34 and head is G[3]:
            return level(head['hair'], 1)
        return level(head['skin'], 1 + s)
    if k == 7:
        return level(head['white'], 1 + s) if head is G[4] else head['white'][0]
    return head['k'][0]


def girl(ink, paper, on, x, y, line):
    c = ink if on else paper
    g, s = G[5], shade(line, x, y)
    k = c & 7
    if c == 0:
        return g['k'][0]
    if k == 3:
        return level(g['back'], 1 + (y < 16) - (y > 34))
    if k == 6:
        if y >= 28 or (y > 12 and 22 <= x <= 33):
            return level(g['skin'], 1 + s)
        return level(g['hair'], 2 + s)
    if k == 1:
        return level(g['coat'], 1 + s)
    if k == 7:
        if x < 10 and y < 10:
            return g['white'][0]
        return g['hair'][3] if y < 30 else g['white'][0]
    return g['k'][0]


def panel(memory):
    base = 0x4000

    def bits(x, y):
        return memory[base | (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - x % 8) & 1

    def attr(cx, cy):
        return memory[base + 0x1800 + cy * 32 + cx]

    def colour(ink, paper, on, x, y, line):
        cx, cy = x >> 3, y >> 3
        c = ink if on else paper
        k = c & 7
        if 9 <= cx <= 30 and 7 <= cy <= 22:             # the window
            if k == 5:
                return G[7]['cyan'][1]
            if c == 0:
                return G[7]['k'][0]
            row = (y - 56) % 128
            around = sum(line(x + i, y + j) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if around == 4:
                return G[7]['gold'][3]
            return level(G[7]['gold'], 5 + shade(line, x, y) + (row < 20))
        if 1 <= cx <= 6 and 7 <= cy <= 12:              # the portrait
            return boy(ink, paper, on, x - 8, y - 56, lambda u, v: line(u + 8, v + 56))
        if 1 <= cx <= 6 and 15 <= cy <= 22:             # the papers
            g = G[6]
            if k == 7:
                return level(g['white'], 3 + shade(line, x, y))
            return g['blue'][0] if k == 1 or cy >= 15 and not on else g['k'][0]
        if c == 0:
            return G[1]['k'][0]
        if cx >= 8 and k == 2:                          # the name: light at the top
            top = 6 + abs(x - 160) * 10 // 96
            return level(G[0]['logo'], 9 - (y - top + 4) // 5 + shade(line, x, y))
        if k == 2:
            return level(G[2]['heart'], 1 + shade(line, x, y) + (y % 8 < 3))
        if k == 3:
            return level(G[2]['pink'], 3 - (y & 7) // 2)
        if k == 5:
            return G[2]['cyan'][0]
        if k == 6:
            return level(G[1]['gold'], 2)
        if k == 4:
            return level(G[1]['green'], 2)
        return G[1]['white'][1]

    pixels = picture(bits, attr, 256, 192, colour)
    # A cell can have only one group: black is colour 0 of each.
    for cy in range(24):
        for cx in range(32):
            cell = [(cy * 8 + j) * 256 + cx * 8 + i for j in range(8) for i in range(8)]
            groups = [pixels[p] >> 4 for p in cell if pixels[p] & 15]
            if not groups:
                g = 0
            else:
                g = max(sorted(set(groups)), key=groups.count)
            for p in cell:
                if pixels[p] & 15 == 0:
                    pixels[p] = g << 4
                elif pixels[p] >> 4 != g:
                    pixels[p] = near(PALETTE.colours[pixels[p]], g)
    save('panel/screen', (256, 192), pixels, PALETTE)


def near(colour, g):
    """The nearest colour of a group."""
    used = [i for names in G[g].values() for i in names]
    return min(used, key=lambda i: sum((a - b) ** 2 for a, b in zip(PALETTE.colours[i], colour)))


def one_group(pixels, w, h):
    for cy in range(h // 8):
        for cx in range(w // 8):
            cell = [(cy * 8 + j) * w + cx * 8 + i for j in range(8) for i in range(8)]
            groups = [pixels[p] >> 4 for p in cell if pixels[p] & 15]
            g = max(sorted(set(groups)), key=groups.count) if groups else 0
            for p in cell:
                pixels[p] = g << 4 if pixels[p] & 15 == 0 else \
                    pixels[p] if pixels[p] >> 4 == g else near(PALETTE.colours[pixels[p]], g)
    return pixels


def main():
    memory = original()
    panel(memory)
    face = picture(lambda x, y: memory[0xF1B5 + y * 6 + (x >> 3)] >> (7 - x % 8) & 1,
                   lambda cx, cy: memory[0xF2D5 + cy * 6 + cx], 48, 48, girl)
    save('girl/face', (48, 48), one_group(face, 48, 48), PALETTE)
    pixels = []
    for n in range(9):
        at, a = 0xC300 + 32 * n, 0xC500 + 4 * n

        def colour(ink, paper, on, x, y, line, n=n):
            if n == 0:                                  # print: not on the panel
                return 0
            if n >= 7:
                g = G[6]
                return level(g['white'], 3 + shade(line, x, y)) if on and n == 7 else g['blue'][0]
            # the two moving pieces of the portrait: row 9, column 1 and column 3
            face_x = x + (16 if n in (3, 4, 6) else 0)
            c = ink if on else paper
            if n in (1, 2, 5) and c & 7 == 6:           # the bubble
                return level(G[3]['cap'], 2)
            return boy(ink, paper, on, face_x, y + 16, lambda u, v: line(u - face_x + x, v - 16))
        pixels += one_group(picture(lambda x, y: memory[at + y * 2 + (x >> 3)] >> (7 - x % 8) & 1,
                                    lambda cx, cy: memory[a + cy * 2 + cx], 16, 16, colour), 16, 16)
    save('parts/pieces', (16, 144), pixels, PALETTE)


if __name__ == '__main__':
    main()
