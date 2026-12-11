#!/bin/bash
##
## coverage.sh for bistro
##
## make coverage: builds the unit tests and ./calc with gcov, in the
## default configuration plus the debug code, runs the unit tests, the
## subject's examples and the fuzzer (if python3 is there), then prints
## the lines covered, file by file, and every function not fully run.
## Two configurations are measured: some lines only exist, or can only
## fail, without the pool (which reserves everything in advance).
##

cd "$(dirname "$0")/.." || exit 1
ROOT=$(pwd)
FAILED=0
for tool in gcc gcov awk; do
  command -v "$tool" > /dev/null || { echo "coverage.sh needs $tool"; exit 1; }
done
SRCS=$(grep -oE 'src/[a-z_/0-9]+\.c' Makefile | grep -v main.c)
TESTS=$(ls test/*.c)

## coverage DIR LABEL FLAGS: builds, runs everything, prints the report
coverage()
{
  local dir="$ROOT/coverage/$1"
  local flags="-std=c99 -D_DEFAULT_SOURCE -O0 --coverage -Iinclude \
-DBISTRO_DEBUG -DBISTRO_TEST $3"
  local total=0 covered=0 f objs report pct n

  echo "== $2"
  rm -rf "$dir" && mkdir -p "$dir"
  for f in $SRCS src/main.c; do
    gcc $flags -c "$f" -o "$dir/$(basename "${f%.c}").o" \
      || { echo "  FAILED: compilation"; FAILED=1; return 1; }
  done
  objs=$(for f in $SRCS; do echo "$dir/$(basename "${f%.c}").o"; done)
  gcc $flags -o "$dir/unit_tests" $TESTS $objs \
      || { echo "  FAILED: compilation"; FAILED=1; return 1; }
  gcc --coverage -o "$dir/calc" $objs "$dir/main.o" \
      || { echo "  FAILED: compilation"; FAILED=1; return 1; }
  ## a coverage is only worth something if the tests passed: their
  ## outputs are kept, and a failure is reported and fails the script
  "$dir/unit_tests" > "$dir/unit_tests.log" 2>&1 \
    || { echo "  FAILED: unit tests (see $dir/unit_tests.log)"; FAILED=1; }
  CALC="$dir/calc" SUBJECT="${4:-2012}" ./test/test_calc.sh \
    > "$dir/test_calc.log" 2>&1 \
    || { echo "  FAILED: test_calc.sh (see $dir/test_calc.log)"; FAILED=1; }
  ## fuzz.py checks the messages of the 2012 subject only
  if [ -z "$4" ] && command -v python3 > /dev/null; then
    ./test/fuzz.py "$dir/calc" --cases 500 > "$dir/fuzz.log" 2>&1 \
      || { echo "  FAILED: fuzz.py (see $dir/fuzz.log)"; FAILED=1; }
  fi
  for f in $SRCS src/main.c; do
    report=$(gcov -n -f -o "$dir" "$f" 2>/dev/null | awk '
      /^Function/ { fn = $2; gsub("\047", "", fn); next }
      /^File/ { fn = ""; file = 1; next }
      /^Lines executed/ {
        split($2, a, ":"); pct = a[2]; sub("%", "", pct);
        if (fn != "") { if (pct + 0 < 100) printf "\t\t%s (%s %%)\n", fn, pct }
        else if (file) { printf "TOTAL %s %s\n", pct, $4; file = 0 }
        fn = "" }')
    pct=$(echo "$report" | sed -n 's/^TOTAL \([0-9.]*\) .*/\1/p')
    n=$(echo "$report" | sed -n 's/^TOTAL [0-9.]* \([0-9]*\)/\1/p')
    [ -z "$n" ] && continue
    total=$((total + n))
    covered=$(awk -v c="$covered" -v p="$pct" -v n="$n" \
      'BEGIN { printf "%.4f", c + p * n / 100 }')
    if [ "$pct" != "100.00" ]; then
      printf '  %6s %%  %s\n' "$pct" "$f"
      echo "$report" | grep -v "^TOTAL"
    fi
  done
  ## no line measured (gcov missing or failing) is a failure, not 0 %
  if [ "$total" -eq 0 ]; then
    echo "  FAILED: no line measured"
    FAILED=1
    return 1
  fi
  printf '  %.1f %% of %d lines covered (files at 100 %% not listed)\n\n' \
    "$(awk -v c="$covered" -v t="$total" 'BEGIN { print 100 * c / t }')" \
    "$total"
}

coverage default "default: every option (pool to Burnikel-Ziegler)" \
  "-DBISTRO_EVAL_STREAM -DUSE_POOL -DUSE_RECYCLER -DUSE_KARATSUBA -DUSE_NATIVE -DUSE_INLINE -DUSE_COMPACT -DUSE_BZ -DUSE_TOOM -DUSE_SHORTDIV -DUSE_SUBDIV -DUSE_DEFERRED_CARRY -DUSE_IN_PLACE"
coverage nopool "no option at all; copied tokens" \
  "-DTOKEN_COPY"
coverage subject2017 "the 2017 subject: errors on the error output, -h" \
  "-DBISTRO_EVAL_STREAM -DUSE_POOL -DUSE_RECYCLER -DUSE_KARATSUBA -DUSE_NATIVE -DUSE_INLINE -DUSE_COMPACT -DUSE_BZ -DUSE_TOOM -DUSE_SHORTDIV -DUSE_SUBDIV -DUSE_DEFERRED_CARRY -DUSE_IN_PLACE -DUSE_DISPATCH_TABLE -DSUBJECT_2017" 2017
coverage subject42 "the 42 subject: base and size only; pool and copied tokens" \
  "-DBISTRO_EVAL_STREAM -DUSE_POOL -DUSE_RECYCLER -DUSE_NATIVE -DUSE_INLINE -DUSE_COMPACT -DUSE_BZ -DUSE_TOOM -DUSE_SHORTDIV -DUSE_SUBDIV -DUSE_DEFERRED_CARRY -DUSE_IN_PLACE -DTOKEN_COPY -DSUBJECT_42" 42
exit $FAILED
