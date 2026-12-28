"""What the painting programs share: the original's memory, and colours.

The shapes come from the original in original/, so these programs hold none of
them. They write art/, which git does not take. Run them with a Python that has
Pillow.
"""
import json
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CLEAR = 227


def original():
    """The memory of the running original, from the regions of gfx/pictures.json."""
    import configparser
    cfg = configparser.ConfigParser(interpolation=None)
    cfg.read(os.path.join(ROOT, 'game.cfg'))
    memory = bytearray(65536)
    for region in json.load(open(os.path.join(ROOT, 'gfx/pictures.json')))['regions']:
        at = int(region['first'], 0)
        for piece in region['pieces']:
            name = cfg['file%d' % piece['file']]['name']
            data = open(os.path.join(ROOT, 'original', name), 'rb').read()
            memory[at:at + piece['length']] = data[piece['offset']:piece['offset'] + piece['length']]
            at += piece['length']
    return bytes(memory)


def rgb(c):
    """An RGB333 string such as '530' as 8-bit values."""
    return tuple(int(v) * 255 // 7 for v in c)


class Palette:
    """Ramps from dark to light. ramp[name][level] is an index."""

    def __init__(self, ramps, first=0, group=0):
        self.colours = [(0, 0, 0)] * 256
        self.ramp = {}
        at = first
        for name, text in ramps:
            levels = text.split()
            if group and at % group + len(levels) > group:
                at += group - at % group
            self.ramp[name] = []
            for c in levels:
                if at == CLEAR:
                    at += 1
                self.colours[at] = rgb(c)
                self.ramp[name].append(at)
                at += 1
        self.colours[CLEAR] = (255, 0, 255)
        self.used = at

    def at(self, name, level):
        r = self.ramp[name]
        return r[max(0, min(len(r) - 1, level))]

    def flat(self):
        return [v for c in self.colours for v in c]


def save(ident, size, pixels, palette):
    im = Image.new('P', size)
    im.putpalette(palette.flat())
    im.putdata(pixels)
    path = os.path.join(ROOT, 'art', ident + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def attribute(a):
    """Ink and paper of an attribute as 0 to 15, 8 and up bright. Black is 0."""
    ink, paper = a & 7, a >> 3 & 7
    bright = 8 if a & 64 else 0
    return (ink + bright if ink else 0), (paper + bright if paper else 0)
