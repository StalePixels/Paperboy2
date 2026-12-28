"""The original in a Z80 emulator, from the player's file in original/.

It needs the Python package z80. Nothing of the sound or the ROM is there: the
routines that only wait or play the tune return at once.
"""
import os
import sys

import z80

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools/art'))
from common import original  # noqa: E402

V = original()
KEY={k:(r,b) for r,s in enumerate(('cZXCV','ASDFG','QWERT','12345','09876','POIUY','eLKJH',' sMNB')) for b,k in enumerate(s)}
class Orig:
    def __init__(s,skipwait=True):
        s.m=z80.Z80Machine();s.keys=set();s.t=0;s.beeps=0
        s.m.set_memory_block(0,V)
        s.m.set_memory_block(0x38,b'\xfb\xc9');s.M=s.m.memory
        s.m.set_input_callback(s.inp);s.m.set_output_callback(s.out)
        s.m.pc=0xee00;s.m.sp=0x6300;s.bp=set()
        if skipwait:
            s.M[0xf800]=0xc9                       # the tune
            for a in(0xe7bd,0xe7cf):s.M[a]=0xc9    # the waits
    def inp(s,p):
        if p&1==0:
            v=0x1f
            for k in s.keys:
                r,b=KEY[k]
                if not(p>>(8+r))&1:v&=~(1<<b)
            return v|0xa0
        return 0 if p&0xff==0x1f else 0xff
    def out(s,p,v):
        if p&1==0:s.beeps+=1
    def until(s,addrs,limit=60000000,ints=False):
        for a in s.bp-set(addrs):s.m.clear_breakpoint(a)
        for a in set(addrs)-s.bp:s.m.set_breakpoint(a)
        s.bp=set(addrs);t0=s.t
        first=True
        while s.t-t0<limit:
            n=69888-s.t%69888 if ints else 2000000
            s.m.ticks_to_stop=n
            if first and s.m.pc in s.bp:
                s.m.clear_breakpoint(s.m.pc);p=s.m.pc;s.m.ticks_to_stop=1;s.m.run();u=1-s.m.ticks_to_stop;s.t+=u;s.m.set_breakpoint(p);first=False;continue
            first=False
            s.m.run();s.t+=n-s.m.ticks_to_stop
            if s.m.pc in s.bp:return s.m.pc
            if ints and s.t%69888<40:s.m.on_handle_active_int()
        return None
    def w(s,a):return s.M[a]|s.M[a+1]<<8
