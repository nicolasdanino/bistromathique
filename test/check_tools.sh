#!/bin/bash
##
## check_tools.sh for bistro
##
## make check-tools: the tools that accept the code must be able to refuse
## it. Each one is given something wrong on purpose, and must fail: a tool
## that always succeeds proves nothing. Run by make test-all.
##

cd "$(dirname "$0")/.." || exit 1
ROOT=$(pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
pass=0
total=0

## must_fail LABEL COMMAND...: the command must exit with a non-zero code
must_fail()
{
  local label="$1"

  shift
  total=$((total + 1))
  if "$@" > "$WORK/log" 2>&1; then
    printf '  FAIL   %s: succeeded instead of failing\n' "$label"
  else
    pass=$((pass + 1))
    printf '  ok     %s fails, as it must\n' "$label"
  fi
}

## a calculator that always prints 0, and one that adds a newline
printf '#!/bin/sh\ncat > /dev/null\nprintf 0\n' > "$WORK/zero"
printf '#!/bin/sh\ncat > /dev/null\nprintf "9\\n"\n' > "$WORK/newline"
## a compiler that always fails
mkdir -p "$WORK/bin"
printf '#!/bin/sh\necho "no compiler" >&2\nexit 7\n' > "$WORK/bin/gcc"
chmod +x "$WORK/zero" "$WORK/newline" "$WORK/bin/gcc"
## a source file that breaks the norm (a line of 90 columns)
mkdir -p "$WORK/norm/src"
printf '/*\n** bad.c\n*/\n\nint\t\tg = %090d;\n' 0 > "$WORK/norm/src/bad.c"

echo "== the verification tools refuse what is wrong"
must_fail "check_symbols.sh, missing binary" \
  ./test/check_symbols.sh "$WORK/missing"
must_fail "check_norm.py, a line of 90 columns" \
  sh -c "cd '$WORK/norm' && python3 '$ROOT/test/check_norm.py'"
must_fail "fuzz.py, a calculator that prints 0" \
  python3 ./test/fuzz.py "$WORK/zero" --cases 20
must_fail "fuzz_limbs.py, a calculator that prints 0" \
  python3 ./test/fuzz_limbs.py "$WORK/zero" 1 5
must_fail "fuzz_karatsuba.py, a calculator that prints 0" \
  python3 ./test/fuzz_karatsuba.py "$WORK/zero" 1 3
must_fail "fuzz_bz.py, a calculator that prints 0" \
  python3 ./test/fuzz_bz.py "$WORK/zero" 1 3
must_fail "test_calc.sh, a result followed by a newline" \
  env CALC="$WORK/newline" SUBJECT=2012 ./test/test_calc.sh
must_fail "coverage.sh, a compiler that fails" \
  env PATH="$WORK/bin:$PATH" ./test/coverage.sh
rm -rf "$ROOT/coverage"
echo
echo "$pass / $total tools fail when they must"
[ $pass -eq $total ]
