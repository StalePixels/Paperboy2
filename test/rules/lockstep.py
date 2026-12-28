#!/usr/bin/env python3
"""lockstep.py SEED PASSES [c [DAY WEEK]]: the original and src/rules/rules.c side by side.

Both get the same random keys. After each pass of the main loop it compares the
state, all objects and the map. `c` turns the original's cheat on, so that a
game reaches the later days. DAY is 0 to 5, WEEK the seed of the week, from 1.
It stops after 50 seconds.
"""
import ctypes
import os
import random
import subprocess
import sys
import time

from original import ROOT, V, Orig

OUT = os.path.join(ROOT, 'build/test')
os.makedirs(OUT, exist_ok=True)
LIB = os.path.join(OUT, 'rules-%d.so' % os.getpid())
subprocess.run(['cc', '-DHOST', '-O1', '-I' + os.path.join(ROOT, 'src'), '-shared', '-fPIC', '-w', '-o', LIB,
                os.path.join(ROOT, 'test/rules/host.c')], check=True, stderr=subprocess.DEVNULL)
SEED=int(sys.argv[1]);N=int(sys.argv[2]);random.seed(SEED)
L=ctypes.CDLL(LIB)
os.remove(LIB)
def g8(n):return ctypes.c_uint8.in_dll(L,n)
def g16(n):return ctypes.c_uint16.in_dll(L,n)
class T(ctypes.Structure):_fields_=[(n,ctypes.c_uint8) for n in('type','x','y','flags','delay')]+[('anim',ctypes.c_uint16),('move',ctypes.c_uint16)]+[(n,ctypes.c_uint8) for n in('spare','an','mn')]
class B(ctypes.Structure):_fields_=[('at',ctypes.c_uint16),('other',ctypes.c_uint8)]
things=(T*20).in_dll(L,'things');boxes=(B*12*2).in_dll(L,'boxes');mp=(ctypes.c_uint8*4096).in_dll(L,'map');bn=(ctypes.c_uint8*2).in_dll(L,'boxes_n')
mem=(ctypes.c_uint8*65536).in_dll(L,'orig_mem');mem[:]=list(V)
o=Orig();M=o.M
for a in(0xbf47,0xe58e,0xe59e):M[a]=0xc9
S8={'lives':0x5e52,'day':0x5e54,'street':0x5e85,'px':0x5e5a,'py':0x5e5b,'steer':0xed5e,'leg':0x5e61,'course':0x5e62,'papers':0x5e6b,'jump':0x5e6c,'blink':0x5e8a,'counter':0x5e79,'last_random':0x5e7a,'score_add':0x5e73,'damage_add':0x5e76,'headline':0x5e86,'delivered':0x5e84,'lost':0x5e83,'cheat':0xed56}
S16={'seed':0xe464,'week_seed':0x5e50,'score':0x5e71,'damage':0x5e74}
o.until([0xee5e]);o.keys={'2'};o.until([0x9a1a]);o.keys={'3'}
KEYS={1:'O',2:'P',4:'Q',8:'A',16:' '}
L.rules_new_game()
bad=0;passes=0;legs=0;t0=time.time();stat={}
def diff(where):
    r=[]
    for k,a in S8.items():
        if g8(k).value!=M[a] and not(k=='headline'):r.append((k,g8(k).value,M[a]))
    for k,a in S16.items():
        if g16(k).value!=o.w(a):r.append((k,g16(k).value,o.w(a)))
    for i in range(20):
        b=0x5d20+12*i;t=things[i]
        m=(t.type,t.x,t.y,t.flags,t.delay,t.anim,t.move,t.an,t.mn)
        q=(M[b],M[b+1],M[b+2],M[b+3],M[b+4],o.w(b+5),o.w(b+7),M[b+10],M[b+11])
        if t.anim>>8==255:m=m[:7]+(0,)+m[8:];q=q[:7]+(0,)+q[8:]
        if t.move==0:m=m[:8]+(0,);q=q[:8]+(0,)
        if m!=q and(m[0] or q[0]) and not(m[0]==0 and o.w(0xed57)<0x5f64 and (q[0]>=0x1a or q[2]>M[0x5e5b]+4)):r.append(('thing%d'%i,m,q))
    if bytes(mp)!=bytes(M[0xa800:0xb800]):
        d=[i for i in range(4096) if mp[i]!=M[0xa800+i]];r.append(('map',len(d),[(i>>5,i&31,mp[i],M[0xa800+i]) for i in d[:4]]))
    return r
def flush():                             # what the display does with the points
    g16('score').value=(g16('score').value+g8('score_add').value)&0xffff;g8('score_add').value=0
    g16('damage').value=(g16('damage').value+g8('damage_add').value)&0xffff;g8('damage_add').value=0
