#!/usr/bin/env python3
##
## check_norm.py for bistro
##
## make norm: checks the rules of the Epitech norm the project follows, on
## every C file and header of the program (src/, include/) and of the
## tests (test/). The limit of five functions per file is an accepted
## deviation (README, "Epitech norm"): it is reported, not refused. A
## constant table (static const) may be given its values where it is
## declared, the only way C has to fill it.
## Exit code 1 if any rule is broken.
##

import glob
import re
import sys

KEYWORDS = r"\b(if|while|for|switch|return)\("
DECL = re.compile(r"^\s+(?:const |unsigned |signed |static |struct )*"
                  r"[a-z_]\w*[\t ]+\**\w+(\[[^\]]*\])?\s*=")


def strip_comments(text):
    """The text with its comments and strings blanked, lines kept."""
    def blank(match):
        return re.sub(r"[^\n]", " ", match.group(0))
    text = re.sub(r"/\*.*?\*/", blank, text, flags=re.S)
    return re.sub(r'"(\\.|[^"\\\n])*"', blank, text)


def nested_ternaries(code):
    """The lines where a ternary opens inside another one: its condition
    or its branches (the depth of parentheses is followed, and a comma or
    the end of the statement closes the ternaries of its depth)."""
    lines, depth, opened = [], 0, []
    for index, char in enumerate(code):
        if char == "(":
            depth += 1
        elif char == ")":
            opened = [d for d in opened if d < depth]
            depth -= 1
        elif char == ",":
            opened = [d for d in opened if d < depth]
        elif char in ";{}":
            depth, opened = 0, []
        elif char == "?":
            if any(d <= depth for d in opened):
                lines.append(code.count("\n", 0, index) + 1)
            opened.append(depth)
    return sorted(set(lines))


def functions(code):
    """(name, first line, body lines, parameters) of each definition."""
    found = []
    pattern = re.compile(r"^[a-z_][\w \t\*]*?\b(\w+)\(([^;{}]*?)\)\s*\n\{",
                         re.M)
    for match in pattern.finditer(code):
        start = match.end() - 1
        depth, end = 0, start
        while True:
            depth += {"{": 1, "}": -1}.get(code[end], 0)
            end += 1
            if depth == 0:
                break
        body = code[start + 1:end - 1].strip("\n").split("\n")
        params = [p for p in match.group(2).replace("\n", " ").split(",")
                  if p.strip() and p.strip() != "void"]
        line = code.count("\n", 0, match.start()) + 1
        brace = code.count("\n", 0, start) + 1
        found.append((match.group(1), line, body, params, brace))
    return found


def check_file(path, errors, counts):
    raw = open(path, encoding="latin-1").read()
    code = strip_comments(raw)
    lines = raw.split("\n")
    name = path
    if not raw.startswith("/*\n** ") and not raw.startswith("##"):
        errors.append((name, 1, "no Epitech header"))
    for number, line in enumerate(lines, 1):
        if len(line.expandtabs(8)) > 80:
            errors.append((name, number, "more than 80 columns"))
        if re.search(r"[ \t]+$", line):
            errors.append((name, number, "space at the end of the line"))
    for number, line in enumerate(code.split("\n"), 1):
        if re.search(KEYWORDS, line):
            errors.append((name, number, "no space after a keyword"))
        if re.search(r"\breturn\s+[^(;\s]", line):
            errors.append((name, number, "return without parentheses"))
        if re.search(r"\bgoto\b", line):
            errors.append((name, number, "goto"))
        if (re.search(r";\s*[^\s\\]", line)
                and not re.search(r"\bfor\s*\(", line)):
            errors.append((name, number, "two statements on one line"))
        macro = re.match(r"\s*#\s*define\s+(\w+)", line)
        if macro and macro.group(1) != macro.group(1).upper():
            errors.append((name, number, "macro not in capitals"))
    for number in nested_ternaries(code):
        errors.append((name, number, "nested ternaries"))
    if path.endswith(".h") and not re.search(r"#\s*ifndef", code):
        errors.append((name, 1, "header without include guard"))
    defined = functions(code)
    counts[name] = len(defined)
    for function, line, body, params, brace in defined:
        if len(body) > 25:
            errors.append((name, line, "%s: %d lines" % (function, len(body))))
        if len(params) > 4:
            errors.append((name, line, "%s: %d parameters" % (function,
                                                               len(params))))
        for offset, text in enumerate(body, 1):
            if DECL.match(text) and not re.match(r"\s*static\b.*\bconst\b",
                                                 text):
                errors.append((name, brace + offset,
                               "%s: declaration with a value" % function))
        raw_body = raw.split("\n")[brace:brace + len(body)]
        if any("/*" in text for text in raw_body):
            errors.append((name, line, "%s: comment inside" % function))


def main():
    paths = sorted(glob.glob("src/*.c") + glob.glob("include/*.h")
                   + glob.glob("test/*.c") + glob.glob("test/*.h")
                   + glob.glob("test/tools/*.c"))
    errors, counts = [], {}
    for path in paths:
        check_file(path, errors, counts)
    for name, line, message in errors:
        print("%s:%d: %s" % (name, line, message))
    over = sorted(name for name, count in counts.items() if count > 5)
    print("norm: %d file(s), %d error(s); %d file(s) with more than five "
          "functions (accepted, see the README)"
          % (len(paths), len(errors), len(over)))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
