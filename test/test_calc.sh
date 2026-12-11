#!/bin/bash
##
## test_calc.sh for bistro
##
## The examples of the subject, given to ./calc exactly as in the subject.
## SUBJECT (2012, 2017 or 42, as given to make) tells which subject ./calc
## was built for: its arguments, messages and exit codes.
##

CALC="${CALC:-$(dirname "$0")/../calc}"
SUBJECT="${SUBJECT:-2012}"
OPS='()+-*/%'
pass=0
total=0
skipped=0
OUT=$(mktemp)
ERR=$(mktemp)
RAW=$(mktemp)
trap 'rm -f "$OUT" "$ERR" "$RAW"' EXIT
## Runs the calculator with the arguments of the compiled subject: its
## output in $OUT, its error output in $ERR (the [debug] and [stat] lines
## of a DEBUG build left out), and its own exit code returned; 99 when the
## subject has no such arguments (42 has fixed operators).
calc()
{
  if [ "$SUBJECT" == 42 ] && [ "$2" != "$OPS" ]; then
    return 99
  elif [ "$SUBJECT" == 42 ]; then
    "$CALC" "$1" "$3" > "$OUT" 2> "$RAW"
  else
    "$CALC" "$1" "$2" "$3" > "$OUT" 2> "$RAW"
  fi
  code=$?
  LC_ALL=C sed '/^\[\(debug\|stat\)\]/d' "$RAW" > "$ERR"
  return $code
}

## Whether the last run printed exactly the bytes expected, on the right
## output, with the right exit code: a result on the standard output with
## the code 0; in 2017, "syntax error" on the error output with the code
## 84. Nothing may be added, not even a newline.
exact()
{
  want_out="$1"
  want_err=""
  want_code=0
  if [ "$SUBJECT" == 2017 ] && [ "$1" == "syntax error" ]; then
    want_out=""
    want_err="$1"
    want_code=84
  fi
  printf '%s' "$want_out" | cmp -s - "$OUT" \
    && printf '%s' "$want_err" | cmp -s - "$ERR" && [ "$2" -eq $want_code ]
}