over=False
while passes<N and time.time()-t0<50 and not over:
    # start of a leg in the original: 9A86, state is set
    r=0x9a86 if o.m.pc==0x9a86 else o.until([0x9a86])
    if legs==0 and len(sys.argv)>4:
        M[0x5e54]=int(sys.argv[4]);M[0x5e50]=int(sys.argv[5]);g8('day').value=M[0x5e54];g16('week_seed').value=o.w(0x5e50)
    if len(sys.argv)>3:M[0xed56]=1;g8('cheat').value=1
    if r is None:print('lost original at',hex(o.m.pc));break
    if M[0x5e54]!=g8('day').value or M[0x5e85]!=g8('street').value or legs==0 or M[0x5e61]==255 and not M[0x5e62]:L.rules_new_day()
    for k,a in S16.items():
        if k=='seed':g16(k).value=o.w(a)
    g8('leg').value=M[0x5e61];g8('course').value=M[0x5e62]
    d0=(M[0x5e61],M[0x5e62],M[0x5e54],M[0x5e85])
    if legs and (g8('day').value,g8('street').value)!=d0[2:]:print('DAY',g8('day').value,g8('street').value,d0);bad+=1
    if g16('week_seed').value!=o.w(0x5e50):print('WEEK',g16('week_seed').value,o.w(0x5e50));bad+=1
    L.rules_leg_start()
    if not M[0x5e62]:L.rules_leg_boxes()
    o.until([0x9b0c]);legs+=1
    if o.w(0xed57)!=0x5f64+5*(L.t_starts()-1) and not M[0x5e62]:print('starts',L.t_starts(),(o.w(0xed57)-0x5f5f)/5);bad+=1
    why=pre=0
    hold=0;keys=0
    while passes<N:
        d=diff('')
        if d:
            print('why',why,'before',pre,'mine under',bytes(L.t_under(i) for i in range(6)).hex());print('leg',d0,'pass',passes,'py',M[0x5e5b],d[:5]);bad+=1
            if bad>4:sys.exit(1)
            break
        if hold==0:
            keys=0;hold=random.randint(1,14)
            q=random.random()
            # steer to the pavement most of the time
            if q<.2:keys|=1
            elif q<.4:keys|=2
            if random.random()<.7:keys|=4
            elif random.random()<.4:keys|=8
        hold-=1;k=keys|(16 if random.random()<.3 else 0)
        if M[0x5e8a]==0 and random.random()<.0 : pass
        o.keys={KEYS[b] for b in KEYS if k&b};g8('in_keys').value=k
        sy=o.w(0xe464)
        pre=(M[0x5e5a],M[0x5e5b],bytes(M[0x5e63:0x5e69]).hex(),M[0xed5e],M[0x5e6c],M[0x5e8a],k)
        why=0
        while 1:
            r=o.until([0x9b0c,0x9d1b,0x9a86,0xed00,0xa017,0x9b88])
            if r in(0xa017,0x9b88):why=(hex(r),hex(o.w(o.m.sp)),M[0x5e88],bytes(M[0x5e63:0x5e69]).hex());continue
            break
        rr=L.rules_pass();passes+=1;stat[d0]=stat.get(d0,0)+1
        if r==0x9b0c and rr==0:flush();continue
        if r==0x9a86 and rr==1:L.rules_leg_end();break
        if r==0x9d1b and rr==1:
            # the day's result: let the original run it, and do the same
            lost,dl=None,None
            L.rules_leg_end() if False else None
            # course boxes were counted at the end of the legs
            dl,lost=g8('delivered').value,g8('lost').value
            if (M[0x5e84],M[0x5e83])!=(dl,lost):print('COUNT',dl,lost,M[0x5e84],M[0x5e83]);bad+=1
            g16('seed').value=o.w(0xe464)
            q=o.until([0x9a60,0xed00])
            if q==0xed00:
                if dl:print('orig over, mine not');bad+=1
                over=True;break
            if not lost:L.rules_clear_run()
            L.rules_day_end();g16('score').value=o.w(0x5e71);g16('damage').value=o.w(0x5e74)
            g8('score_add').value=0;g8('damage_add').value=0
            b=[(x.at,x.other) for n in(0,1) for x in boxes[n][:bn[n]]];p=[]
            for a in(0x60cc,0x60f0):
                while M[a+1]!=0xff:p.append((o.w(a),M[a+2]));a+=3
            if b!=p:print('BOXES',b,p);bad+=1
            break
        if r==0xed00 and rr==2:over=True;print('game over both');break
        print('FLOW',hex(r or 0),rr,'leg',d0,'pass',passes);bad+=1;sys.exit(1)
print('the same' if not bad else 'DIFFERENT','seed',SEED,'passes',passes,'legs',legs,'bad',bad,stat)
sys.exit(1 if bad else 0)
