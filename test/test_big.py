#!/usr/bin/env python3
"""
The very large numbers (make test-big), which the other tests do not
reach: products and divisions of 100 000 to 2 000 000 digits, in base 10
and in bases 2, 16 and 200, where Karatsuba and Burnikel-Ziegler run
with their real thresholds, many levels deep.

Two checks:
  - every result is compared to Python's integers (Python 3.12 converts
    millions of digits in reasonable time);
  - the cases marked 'cross' also run with a second build that has every
    option off (the schoolbook multiplication, Knuth's division, the tree
    evaluation...), which must write the very same output: our own
    algorithms checked against each other, independently of Python.

The cases are built from a fixed seed, so every run tests the same ones.
usage: test/test_big.py ./calc [./calc_plain]
"""
import random
import subprocess
import sys
import time

sys.set_int_max_str_digits(0)
OPS = b"()+-*/%"


def symbols(b):
    """b distinct symbols, none of them an operator."""
    if b <= 10:
        return b"0123456789"[:b]
    pool = [c for c in range(48, 127) if bytes([c]) not in OPS]
    pool += list(range(33, 48)) + list(range(0x80, 0x100))
    pool = [c for c in dict.fromkeys(pool) if bytes([c]) not in OPS]
    return bytes(pool[:b])


def to_digits(v, b, powers=None):
    """The digits of v >= 0 in base b, most significant first: split in
    two halves by a power of b, recursively (linear conversions would
    take minutes at a million digits)."""
    if v < b ** 64:
        out = []
        while v:
            out.append(v % b)
            v //= b
        return out[::-1] or [0]
    n = 64
    while b ** (2 * n) <= v:
        n *= 2
    high, low = divmod(v, b ** n)
    low_digits = to_digits(low, b)
    return to_digits(high, b) + [0] * (n - len(low_digits)) + low_digits


def from_digits(digits, b):
    """The value of digits in base b, by halves (see to_digits)."""
    if len(digits) <= 64:
        v = 0
        for d in digits:
            v = v * b + d
        return v
    half = len(digits) // 2
    return from_digits(digits[:half], b) * b ** (len(digits) - half) \
        + from_digits(digits[half:], b)


def write(v, base):
    """v written with the symbols of base (minus: ops[3])."""
    if len(base) == 10:
        text = str(abs(v)).encode()
    else:
        text = bytes(base[d] for d in to_digits(abs(v), len(base)))
    return (OPS[3:4] if v < 0 else b"") + text


def operand(v, base):
    """A signed operand: a negative one in parentheses."""
    return b"(" + write(v, base) + b")" if v < 0 else write(v, base)


def tdiv(a, b):
    """C's division: the quotient truncated toward zero, the remainder of
    the sign of the dividend."""
    q = abs(a) // abs(b)
    q = -q if (a < 0) != (b < 0) else q
    return q, a - q * b


def number(rng, b, digits):
    """A random number of exactly that many digits in base b."""
    return from_digits([rng.randrange(1, b)]
                       + [rng.randrange(b) for _ in range(digits - 1)], b)


def cases():
    """(label, base, left, operator, right, cross) of every case."""
    rng = random.Random(2012)
    a1m, b1m = number(rng, 10, 1000000), number(rng, 10, 1000000)
    d500k = number(rng, 10, 500000)
    yield ("100 000 x 100 000", 10, number(rng, 10, 100000), "*",
           number(rng, 10, 100000), True)
    yield ("300 000 x 300 000", 10, number(rng, 10, 300000), "*",
           number(rng, 10, 300000), False)
    yield ("1 000 000 x 1 000 000", 10, a1m, "*", b1m, False)
    yield ("1 000 000 x 100 000 (unbalanced)", 10, a1m, "*",
           number(rng, 10, 100000), False)
    yield ("-300 000 x 200 000", 10, -number(rng, 10, 300000), "*",
           number(rng, 10, 200000), False)
    x, y = number(rng, 10, 200000), number(rng, 10, 100000)
    yield ("200 000 / 100 000", 10, x, "/", y, True)
    yield ("200 000 % 100 000", 10, x, "%", y, True)
    yield ("1 000 000 / 500 000", 10, a1m, "/", d500k, False)
    yield ("-1 000 000 % 500 000", 10, -a1m, "%", d500k, False)
    yield ("2 000 000 / 1 000 000 (exact)", 10, a1m * b1m, "/", b1m, False)
    yield ("2 000 000 % 1 000 000 (exact: 0)", 10, a1m * b1m, "%", b1m,
           False)
    yield ("1 000 000 / 1 000 (short divisor)", 10, a1m, "/",
           number(rng, 10, 1000), False)
    yield ("600 000 / 590 000 (short quotient)", 10,
           number(rng, 10, 600000), "/", number(rng, 10, 590000), True)
    yield ("base 2: 1 000 000 x 1 000 000", 2, number(rng, 2, 1000000),
           "*", number(rng, 2, 1000000), False)
    yield ("base 2: 3 000 000 / 1 000 000", 2, number(rng, 2, 3000000),
           "/", number(rng, 2, 1000000), False)
    yield ("base 16: 500 000 x 500 000", 16, number(rng, 16, 500000), "*",
           number(rng, 16, 500000), False)
    x, y = number(rng, 200, 200000), number(rng, 200, 100000)
    yield ("base 200: 200 000 x 100 000", 200, x, "*", y, True)
    yield ("base 200: 200 000 % 100 000", 200, x, "%", y, True)


def run(binary, base, expr):
    """The output of the program on expr, and its time."""
    start = time.perf_counter()
    p = subprocess.run([binary, base, OPS, str(len(expr))], input=expr,
                       capture_output=True, timeout=600)
    return p.stdout, p.returncode, time.perf_counter() - start


def check(binaries, case):
    """Runs one case; returns the list of its failures."""
    label, b, left, op, right, cross = case
    base = symbols(b)
    expr = operand(left, base) + op.encode() + operand(right, base)
    if op == "*":
        want = left * right
    else:
        want = tdiv(left, right)[0 if op == "/" else 1]
    want = write(want, base)
    out, code, seconds = run(binaries[0], base, expr)
    fails = [] if out == want and code == 0 else ["wrong result"]
    line = f"  {label:38} {seconds:6.2f} s"
    if cross and len(binaries) > 1:
        plain, code, plain_seconds = run(binaries[1], base, expr)
        if plain != out or code != 0:
            fails.append("options off: different result")
        line += f"   (options off: {plain_seconds:.2f} s)"
    print(line + ("" if not fails else "   FAIL: " + ", ".join(fails)),
          flush=True)
    return fails


def main():
    binaries = sys.argv[1:]
    total, failed = 0, 0
    for case in cases():
        total += 1
        failed += 1 if check(binaries, case) else 0
    print(f"test_big: {total} cases up to 2 000 000 digits, "
          f"{failed} failure(s)")
    sys.exit(1 if failed else 0)


main()