check()
{
  printf '%s' "$1" | calc "$2" "$3" ${#1}
  code=$?
  [ $code -eq 99 ] && skipped=$((skipped + 1)) && return
  total=$((total + 1))
  if exact "$4" $code; then
    pass=$((pass + 1))
    printf '  ok     %s\n' "$1"
  else
    printf '  FAIL   %s: got "%s" / "%s" [%d], expected "%s"\n' "$1" \
      "$(cat "$OUT")" "$(cat "$ERR")" $code "$4"
  fi
}

echo "== ./calc, the subject's examples"
check "3+6" 0123456789 "$OPS" "9"
check "3v6" 0123456789 "{}vwxyz" "9"
check "--++-6(12)" 0123456789 "$OPS" "syntax error"
check "--++-6*12" 0123456789 "$OPS" "-72"
check "-(12-(4*32))" 0123456789 "$OPS" "116"
check "-(12-(4*32)" 0123456789 "$OPS" "syntax error"
check "-(&!-(;*!@))" "~^@!;i &[]" "$OPS" "ii"
check "-(12*(13+15/5*(6/(12+14%(30%5+(10*25)-46)+16)-20)/43)*20)*(-(12-98*42)*(16+63-50/3))" 0123456789 "$OPS" "-744629760"
check "3/4*4" 0123456789 "$OPS" "0"

echo "== ./calc, other bases and operators"
check "101*11" 01 "$OPS" "1111"
check "ff+1" 0123456789abcdef "$OPS" "100"
check "3w6" 0123456789 "{}vwxyz" "w3"
check "b2c4d" abcdefghij 0123456 "h"
check "0b3d1" abcdefghij 0123456 "3c"

echo "== ./calc, edge cases"
check "3(4*5)" 0123456789 "$OPS" "syntax error"
check "(3" 0123456789 "$OPS" "syntax error"
check "3)" 0123456789 "$OPS" "syntax error"
check "()" 0123456789 "$OPS" "syntax error"
check "3++4" 0123456789 "$OPS" "7"
check "3--4" 0123456789 "$OPS" "7"
check "3**4" 0123456789 "$OPS" "syntax error"
check "-1%2" 0123456789 "$OPS" "-1"
check "7%-2" 0123456789 "$OPS" "1"
check "-0" 0123456789 "$OPS" "0"
check "5/(3-3)" 0123456789 "$OPS" "syntax error"
check "b0c1" abcdefghij 0123456 "syntax error"
check "3-" "+-*/" 0123456 "3-"
# A symbol is a byte: E0 8F B1 are three symbols, and '*' is the sixth
# operator here, the division (found by fuzz.py). C3 A9, which reads "é"
# in UTF-8, is a base of two symbols like any other.
check "2*3" 0123456789 $'(\xe0\x8f\xb1\x17*i' "0"
check $'\xe2\xe2+\xe1' $'\xe0\xe1\xe2' "$OPS" $'\xe1\xe0\xe0'
check $'\xa9+\xa9' $'\xc3\xa9' "$OPS" $'\xa9\xc3'
echo
check_error()
{
  total=$((total + 1))
  printf '%s' "$1" | "$CALC" "${@:4}" > "$OUT" 2> "$RAW"
  code=$?
  LC_ALL=C sed '/^\[\(debug\|stat\)\]/d' "$RAW" > "$ERR"
  ## the message on one output only, the other one empty: never both
  got_out=$(cat "$OUT")
  got_err=$(cat "$ERR")
  got="$got_out$got_err"
  [ -n "$got_out" ] && [ -n "$got_err" ] && got="(both outputs) $got"
  if [ "$got" == "$2" ] && [ $code -eq $3 ]; then
    pass=$((pass + 1))
    printf '  ok     %-30s [%d]\n' "${4:-(no argument)} ${5} ${6}" $code
  else
    printf '  FAIL   %s: got "%s" [%d], expected "%s" [%d]\n' \
      "${*:4}" "$got" $code "$2" $3
  fi
}
if [ "$SUBJECT" == 2012 ]; then
echo "== ./calc, errors (standard output and exit code)"
USAGE='Usage : ./calc base ops"()+-*/%" exp_len'
check_error "3+6" "$USAGE" 1
check_error "3+6" "Bad base" 1 "0" "$OPS" 3
check_error "3+6" "Bad base" 1 "0012345678" "$OPS" 3
check_error "3+6" "Bad ops" 5 0123456789 "()+-*/" 3
check_error "3+6" "Bad ops" 5 "0123456789+" "$OPS" 3
check_error "3+6" "Bad expr len" 2 0123456789 "$OPS" 0
check_error "3+6" "Bad expr len" 2 0123456789 "$OPS" abc
check_error "3+6" "could not read" 4 0123456789 "$OPS" 10
check_error "3+6" "Bad expr len" 2 0123456789 "$OPS" 18446744073709551619
check_error "3+6" "could not alloc" 3 0123456789 "$OPS" 18446744073709551615
check_error "3/0" "syntax error" 0 0123456789 "$OPS" 3
check_error "3 6" "syntax error" 0 0123456789 "$OPS" 3
# a symbol is a byte: "é" and "è" share the byte C3, so this base has a
# duplicate (while C3 A9 alone is a valid base of two symbols)
check_error "3+6" "Bad base" 1 $'\xc3\xa9\xc3\xa8' "$OPS" 3
echo

# The argument checks of the 2017 moulinette (tests/moulinette_pdf.sh of
# the Bistro-matic 2017 project), of the Moulinette_Bistromatic project
# (a base digit among the operators) and of the Moy project's tests. The 2017
# moulinette expects "syntax error" for all of them; this project follows
# the 2012 subject, whose main.c tells them apart (Bad base, Bad ops, Bad
# expr len, and their exit codes). Moy's tests refuse the base
# "0123456789a", which the subject accepts: any distinct symbols.
echo "== ./calc, argument checks from other projects (2012 messages)"
check_error "3+6" "Bad ops" 5 0123456789 "()+-*%" 3
check_error "3+6" "Bad ops" 5 0123456789 "()+-*/%{}" 3
check_error "3+6" "Bad ops" 5 "012345+789" "$OPS" 3
check_error "3+6" "Bad base" 1 0113456789 "$OPS" 3
check_error "3+6" "Bad ops" 5 0123456789 "()+-//%" 3
check_error "" "Bad expr len" 2 0123456789 "$OPS" 0
check_error "3+6" "9" 0 0123456789a "$OPS" 3
check_error "3+6" "Bad base" 1 9123456789 "$OPS" 3
check_error "3+6" "Bad ops" 5 0123456789 "()+-*/%a" 3
check_error "3+6" "Bad ops" 5 0123456789 "()++*/%" 3
check_error "3+6" "Bad ops" 5 "012345*789" "$OPS" 3
check_error "3+6" "Bad expr len" 2 0123456789 "$OPS" adzjq15
check_error "3*4" "Bad ops" 5 0123456789 "()2-*/%" 3
echo

fi

# 2017: every error on the error output with the code 84: "syntax error"
# for the arguments and the expression, "error" when memory or the input
# fails; ./calc -h prints the usage, with the code 0.
USAGE_2017=$'USAGE\n./calc base operators size_read\n\nDESCRIPTION
- base: all the symbols of the base
- operators: the symbols for the parentheses and the 5 operators
- size_read: number of characters to be read'
if [ "$SUBJECT" == 2017 ]; then
echo "== ./calc, the 2017 errors (error output, exit code 84)"
check_error "" "$USAGE_2017" 0 -h
check_error "3+6" "$USAGE_2017" 84
check_error "3+6" "syntax error" 84 "0" "$OPS" 3
check_error "3+6" "syntax error" 84 0113456789 "$OPS" 3
check_error "3+6" "syntax error" 84 0123456789 "()+-*/" 3
check_error "3*4" "syntax error" 84 0123456789 "()2-*/%" 3
check_error "3+6" "syntax error" 84 0123456789 "$OPS" 0
check_error "3+6" "syntax error" 84 0123456789 "$OPS" abc
check_error "3+6" "error" 84 0123456789 "$OPS" 10
check_error "3+6" "error" 84 0123456789 "$OPS" 18446744073709551615
check_error "3/0" "syntax error" 84 0123456789 "$OPS" 3
check_error "3**4" "syntax error" 84 0123456789 "$OPS" 4
check_error "3+6" "9" 0 0123456789 "$OPS" 3
echo
fi

# 42: ./calc base input_size, the operators fixed to "()+-*/%"; the
# messages of 2012, the usage on the error output ("echo | ./calc"
# prints nothing in the subject).
if [ "$SUBJECT" == 42 ]; then
echo "== ./calc, the 42 arguments (base and size only)"
check_error "" "Usage : ./calc base input_size" 1
check_error "3+6" "Usage : ./calc base input_size" 1 0123456789 "$OPS" 3
check_error "3+6" "9" 0 0123456789 3
check_error "3v6" "syntax error" 0 0123456789 3
check_error "3+6" "Bad base" 1 "0" 3
check_error "3+6" "Bad ops" 5 "012345+789" 3
check_error "3+6" "Bad expr len" 2 0123456789 0
check_error "3+6" "could not read" 4 0123456789 10
echo
fi

# The examples of the 2013, 2017 and 42 subjects, typed exactly as in
# them: echo adds a newline, and the size may stop before the end.
# 2013 (and 42, which copies it): "~^@\!;i &[]" in double quotes keeps
# the backslash in bash, an 11-symbol base, and the result is 1966 =
# "^;@&" (checked with Python; the other projects agree). In tcsh,
# Epitech's shell then, the backslash goes away: 66, two spaces in that
# base, the very computation of the 2017 example ("ee" = 66). The "^^"
# printed in the 2013 subject matches neither reading.
check_size()
{
  printf '%s\n' "$1" | calc "$2" "$3" "$4"
  code=$?
  [ $code -eq 99 ] && skipped=$((skipped + 1)) && return
  total=$((total + 1))
  if exact "$5" $code; then
    pass=$((pass + 1))
    printf '  ok     %s (size %s)\n' "$1" "$4"
  else
    printf '  FAIL   %s (size %s): got "%s" / "%s" [%d], expected "%s"\n' \
      "$1" "$4" "$(cat "$OUT")" "$(cat "$ERR")" $code "$5"
  fi
}
echo "== ./calc, the examples of the 2013, 2017 and 42 subjects"
check_size "-( @-(;*\!@))" "~^@\!;i &[]" "$OPS" 13 "^;@&"
check_size "-( @-(;*!@))" "~^@!;i &[]" "$OPS" 12 "  "
check_size "3/4*4" 0123456789 "$OPS" 5 "0"
check_size "----++-6(12)" 0123456789 "$OPS" 10 "syntax error"
check_size "----++-6*12" 0123456789 "$OPS" 11 "-72"
check_size "-(e@-(;*!@))" "0A@!;ie& ]" "$OPS" 12 "ee"
echo

# The "stack break" of the Poirier 2017 tester: "1+(" two million times,
# then "1+1" and the closing parentheses (8 MB). No recursion anywhere,
# so the depth only costs memory.
echo "== ./calc, the Poirier 2017 stack break (8 MB, 2 000 000 levels)"
BIG=$(mktemp)
awk 'BEGIN { for (i = 0; i < 2000000; ++i) printf "1+("; printf "1+1";
             for (i = 0; i < 2000000; ++i) printf ")" }' > "$BIG"
