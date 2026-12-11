#!/usr/bin/env python3
"""
Differential test of the multiplication against Python's integers, in
sizes that reach Karatsuba's algorithm (ALGO_KARATSUBA_LIMBS limbs and
more): operands around multiples of the threshold, balanced or very
unbalanced (the blocks), made of the largest digit (the carries of the
middle term), with zero halves, negative signs, in bases from 2 to 248.

usage: test/fuzz_karatsuba.py ./calc SEED CASES [THRESHOLD]
"""
import random, subprocess, sys
sys.set_int_max_str_digits(0)
binary=sys.argv[1]; rng=random.Random(int(sys.argv[2])); N=int(sys.argv[3])
OPS=b"()+-*/%"
def kof(b):
    k=1; B=b
    while B*b<=4294967295 and (B*b)**2<=2**64-1: B*=b; k+=1
    return k
def to_str(v, base):
    if v==0: return base[:1]
    neg=v<0; v=abs(v); out=[]
    while v: out.append(base[v%len(base)]); v//=len(base)
    return (b'-' if neg else b'')+bytes(reversed(out))
def pattern(n, b, kind):
    if kind==0: return rng.randrange(b**(n-1), b**n)
    if kind==1: return b**n-1                                  # every digit the largest
    if kind==2: return b**(n-1)                                # 1 then zeros: low half zero
    if kind==3: return rng.randrange(1, b**(n//3+1))*b**(n-n//3-1)+rng.randrange(b**(n//3+1))  # zero middle
    return rng.randrange(b**(n-1), b**n)
fails=0
for case in range(N):
    b=rng.choice([10,10,2,16,200,rng.randrange(3,249)])
    base=bytes(c for c in range(33,127) if bytes([c]) not in OPS)[:b] if b<=87 else bytes([c for c in range(33,127) if bytes([c]) not in OPS]+list(range(0xA0,0xC0))+list(range(0x80,0xA0))+list(range(0xC0,0x100))+list(range(1, 33)) + [127])[:b]
    assert len(base)==b, (b, len(base))
    k=kof(b); T=int(sys.argv[4]) if len(sys.argv)>4 else 32   # ALGO_KARATSUBA_LIMBS
    limbs=rng.choice([T-1,T,T+1,2*T-1,2*T,2*T+1,3*T,4*T+3,rng.randrange(T,300),rng.randrange(300,1500)])
    shape=rng.choice(['eq','close','half','half+1','long','tiny','2/3'])
    thirds=2*((limbs+2)//3)                                    # Toom-3 needs more than two thirds
    other={'eq':limbs,'close':max(1,limbs-rng.randrange(1,5)),'half':max(1,limbs//2),'half+1':limbs//2+1,'long':max(1,limbs//rng.randrange(3,9)),'tiny':rng.randrange(1,T),'2/3':max(1,thirds+rng.randrange(-1,2))}[shape]
    x=pattern(limbs*k-rng.randrange(0,k), b, rng.randrange(5)); y=pattern(max(1,other*k-rng.randrange(0,k)), b, rng.randrange(5))
    if rng.random()<0.5: x,y=y,x
    sx=-1 if rng.random()<0.25 else 1; sy=-1 if rng.random()<0.25 else 1
    e=(b'(-' if sx<0 else b'')+to_str(x,base)+(b')' if sx<0 else b'')+b'*'+(b'(-' if sy<0 else b'')+to_str(y,base)+(b')' if sy<0 else b'')
    e=e.replace(b'(-',b'('+OPS[3:4])
    exp=to_str(sx*sy*x*y, base).replace(b'-',OPS[3:4],1) if sx*sy*x*y<0 else to_str(x*y,base)
    p=subprocess.run([binary,base,OPS,str(len(e))],input=e,capture_output=True,timeout=120)
    bad = p.stdout!=exp or b'runtime error' in p.stderr or b'ERROR' in p.stderr or p.returncode!=0
    if bad:
        fails+=1
        if fails<=4: print("FAIL base",b,"limbs",limbs,other,shape,p.stdout[:30],exp[:30],p.stderr[-300:])
print(f"fuzz_karatsuba: {N} products (bases 2 to 248, around the threshold, unbalanced, all largest digits, zero halves), {fails} failure(s)")
sys.exit(1 if fails else 0)
