#!/usr/bin/env python3
"""
Differential test of the limbs against Python's integers.

The numbers are stored several digits per limb (k digits of a base b,
the limb base B = b^k). The risky cases are at the edges of the limbs:
lengths around k (k - 1, k, k + 1, 2k...), numbers made only of the
largest digit, divisors like 1000...0 (the largest normalization factor)
or 99...9, exact multiples, negative operands. Each case is computed by
./calc and by Python, in a random base from 2 to 248 symbols.

usage: test/fuzz_limbs.py ./calc SEED CASES
       WIDE=4294967295 test/fuzz_limbs.py ./calc 1 1000   (make NARROW=1)
"""
import random, subprocess, sys
OPS=b"()+-*/%"
import os
WIDE=int(os.environ.get("WIDE", 2**64-1))
def mkbase(n, rng):
    ascii_=[c for c in range(33,127) if bytes([c]) not in OPS]
    high=list(range(0xC0,0x100))+list(range(0xA0,0xC0))
    rng.shuffle(ascii_)
    if n<=len(ascii_): return bytes(ascii_[:n])
    # beyond ASCII: the high bytes, then the control bytes (a symbol is a
    # byte: any distinct bytes make a base)
    lead=[c for c in high if c>=0xC0]; cont=[c for c in high if c<0xC0]+list(range(0x80,0xA0))
    base=bytes(ascii_+cont+lead+list(range(1, 33)) + [127])[:n]
    assert len(base)==n, (n, len(base))
    return base
def to_str(v, base, minus):
    if v==0: return base[:1]
    neg=v<0; v=abs(v); out=[]
    while v: out.append(base[v%len(base)]); v//=len(base)
    return (bytes([minus]) if neg else b'')+bytes(reversed(out))
def digits(v, base):
    return to_str(v, base, 0)
def trunc_div(a,b):
    q=abs(a)//abs(b); return q if (a<0)==(b<0) else -q
def pattern(rng, b, n):
    kind=rng.randrange(7)
    if kind==0: return rng.randrange(b**(n-1), b**n)              # random n digits
    if kind==1: return b**n-1                                     # all max digits
    if kind==2: return b**(n-1)                                   # 1 followed by zeros
    if kind==3: return b**(n-1)+rng.randrange(b)                  # 1, zeros, small
    if kind==4: return (b**n-1)-rng.randrange(1,b)                # near all max
    if kind==5: return rng.randrange(1,b)*b**(n-1)+b**(n-2 if n>1 else 0)-1
    return rng.randrange(1, b**n)
rng=random.Random(int(sys.argv[2])); binary=sys.argv[1]; n_cases=int(sys.argv[3])
fails=0
skipped=0
for case in range(n_cases):
    b=rng.choice([2,3,7,10,16,36,100,200,248,rng.randrange(2,249)])
    base=mkbase(b,rng)
    k=1; B=b
    while B*b<=4294967295 and (B*b)**2<=WIDE: B*=b; k+=1
    def ln(): return max(1, rng.choice([1,2,k-1,k,k+1,2*k,2*k+1,3*k,rng.randrange(1,40),rng.randrange(1,400)]))
    a=pattern(rng,b,ln()); c=max(1,pattern(rng,b,ln()))
    if rng.random()<0.3: a,c=a*c+rng.randrange(0,c), c
    sa=-1 if rng.random()<0.3 else 1; sc=-1 if rng.random()<0.3 else 1
    op=rng.choice(b"+-*/%")
    A=sa*a; C=sc*c
    minus=OPS[3]
    ta=(bytes([minus]) if A<0 else b'')+digits(abs(A),base); tc=(bytes([minus]) if C<0 else b'')+digits(abs(C),base)
    expr=b'('+ta+b')'+bytes([op])+b'('+tc+b')'
    if op in b'/%' and C==0: continue
    r={ord('+'):A+C, ord('-'):A-C, ord('*'):A*C, ord('/'):trunc_div(A,C) if C else 0, ord('%'):(A-C*trunc_div(A,C)) if C else 0}[op]
    exp=to_str(r,base,minus)
    p=subprocess.run([binary,base,OPS,str(len(expr))],input=expr,capture_output=True)
    if p.stdout!=exp or b'runtime error' in p.stderr or b'ERROR' in p.stderr or p.returncode not in (0,):
        fails+=1
        if fails<=5: print("FAIL base",b,"op",chr(op),"lengths",len(ta),len(tc),p.stdout[:40],exp[:40],p.stderr[:200])
print(f"fuzz_limbs: {n_cases-skipped} cases (bases 2 to 248, limb edges), {fails} failure(s)")
sys.exit(1 if fails else 0)
