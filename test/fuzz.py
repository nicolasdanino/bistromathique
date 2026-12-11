#!/usr/bin/env python3
##
## fuzz.py for bistro
##
## Differential fuzzing: ./calc against an independent reference of the
## subject's rules, written in Python with Python's own big integers.
##
## Each case draws a random syntax (a base of 2 to 248 symbols and 7
## operators, any bytes from 1 to 255), then either a valid expression
## (big numbers, unary chains, nested parentheses, all five operators),
## a broken one (a character removed or added, an unknown byte), or bad
## arguments. The standard output and the exit code must match exactly.
##
## usage: test/fuzz.py [./calc] [--cases N] [--seed S]
##

import argparse
import random
import subprocess
import sys

USAGE = b'Usage : ./calc base ops"()+-*/%" exp_len\n'
SYNTAX_ERROR = b"syntax error"


class SyntaxErr(Exception):
    """Any invalid expression, including a division by zero."""


# ---------------------------------------------------------------- syntax

def check_syntax(base, ops):
    """The status of syntax_init, in the order of the subject's main."""
    if (len(base) < 2 or len(base) > 254 or len(set(base)) != len(base)):
        return "Bad base"
    if (len(ops) != 7 or len(set(ops)) != 7 or set(ops) & set(base)):
        return "Bad ops"
    return None


# ------------------------------------------------------------- reference

def tokenize(expr, base, ops):
    """Numbers as ints, operators as their index in ops (0 to 6)."""
    tokens, i = [], 0
    while i < len(expr):
        c = expr[i]
        if c in base:
            value = 0
            while i < len(expr) and expr[i] in base:
                value = value * len(base) + base.index(expr[i])
                i += 1
            tokens.append(("n", value))
        elif c in ops:
            tokens.append(("o", ops.index(c)))
            i += 1
        else:
            raise SyntaxErr()
    return tokens


class Parser:
    """expr := term (+|- term)*, term := factor (*|/|% factor)*,
    factor := (+|-) factor | primary, primary := ( expr ) | number."""

    def __init__(self, tokens):
        self.tokens, self.pos = tokens, 0

    def peek(self):
        return self.tokens[self.pos] if self.pos < len(self.tokens) else None

    def take_op(self, allowed):
        token = self.peek()
        if token and token[0] == "o" and token[1] in allowed:
            self.pos += 1
            return token[1]
        return None

    def expr(self):
        value = self.term()
        op = self.take_op((2, 3))
        while op is not None:
            right = self.term()
            value = value + right if op == 2 else value - right
            op = self.take_op((2, 3))
        return value

    def term(self):
        value = self.factor()
        op = self.take_op((4, 5, 6))
        while op is not None:
            value = apply(op, value, self.factor())
            op = self.take_op((4, 5, 6))
        return value

    def factor(self):
        signs = []
        op = self.take_op((2, 3))
        while op is not None:
            signs.append(op)
            op = self.take_op((2, 3))
        value = self.primary()
        for sign in reversed(signs):
            value = -value if sign == 3 else value
        return value

    def primary(self):
        token = self.peek()
        if token is None:
            raise SyntaxErr()
        if token == ("o", 0):
            self.pos += 1
            value = self.expr()
            if self.take_op((1,)) is None:
                raise SyntaxErr()
            return value
        if token[0] == "n":
            self.pos += 1
            return token[1]
        raise SyntaxErr()


def apply(op, a, b):
    """C semantics: division truncated toward zero, modulo of the sign
    of the dividend."""
    if op == 4:
        return a * b
    if b == 0:
        raise SyntaxErr()
    q = abs(a) // abs(b)
    q = q if (a >= 0) == (b >= 0) else -q
    return q if op == 5 else a - q * b


def to_base(value, base, minus):
    if value == 0:
        return base[0:1]
    digits = bytearray()
    n = abs(value)
    while n:
        digits.append(base[n % len(base)])
        n //= len(base)
    digits.reverse()
    return (bytes([minus]) if value < 0 else b"") + bytes(digits)


def reference(base, ops, expr):
    try:
        parser = Parser(tokenize(expr, base, ops))
        value = parser.expr()
        if parser.pos != len(parser.tokens):
            raise SyntaxErr()
    except SyntaxErr:
        return SYNTAX_ERROR
    return to_base(value, base, ops[3])


# ------------------------------------------------------------- generators

def random_syntax(rng):
    size = rng.choice([2, 3, 7, 10, 16, 36, 60, 100, 200, 248,
                       rng.randint(2, 248)])
    symbols = list(range(1, 256))
    rng.shuffle(symbols)
    return bytes(symbols[:size]), bytes(symbols[size:size + 7])


