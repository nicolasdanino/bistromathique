# gdb_numbers.py for bistro
#
# Makes gdb print the big numbers by their value instead of their fields:
#   (gdb) p *x
#   $1 = -123456789012345678901234567 (3 limbs, B = 1000000000)
#   (gdb) p x->limbs[0]@x->len        (the raw limbs, as before)
# A natural (like the absolute value) knows no base B: it is shown as its
# limbs,
#   (gdb) p half
#   $2 = [123456789 | 12345678] (2 limbs)
#
# Load it in gdb with: source test/tools/gdb_numbers.py
# (or put that line in ~/.gdbinit). A test tool, not part of the
# calculator.

import gdb

SHOWN = 12          # limbs shown in full; beyond, the first and the last


def limbs_of(natural, count):
    """The limbs of a natural, most significant first, as Python integers."""
    limbs = natural['limbs']
    return [int(limbs[i]) for i in range(count)]


def decimal_text(limbs, base):
    """The value in decimal: exact when B is a power of 10 (each limb is
    then k decimal digits), computed with Python otherwise."""
    digits = len(str(base)) - 1
    if base == 10 ** digits:
        text = str(limbs[0]) + ''.join(str(l).zfill(digits)
                                       for l in limbs[1:])
    else:
        total = 0
        for l in limbs:
            total = total * base + l
        text = str(total)
    return text


class IntegerPrinter:
    """A big integer: its value, with its sign (x = sgn(x) * |x|)."""

    def __init__(self, value):
        self.value = value

    def to_string(self):
        natural = self.value['abs']
        count = int(natural['limb_count'])
        base = int(self.value['limb_base'])
        if count == 0 or base < 2:
            return '(empty integer)'
        sign = '-' if str(self.value['sign']) == 'NEGATIVE' else ''
        if count <= 4 * SHOWN:
            text = decimal_text(limbs_of(natural, count), base)
        else:
            head = decimal_text(limbs_of(natural, SHOWN), base)
            text = head + '...(%d more limbs)' % (count - SHOWN)
        return '%s%s (%d limbs, B = %d)' % (sign, text, count, base)


class NaturalPrinter:
    """A big natural (no base B inside): its limbs."""

    def __init__(self, value):
        self.value = value

    def to_string(self):
        count = int(self.value['limb_count'])
        limbs = self.value['limbs']
        shown = [str(int(limbs[i])) for i in range(min(count, SHOWN))]
        more = ' | ...' if count > SHOWN else ''
        return '[%s%s] (%d limbs)' % (' | '.join(shown), more, count)


INTEGERS = ('s_big_integer',)
NATURALS = ('s_big_natural', 's_big_natural_view_only')


def lookup(value):
    tag = value.type.strip_typedefs().tag
    if tag in INTEGERS:
        return IntegerPrinter(value)
    if tag in NATURALS:
        return NaturalPrinter(value)
    return None


gdb.pretty_printers.append(lookup)
