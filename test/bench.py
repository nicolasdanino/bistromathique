#!/usr/bin/env python3
"""
The benchmark of make bench: about twenty inputs, from a
small division to a product of a million digits and a division with a
short quotient, the long expressions of
small numbers, and the "stack breaker" of the Poirier 2017 project
("1+(" two million times). The inputs are generated from a fixed seed,
so that every run measures the same ones.

Each program is run on each input (the best of three runs under a
second); its peak memory is taken from the system. The first program is
the reference: another one's result must be the same, byte for byte,
or it is marked wrong. Programs of other projects can be compared, as
long as they take the same arguments (base, operators, size).

usage: test/bench.py name=./calc [name=./other ...] [--timeout SECONDS]
"""
import os
import random
import subprocess
import sys
import signal
import tempfile
import time

OPS = b"()+-*/%"
MEMRUN = None


def symbols(b):
    """b distinct symbols, none of them an operator."""
    if b <= 10:
        return b"0123456789"[:b]
    pool = [c for c in range(48, 127) if bytes([c]) not in OPS]
    pool += list(range(33, 48)) + list(range(0x80, 0x100))
    pool = [c for c in dict.fromkeys(pool) if bytes([c]) not in OPS]
    return bytes(pool[:b])


def digits(rng, n, base=b"0123456789"):
    """n random symbols of base, the first one not the zero."""
    return bytes([rng.choice(base[1:])]
                 + [rng.choice(base) for _ in range(n - 1)])


def expression(rng, size):
    """A random expression of about size characters: numbers of up to 40
    digits, +, - and *, nested parentheses."""
    out = []
    depth = 0
    while sum(map(len, out)) < size:
        if rng.random() < 0.3:
            out.append(b"(")
            depth += 1
        out.append(digits(rng, rng.randrange(1, 41)))
        while depth > 0 and rng.random() < 0.3:
            out.append(b")")
            depth -= 1
        out.append(rng.choice([b"+", b"-", b"*"]))
    out.append(b"1" + b")" * depth)
    return b"".join(out)


def inputs():
    """(label, base, expression) of every input."""
    rng = random.Random(2012)
    b200, b180 = symbols(200), symbols(180)
    d = lambda n: digits(rng, n)
    yield "addition 10 000 + 10 000", None, d(10000) + b"+" + d(10000)
    yield "multiplication 5 000 x 5 000", None, d(5000) + b"*" + d(5000)
    x, y = d(10000), d(5000)
    yield "division 10 000 / 5 000", None, x + b"/" + y
    yield "modulo 10 000 % 5 000", None, x + b"%" + y
    yield ("division base 200 (10 000 / 5 000)", b200,
           digits(rng, 10000, b200) + b"/" + digits(rng, 5000, b200))
    yield "expression 67 000 characters", None, expression(rng, 67000)
    yield "100 000 additions", None, b"1+" * 99999 + b"1"
    yield "1 000 000 additions", None, b"1+" * 999999 + b"1"
    yield "10 000 parentheses", None, b"(" * 10000 + b"1" + b")" * 10000
    yield ("1 000 000 nested parentheses", None,
           b"(" * 1000000 + b"1" + b")" * 1000000)
    yield ("200 000 additions base 180", b180, b"+".join(
        digits(rng, rng.randrange(1, 41), b180) for _ in range(200000)))
    yield "multiplication 4 000 x 4 000 (< 8 KB)", None, d(4000) + b"*" + d(4000)
    yield "division 5 000 / 3 000 (< 8 KB)", None, d(5000) + b"/" + d(3000)
    yield "4 000 additions (< 8 KB)", None, b"1+" * 3999 + b"1"
    yield "multiplication 20 000 x 20 000", None, d(20000) + b"*" + d(20000)
    yield ("multiplication 100 000 x 100 000", None,
           d(100000) + b"*" + d(100000))
    yield ("multiplication 199 000 x 219 000", None,
           b"123456789" * 22111 + b"1" + b"*" + b"987654321" * 24333 + b"12")
    yield "division 100 000 / 50 000", None, d(100000) + b"/" + d(50000)
    yield ("multiplication 1 000 000 x 1 000 000", None,
           d(1000000) + b"*" + d(1000000))
    yield "division 1 000 000 / 500 000", None, d(1000000) + b"/" + d(500000)
    yield ("division 600 000 / 590 000 (short quotient)", None,
           d(600000) + b"/" + d(590000))
    yield ("stack breaker 8 MB (Poirier 2017)", None,
           b"1+(" * 2000000 + b"1" + b")" * 2000000)


def run_once(binary, base, path, size, timeout):
    """One run: (output, seconds, peak memory in MB), or (None, verdict,
    0). The program is started by memrun (test/tools/memrun.c), which reports
    its true peak memory and its exit status; after timeout seconds, the
    whole process group is killed."""
    start = time.perf_counter()
    p = subprocess.Popen([MEMRUN, path, binary, base, OPS, str(size)],
                         stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                         start_new_session=True)
    try:
        out, err = p.communicate(timeout=timeout)
    except subprocess.TimeoutExpired:
        os.killpg(p.pid, signal.SIGKILL)
        p.communicate()
        return None, f">{timeout:g} s", 0
    seconds = time.perf_counter() - start
    memory, status = (int(v) for v in err.split())
    if status < 0:
        return None, "crash", 0
    if status > 0:
        return None, f"exit {status}", 0
    return out, seconds, memory / 1024


def measure(binary, base, path, size, timeout):
    """The best of up to three runs, and the peak memory of the last."""
    best = None
    for _ in range(3):
        out, seconds, memory = run_once(binary, base, path, size, timeout)
        if out is None:
            return None, seconds, 0
        best = seconds if best is None else min(best, seconds)
        if seconds > 1:
            break
    return out, best, memory


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    timeout = 20.0
    if "--timeout" in sys.argv:
        timeout = float(sys.argv[sys.argv.index("--timeout") + 1])
        args = [a for a in args if a != sys.argv[sys.argv.index("--timeout") + 1]]
    programs = [a.split("=", 1) for a in args]
    width = max(10, max(len(name) for name, _ in programs) + 1)
    print(f"{'':40}" + "".join(f"{name:>{width + 7}}" for name, _ in programs))
    with tempfile.TemporaryDirectory() as tmp:
        global MEMRUN
        MEMRUN = os.path.join(tmp, "memrun")
        subprocess.run(["cc", "-O2", "-o", MEMRUN, os.path.join(
            os.path.dirname(os.path.abspath(__file__)), "tools", "memrun.c")],
                       check=True)
        for label, base, expr in inputs():
            path = os.path.join(tmp, "input")
            with open(path, "wb") as f:
                f.write(expr)
            base = base or b"0123456789"
            row, reference = [], None
            for i, (name, binary) in enumerate(programs):
                out, seconds, memory = measure(binary, base, path, len(expr),
                                               timeout)
                if i == 0:
                    reference = out
                if out is None:
                    limb = seconds
                elif i > 0 and out != reference:
                    limb = "wrong"
                else:
                    limb = f"{seconds:.3f} s {memory:4.0f} MB"
                row.append(f"{limb:>{width + 7}}")
            print(f"{label:40}" + "".join(row), flush=True)


main()
