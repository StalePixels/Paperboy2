#!/usr/bin/env python3
"""Decodes every item of map.json from the original in original/, to build/map/items/.

It stops when an item is outside the file, when two items share a byte, when a
pointer leads to no item, or when a stream does not end where the item ends.
Then it lists the ranges of the file that are in no item. Pillow makes the PNGs:
without it, everything else is still checked.
"""
import configparser
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build/map/items')
try:
    from PIL import Image
except ImportError:
    Image = None

cfg = configparser.ConfigParser(interpolation=None)
cfg.read(os.path.join(ROOT, 'game.cfg'))
files = {}
for n in range(1, 5):
    if cfg.has_section('file%d' % n):
        files[n] = open(os.path.join(ROOT, 'original', cfg['file%d' % n]['name']), 'rb').read()
items = json.load(open(os.path.join(ROOT, 'tools/map/map.json')))
taken = {n: bytearray(len(d)) for n, d in files.items()}
memory, starts = {}, {}


def stop(item, why):
    sys.exit('%s: %s' % (item['id'], why))


for item in items:
    data = b''
    for p in item['pieces']:
        f, o, n = p['file'], p['offset'], p['length']
        if o < 0 or n < 1 or o + n > len(files[f]):
            stop(item, 'outside the file')
        if any(taken[f][o:o + n]):
            stop(item, 'shares bytes with another item')
        taken[f][o:o + n] = b'\1' * n
        data += files[f][o:o + n]
    item['data'], item['at'] = data, int(item['address'], 0)
    if item['id'] != 'loading/screen':
        for i, v in enumerate(data):
            memory[item['at'] + i] = v
        starts[item['at']] = item


def word(d, i):
    return d[i] | d[i + 1] << 8


def leads(item, address, kinds):
    if address not in starts or starts[address]['kind'] not in kinds:
        stop(item, '0x%04X leads to no %s' % (address, ' or '.join(kinds)))


def text_end(d):
    i, out = 0, ''
    while True:
        v = d[i]
        i += 1
        if v == 0xFF:
            return i, out
        if v < 0x5B:
            out += chr(v) if v >= 32 else '<%d>' % v
        elif v == 0xF7:
            return i + 2, out + '<goto>'
        else:
            i += 3 if v == 0xF9 else 2 if v in (0xF6, 0xFA) else 1 if v in (0xF4, 0xF8) or 0xCD <= v < 0xE6 else 0
            out += '\n' if v < 0x8C else ' '


def script_end(item, d):
    i = 0
    while i < len(d):
        v = d[i]
        i += 1
        if v in (0x7E, 0x7F):
            t = word(d, i)
            if not any(s['at'] <= t < s['at'] + len(s['data']) and s['kind'] == item['kind'] for s in items):
                stop(item, '0x%04X leads to no script' % t)
            i += 2
            if v == 0x7E:
                return i
        elif v == 0x7D:
            return i
        elif v == 0x80 or item['kind'] == 'movement' and not 0x7A <= v < 0x81:
            i += 1
    return i


def bitmap(d, width, order=None):
    h = len(d) // width
    im = Image.new('1', (width * 8, h))
    im.putdata([d[(order(y) if order else y * width) + x // 8] >> (7 - x % 8) & 1 for y in range(h) for x in range(width * 8)])
    return im


texts = []
for item in items:
    d, kind, name = item['data'], item['kind'], item['id']
    path = os.path.join(OUT, name.replace('/', '-') + '.png')
    if kind == 'bitmap':
        if len(d) != item['width_bytes'] * item['height']:
            stop(item, 'size')
        if Image:
            os.makedirs(OUT, exist_ok=True)
            bitmap(d, item['width_bytes']).save(path)
    elif kind == 'screen':
        if len(d) != 6912:
            stop(item, 'size')
        if Image:
            os.makedirs(OUT, exist_ok=True)
            bitmap(d[:6144], 32, lambda y: (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2).save(path)
    elif kind == 'text':
        n, t = text_end(d)
        if n != len(d):
            stop(item, 'ends after %d of %d' % (n, len(d)))
        texts.append('%s\n%s\n' % (name, t))
    elif kind in ('pictures', 'movement'):
        if script_end(item, d) != len(d):
            stop(item, 'does not end where the next item starts')
    elif kind == 'template':
        a, m = word(d, 3), word(d, 5)
        if a >> 8 != 0xFF:
            leads(item, a, ['pictures'])
        elif a & 255 > 52:
            stop(item, 'no such sprite')
        if m:
            leads(item, m, ['movement'])
    elif kind == 'block':
        if len(d) != 5 + d[0] * d[1]:
            stop(item, 'size')
    elif kind == 'starts':
        i = 0
        while d[i] != 0xFF:
            if d[i] == 0x80:
                i += 2
            leads(item, word(d, i + 1), ['template'])
            i += 4
        if i + 1 != len(d):
            stop(item, 'does not end where the next item starts')
    elif name == 'street/blocks':
        for i in range(0, 48, 4):
            leads(item, word(d, i), ['block'])
            if word(d, i + 2):
                leads(item, word(d, i + 2), ['starts'])
    elif re.match('tables/(day_names|street_names|headlines|event_headlines)$', name):
        for i in range(0, len(d), 2):
            if word(d, i):
                leads(item, word(d, i), ['text'])
    elif re.match('sound/list', name):
        for i in range(0, len(d), 2):
            v = word(d, i)
            if v and v not in starts and not any(t['kind'] == 'tune' and t['at'] <= v < t['at'] + len(t['data']) for t in items):
                stop(item, '0x%04X leads to no part' % v)
if texts:
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, 'texts.txt'), 'w').write('\n'.join(texts))
print('%d items' % len(items))
for f, t in taken.items():
    for m in re.finditer(b'\0+', bytes(t)):
        d = files[f][m.start():m.end()]
        what = 'all 0x%02X' % d[0] if len(set(d)) == 1 else ''
        print('file %d  %6d:%-6d %s' % (f, m.start(), len(d), what))