total=$((total + 1))
calc 0123456789 "$OPS" $(wc -c < "$BIG") < "$BIG"
code=$?
got=$(cat "$OUT")
if exact "2000002" $code; then
  pass=$((pass + 1))
  printf '  ok     "1+(" x 2 000 000 = 2000002\n'
else
  printf '  FAIL   stack break: got "%.20s", expected "2000002"\n' "$got"
fi
rm -f "$BIG"

## a result that cannot be written (a full disk) is an error, never a
## silent success with the exit code 0 (audit B10)
if [ -w /dev/full ]; then
  total=$((total + 1))
  if [ "$SUBJECT" == 42 ]; then
    printf '1+1' | "$CALC" 0123456789 3 > /dev/full 2> /dev/null
  else
    printf '1+1' | "$CALC" 0123456789 "$OPS" 3 > /dev/full 2> /dev/null
  fi
  if [ $? -ne 0 ]; then
    pass=$((pass + 1))
    printf '  ok     %s\n' "1+1 into /dev/full: an error"
  else
    printf '  FAIL   %s\n' "1+1 into /dev/full: exit code 0"
  fi
fi
echo
[ $skipped -gt 0 ] && echo "$skipped checks skipped: 42 has fixed operators"
echo "$pass / $total checks passed"
[ $pass -eq $total ]
