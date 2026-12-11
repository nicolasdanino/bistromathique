#!/usr/bin/env python3
#
# callers.py for bistro
#
# Writes, at the end of the comment of every function of src/, the list
# of the functions that call it:
#   ** Called by: big_integer_multiply_close, algo_karatsuba_multiply
#                 (algo_karatsuba.c)
# A caller from another file carries its file name. A function passed as
# a pointer (a callback) is marked as such, and one stored in a global
# (a table, or a struct like g_operator_add) names that global.
#
#   python3 test/callers.py           rewrites the lists (make callers)
#   python3 test/callers.py --check   fails if a list is out of date
#                                     (make test)
#
# The lists are computed, never written by hand: a list that no longer
# matches the code is a test failure, not a silent lie.

import glob
import os
import re
import sys

WIDTH = 80
TAG = '** Called by: '
INDENT = '**' + ' ' * (len(TAG) - 2)
DEF = re.compile(r'^(static\s+)?[a-z][\w \t*]*?\b(\w+)\(([^;{]*?)\)\s*\n\{',
                 re.M)


def mask(text):
    """The text with comments, strings and characters blanked out (same
    offsets), so that a name in them is never taken for a use."""
    out = list(text)
    i = 0
    while i < len(text):
        if text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = len(text) if j < 0 else j + 2
        elif text[i] in '"\'':
            j = i + 1
            while j < len(text) and text[j] != text[i]:
                j += 2 if text[j] == '\\' else 1
            j += 1
        else:
            i += 1
            continue
        for k in range(i, j):
            if out[k] != '\n':
                out[k] = ' '
        i = j
    return ''.join(out)


def functions(path, text, masked):
    """The functions defined in a file: name, static or not, and the
    offsets of the definition and of its body."""
    found = []
    for m in DEF.finditer(masked):
        body_start = m.end() - 1
        depth = 0
        for k in range(body_start, len(masked)):
            depth += {'{': 1, '}': -1}.get(masked[k], 0)
            if depth == 0:
                break
        found.append({'name': m.group(2), 'static': bool(m.group(1)),
                      'file': path, 'start': m.start(),
                      'body': (body_start, k + 1)})
    return found


def graph(files):
    """For every function (file, name): its callers, as (label, kind)."""
    texts = {f: open(f).read() for f in files}
    masked = {f: mask(t) for f, t in texts.items()}
    defs = {f: functions(f, texts[f], masked[f]) for f in files}
    public = {d['name'] for f in files for d in defs[f] if not d['static']}
    local = {f: {d['name'] for d in defs[f] if d['static']} for f in files}
    names = public | {n for f in files for n in local[f]}
    # a macro with parameters named like a function in capitals (for
    # instance COUNTER_CREATE for counter_create) calls that function:
    # each use of the macro counts as a call
    macros = {}
    for h in sorted(glob.glob('include/*.h')) + list(files):
        for m in re.finditer(r'#\s*define\s+([A-Z][A-Z0-9_]*)\(',
                             open(h).read()):
            if m.group(1).lower() in names:
                macros[m.group(1)] = m.group(1).lower()
    word = re.compile(r'\b(' + '|'.join(sorted(names | set(macros),
                                               key=len, reverse=True))
                      + r')\b')
    callers = {}

    def target(f, name):
        return (f, name) if name in local[f] else ('*', name)

    for f in files:
        spans = [(d['start'], d['body'][1]) for d in defs[f]]
        for d in defs[f]:
            a, b = d['body']
            for m in word.finditer(masked[f], a, b):
                name = macros.get(m.group(1), m.group(1))
                after = masked[f][m.end():m.end() + 2].lstrip()
                kind = 'call' if after.startswith('(') else 'callback'
                callers.setdefault(target(f, name), set()).add(
                    (d['name'], f, kind, d['name'] == name))
        # uses outside any function (signature included): the globals
        pos = 0
        for a, b in sorted(spans) + [(len(masked[f]), len(masked[f]))]:
            chunk = masked[f][pos:a]
            for m in word.finditer(chunk):
                before = chunk[:m.start()]
                tables = re.findall(r'\b(g_\w+)\s*(\[\s*\])?\s*=', before)
                if tables and not re.search(r'\)\s*;', chunk[m.end():
                                                             m.end() + 80]):
                    name, array = tables[-1]
                    label = ('the table ' if array else 'the global ') + name
                    callers.setdefault(target(f, m.group(1)), set()).add(
                        (label, f, 'table', False))
            pos = b
    return texts, defs, callers


def caller_text(fn, found, tested):
    """The words after 'Called by: ' for one function."""
    if fn['name'] == 'main':
        return ['the C runtime (the program starts here)']
    items = []
    recursive = False
    for label, f, kind, self_call in sorted(found):
        if self_call:
            recursive = True
            continue
        where = '' if f == fn['file'] else ' (' + os.path.basename(f) + ')'
        mark = ', as a callback' if kind == 'callback' else ''
        items.append(label + where + mark if not mark else
                     label + (where[:-1] + mark + ')' if where else
                              ' (as a callback)'))
    if recursive:
        items.append('itself (recursion)')
    if not items:
        items.append('the tests only' if tested else 'nothing: unused')
    return items


def wrap(items):
    lines = []
    line = TAG
    for i, item in enumerate(items):
        piece = item + (',' if i < len(items) - 1 else '')
        if len(line) > len(TAG) and len(line) + 1 + len(piece) > WIDTH:
            lines.append(line.rstrip())
            line = INDENT
        line += ('' if line in (TAG, INDENT) else ' ') + piece
    lines.append(line)
    return lines


def rewrite(text, fns, callers, tested):
    """The text with the list of every function set, from the last
    definition to the first so that the offsets stay right."""
    for fn in sorted(fns, key=lambda d: d['start'], reverse=True):
        key = (fn['file'], fn['name']) if fn['static'] else ('*',
                                                            fn['name'])
        new = wrap(caller_text(fn, callers.get(key, set()),
                               fn['name'] in tested))
        start = fn['start']
        head = text[:start]
        end_comment = head.rstrip('\n')
        if end_comment.endswith('*/') and head.endswith('*/\n'):
            open_at = head.rfind('/*')
            block = head[open_at:len(head) - 3].rstrip('\n').split('\n')
            # drop the list written last time
            k = next((i for i, l in enumerate(block) if l.startswith(TAG)),
                     None)
            if k is not None:
                block = block[:k]
                while block and block[-1] in ('**', ''):
                    block.pop()
            body = block + (['**'] if len(block) > 1 else []) + new
            text = head[:open_at] + '\n'.join(body) + '\n*/\n' + text[start:]
        else:
            text = head + '/*\n' + '\n'.join(new) + '\n*/\n' + text[start:]
    return text


def main():
    check = '--check' in sys.argv[1:]
    files = sorted(glob.glob('src/*.c'))
    tests = ''.join(mask(open(f).read()) for f in glob.glob('test/*.c'))
    texts, defs, callers = graph(files)
    tested = {n for n in {d['name'] for f in files for d in defs[f]}
              if re.search(r'\b' + n + r'\b', tests)}
    stale = []
    for f in files:
        new = rewrite(texts[f], defs[f], callers, tested)
        if new != texts[f]:
            stale.append(f)
            if not check:
                open(f, 'w').write(new)
    if check and stale:
        print('callers: out of date in ' + ', '.join(stale)
              + ': run make callers')
        return 1
    print('callers: ' + ('up to date' if check else
                         '%d files updated' % len(stale)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