def random_number(rng, base):
    length = rng.choice([1, 1, 2, 5, 20, 60, 150])
    digits = [rng.choice(base) for _ in range(length)]
    return bytes(digits)


def random_expr(rng, base, ops, depth=0):
    """A random valid expression (it may still divide by zero)."""
    choice = rng.random()
    if depth > 6 or choice < 0.3:
        return random_number(rng, base)
    if choice < 0.45:
        return bytes([ops[rng.choice((2, 3))]]) + random_expr(
            rng, base, ops, depth + 1)
    if choice < 0.6:
        return (bytes([ops[0]]) + random_expr(rng, base, ops, depth + 1)
                + bytes([ops[1]]))
    op = ops[rng.randint(2, 6)]
    return (random_expr(rng, base, ops, depth + 1) + bytes([op])
            + random_expr(rng, base, ops, depth + 1))


def mutate(rng, expr, base, ops):
    """Breaks an expression: removes, doubles or adds a character."""
    expr = bytearray(expr)
    kind = rng.randint(0, 3)
    pos = rng.randint(0, len(expr))
    if kind == 0 and expr:
        del expr[min(pos, len(expr) - 1)]
    elif kind == 1:
        expr.insert(pos, rng.choice(ops))
    elif kind == 2:
        unknown = [b for b in range(1, 256) if b not in base and b not in ops]
        if unknown:
            expr.insert(pos, rng.choice(unknown))
    else:
        expr.insert(pos, ops[rng.choice((0, 1))])
    return bytes(expr)


# ------------------------------------------------------------------- run

def run(calc, base, ops, expr, size=None):
    size = len(expr) if size is None else size
    p = subprocess.run([calc, base, ops, str(size).encode()], input=expr,
                       capture_output=True, timeout=30)
    return p.stdout, p.returncode


def argument_cases(rng):
    """Bad arguments: a base of one symbol, a duplicate in the base, six
    operators, an operator taken from the base, a duplicate operator."""
    base, ops = random_syntax(rng)
    return [(base[:1], ops), (base[:1] + base[:1] + base[2:], ops),
            (base, ops[:6]), (base, ops[:6] + base[:1]),
            (base, ops[:6] + ops[:1])]


def check_arguments(calc, rng):
    """Returns (cases checked, failures)."""
    checked, failures = 0, 0
    for base, ops in argument_cases(rng):
        error = check_syntax(base, ops)
        if error is None:
            continue
        expected = (error.encode() + b"\n", 1 if error == "Bad base" else 5)
        checked += 1
        got = run(calc, base, ops, b"1")
        if got != expected:
            failures += 1
            print(f"FAIL arguments: base={base.hex()} ops={ops.hex()} "
                  f"got {got!r}, expected {expected!r}")
    base, ops = b"0123456789", b"()+-*/%"
    for size, expected in ((4, (b"could not read\n", 4)),
                           (0, (b"Bad expr len\n", 2)),
                           (2, (b"12", 0))):
        checked += 1
        got = run(calc, base, ops, b"123", size)
        if got != expected:
            failures += 1
            print(f"FAIL size {size}: got {got!r}, expected {expected!r}")
    return checked, failures


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("calc", nargs="?", default="./calc")
    parser.add_argument("--cases", type=int, default=1000)
    parser.add_argument("--seed", type=int, default=2012)
    args = parser.parse_args()
    rng = random.Random(args.seed)
    counts = {"valid": 0, "broken": 0, "arguments": 0}
    failures = 0
    for case in range(args.cases):
        base, ops = random_syntax(rng)
        if check_syntax(base, ops) is not None:
            continue
        expr = random_expr(rng, base, ops)
        kind = "valid"
        if rng.random() < 0.3:
            expr, kind = mutate(rng, expr, base, ops), "broken"
        expected, code = reference(base, ops, expr), 0
        if not expr:
            expected, code = b"Bad expr len\n", 2
        got, got_code = run(args.calc, base, ops, expr)
        counts[kind] += 1
        if (got, got_code) != (expected, code):
            failures += 1
            print(f"FAIL case {case} ({kind}): base={base.hex()} "
                  f"ops={ops.hex()} expr={expr.hex()}\n"
                  f"     got {got[:60]!r} [{got_code}], "
                  f"expected {expected[:60]!r} [{code}]")
        if case % 10 == 0:
            checked, failed = check_arguments(args.calc, rng)
            counts["arguments"] += checked
            failures += failed
    print(f"fuzz: {counts['valid']} valid, {counts['broken']} broken, "
          f"{counts['arguments']} argument checks, {failures} failure(s) "
          f"(seed {args.seed})")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
