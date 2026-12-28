#!/usr/bin/env python3
"""replay.py PASSES.LOG: puts the first day of a recorded ride through the rules.

test/next/record.lua wrote the log from the program on the Next. The rules on
this computer get the same keys, and after each pass both must have the same
state. So this finds a fault of the compiler for the Next.
"""
import ctypes
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools/art'))
from common import original  # noqa: E402

os.makedirs(os.path.join(ROOT, 'build/test'), exist_ok=True)
so = os.path.join(ROOT, 'build/test/replay-%d.so' % os.getpid())
subprocess.run(['cc', '-DHOST', '-O1', '-w', '-I' + os.path.join(ROOT, 'src'), '-shared', '-fPIC', '-o', so,
                os.path.join(ROOT, 'test/rules/host.c')], check=True, stderr=subprocess.DEVNULL)
L = ctypes.CDLL(so)
os.remove(so)
(ctypes.c_uint8 * 65536).in_dll(L, 'orig_mem')[:] = list(original())
NAMES = ('px py steer leg course papers jump blink counter last_random lives day headline delivered lost '
         'score_add damage_add cheat').split()
U8 = {n: ctypes.c_uint8.in_dll(L, n) for n in NAMES + ['in_keys', 'noises']}
U16 = {n: ctypes.c_uint16.in_dll(L, n) for n in ('seed', 'week_seed')}
cells = (ctypes.c_uint8 * 4096).in_dll(L, 'map')


class Thing(ctypes.Structure):
    _fields_ = [(n, ctypes.c_uint8) for n in ('type', 'x', 'y', 'flags', 'delay')] + \
        [('anim', ctypes.c_uint16), ('move', ctypes.c_uint16)] + [(n, ctypes.c_uint8) for n in ('spare', 'a', 'm')]


things = (Thing * 20).in_dll(L, 'things')


def row(line):
    f = line.split()
    v = [int(x) for x in f[1:22]]
    t = bytes.fromhex(f[22])
    # a free place can have anything
    t = tuple(t[i:i + 12] if t[i] else b'' for i in range(0, 240, 12))
    return int(f[0]), dict(zip(NAMES + ['seed', 'week_seed', 'map'], v)), t


def ours():
    s = 0
    for c in cells:
        s = (s * 31 + c) & 0xFFFFFFFF
    d = {n: U8[n].value for n in NAMES}
    d.update(seed=U16['seed'].value, week_seed=U16['week_seed'].value, map=s)
    t = tuple(bytes([t.type, t.x, t.y, t.flags, t.delay, t.anim & 255, t.anim >> 8, t.move & 255, t.move >> 8,
                     t.spare, t.a, t.m]) if t.type else b'' for t in things)
    return d, t


rows = [row(x) for x in open(sys.argv[1]) if len(x.split()) == 23]
rows = [r for r in rows if r[1]['leg']]          # the first is from before the game
U8['noises'].value = 0
L.rules_new_game()
L.rules_new_day()
leg, passes = None, 0
for keys, state, objects in rows:
    now = state['leg'], state['course'], state['day']
    if now != leg:
        if state['day'] != (leg or now)[2]:
            break
        if leg:
            U8['in_keys'].value = keys
        for n in ('lives', 'cheat', 'papers', 'headline', 'counter', 'last_random'):
            U8[n].value = state[n]
        if leg:
            L.rules_leg_end()
        U16['seed'].value = state['seed']
        L.rules_leg_start()
        if not state['course']:
            L.rules_leg_boxes()
        leg = now
    else:
        U8['in_keys'].value = keys
        U8['score_add'].value = U8['damage_add'].value = 0
        L.rules_pass()
        U8['cheat'].value = state['cheat']
        passes += 1
        state['score_add'], state['damage_add'] = U8['score_add'].value, U8['damage_add'].value
        if state['cheat'] and not U8['cheat'].value:
            U8['cheat'].value = 1
    mine, my_objects = ours()
    if (mine, my_objects) != (state, objects):
        print('DIFFERENT after pass %d, leg %d, course %d' % (passes, now[0], now[1]))
        print({n: (mine[n], state[n]) for n in mine if mine[n] != state[n]})
        print([(i, a.hex(), b.hex()) for i, (a, b) in enumerate(zip(my_objects, objects)) if a != b][:4])
        sys.exit(1)
print('the same: %d passes, the last at leg %d, course %d' % (passes, leg[0], leg[1]))
