"""Paints the loading screen: art/loading/screen.png. All 256 indexes are its own."""
import configparser
import os

from common import ROOT, Palette, attribute, save

PALETTE = Palette([
    ('black', '000 001 111'),
    ('sky', '257 357 367 467 467 567 567 667 677'),
    ('cloud', '456 567 667 777'),
    ('blue', '001 002 003 014 025 136 247 357'),
    ('red', '200 300 400 510 620 731 742'),
    ('grey', '222 333 444 455 555 666 777'),
    ('green', '010 020 030 141 251 362 473'),
    ('gold', '310 420 530 640 750 761 773'),
    ('skin', '421 531 642 753 764'),
    ('coat', '202 303 404 515 626 737'),
    ('cap', '200 400 500 611 722'),
])


def screen():
    cfg = configparser.ConfigParser(interpolation=None)
    cfg.read(os.path.join(ROOT, 'game.cfg'))
    data = open(os.path.join(ROOT, 'original', cfg['file1']['name']), 'rb').read()
    return b''.join(data[int(o):int(o) + int(n)] for o, n in
                    (p.split(':') for p in cfg['loading']['place'].split()))


def main():
    b = screen()
    at = PALETTE.at
    c = {}
    for y in range(192):
        for x in range(256):
            v = b[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - x % 8) & 1
            c[x, y] = attribute(b[6144 + (y >> 3) * 32 + (x >> 3)])[0 if v else 1]
    out = []
    for y in range(192):
        for x in range(256):
            v = c[x, y]
            k = v & 7
            four = [c.get(q, v) for q in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))]
            s = 1 if 0 in (four[0], four[2]) else -1 if 0 in (four[1], four[3]) else 0
            mixed = v and all(q == 0 for q in four) or not v and all(four)
            rider = 80 <= x < 176 and 40 <= y < 192
            if v == 0:
                other = max(four)
                out.append(at('grey', 1) if mixed and other & 7 == 7 else at('green', 1) if mixed and other & 7 == 4
                           else at('black', 0))
            elif k == 5:
                roof = y > 140 and x > 200
                out.append(at('blue', 5 + s) if roof else at('sky', (y - 4) // 20))
            elif k == 7:
                if y < 124 and not rider:
                    out.append(at('cloud', 3 if c.get((x, y - 3), 0) & 7 != 7 else 2))
                else:
                    out.append(at('grey', (3 if v == 7 else 5) + s))
            elif k == 1:
                title = y < 56
                out.append(at('blue', (5 - y // 14 if title else 4) + s))
            elif k == 2:
                out.append(at('cap', 2 + s) if rider and y < 100 else at('red', 3 + s))
            elif k == 4:
                out.append(at('green', 4 + s))
            elif k == 3:
                out.append(at('coat', 3 + s))
            else:
                out.append(at('skin', 2 + s) if rider and x < 170 else at('gold', 4 + s))
    save('loading/screen', (256, 192), out, PALETTE)


if __name__ == '__main__':
    main()
