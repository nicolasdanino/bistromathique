#!/usr/bin/env python3
"""
Differential test of the division and the modulo against Python's
integers, in sizes that reach Burnikel-Ziegler's division (make BZ=1:
a divisor of 2 * ALGO_BURNIKEL_ZIEGLER_LIMBS limbs and more, a quotient of at least
half of it) and the division with a short quotient (make SHORTDIV=1:
a quotient below half the divisor), in bases from 2 to 248. Each dividend is built from a
known quotient and remainder, a = b * q + r, in shapes that reach every
branch of the recursion:
  random  : q and r random
  largest : q with every digit the largest, r = b - 1 (the estimates
            then meet the case a1 = b1 of algo_burnikel_ziegler_3by2)
  exact   : r = 0
  low     : a divisor starting with its smallest digit (a large
            normalization factor)
with every combination of signs (C's rules: the quotient is truncated
toward zero, the remainder has the sign of the dividend).
usage: test/fuzz_bz.py ./calc SEED CASES [THRESHOLD]
"""
import random, subprocess, sys
sys.set_int_max_str_digits(0)
binary = sys.argv[1]
rng = random.Random(int(sys.argv[2]))
N = int(sys.argv[3])
T = int(sys.argv[4]) if len(sys.argv) > 4 else 32   # ALGO_BURNIKEL_ZIEGLER_LIMBS
OPS = b"()+-*/%"


def limb_digits(b):
    """k, the digits of the user's base in one limb (as big_integer_choose_limb_base)."""
    k, B = 1, b
    while B * b <= 4294967295 and (B * b) ** 2 <= 2 ** 64 - 1:
        B *= b
        k += 1
    return k


def symbols(b):
    """b distinct symbols, none of them an operator."""
    pool = [c for c in range(33, 127) if bytes([c]) not in OPS]
    pool += list(range(0xA0, 0xC0)) + list(range(0x80, 0xA0)) + list(range(0xC0, 0x100))
    pool += list(range(1, 33)) + [127]
    assert len(pool) == 248 and b <= len(pool), (b, len(pool))
    return bytes(pool[:b])


def to_str(v, base):
    """v written with the symbols of base, the minus being ops[3]."""
    if v == 0:
        return base[:1]
    neg, v, out = v < 0, abs(v), []
    while v:
        out.append(base[v % len(base)])
        v //= len(base)
    return (OPS[3:4] if neg else b'') + bytes(reversed(out))


def operand(v, base):
    """A signed operand: a negative one in parentheses."""
    return b'(' + to_str(v, base) + b')' if v < 0 else to_str(v, base)


def tdiv(a, b):
    """C's division: quotient truncated toward zero."""
    q = abs(a) // abs(b)
    q = -q if (a < 0) != (b < 0) else q
    return q, a - q * b


fails = 0
for case in range(N):
    b = rng.choice([10, 10, 2, 16, 200, rng.randrange(3, 249)])
    base, k = symbols(b), limb_digits(b)
    n = rng.choice([2 * T, 2 * T + 1, 3 * T, 4 * T - 1, 4 * T,
                    rng.randrange(2 * T, 300), rng.randrange(300, 900),
                    rng.randrange(900, 2500)])
    m = rng.choice([max(T, n // 10), n // 2, n, 2 * n, rng.randrange(T, 3 * n),
                    rng.randrange(1, max(2, n // 10)), max(1, n // 10 - 1),
                    rng.randrange(max(1, n // 10), max(2, n // 2)), max(1, n // 2 - 1)])
    shape = rng.choice(['random', 'largest', 'exact', 'low'])
    nd, qd = n * k - rng.randrange(k), m * k - rng.randrange(k)
    if shape == 'low':
        div = b ** (nd - 1) + rng.randrange(b ** (nd - 1))
    else:
        div = rng.randrange(b ** (nd - 1), b ** nd)
    q = b ** qd - 1 if shape == 'largest' else rng.randrange(b ** (qd - 1), b ** qd)
    r = div - 1 if shape == 'largest' else (0 if shape == 'exact' else rng.randrange(div))
    a = div * q + r
    sa, sb = rng.choice([(1, 1), (-1, 1), (1, -1), (-1, -1)])
    for op in (b'/', b'%'):
        e = operand(sa * a, base) + op + operand(sb * div, base)
        want = to_str(tdiv(sa * a, sb * div)[0 if op == b'/' else 1], base)
        p = subprocess.run([binary, base, OPS, str(len(e))], input=e,
                           capture_output=True, timeout=120)
        if (p.stdout != want or p.returncode != 0 or b'runtime error' in p.stderr
                or b'ERROR' in p.stderr):
            fails += 1
            if fails <= 4:
                print("FAIL base", b, "limbs", n, m, shape, op, p.stdout[:30],
                      want[:30], p.stderr[-300:])
print(f"fuzz_bz: {N} divisions and modulos (bases 2 to 248, largest "
      f"quotients, exact, large normalization, every sign), {fails} failure(s)")
sys.exit(1 if fails else 0)
