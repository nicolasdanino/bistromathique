#!/bin/sh
##
## The subjects allow four functions of the C library: malloc, free, read
## and write. The compiler may still call others on its own (a zeroing
## loop becomes memset, a length loop strlen, the stack protector adds
## __stack_chk_fail), so the binary itself is checked, not the sources:
## every symbol it needs from outside must be one of the four, or part of
## the C runtime that starts and ends any program. A debug build may also
## call __assert_fail (the assertions of assert.h).
##
## usage: ./test/check_symbols.sh ./calc [DEBUG]

ALLOWED="malloc free read write __libc_start_main __cxa_finalize \
_ITM_deregisterTMCloneTable _ITM_registerTMCloneTable __gmon_start__"
if [ "$2" = "1" ]; then
    ALLOWED="$ALLOWED __assert_fail"
fi
## nm must succeed: on a missing or invalid file, an empty list of
## symbols would otherwise pass for a conforming program
if [ ! -f "$1" ] || ! UNDEFINED=$(nm -u "$1" 2> /dev/null); then
    echo "check_symbols: cannot read the symbols of $1"
    exit 1
fi
BAD=""
for sym in $(echo "$UNDEFINED" | awk '{print $2}' | sed 's/@.*//'); do
    case " $ALLOWED " in
        *" $sym "*) ;;
        *) BAD="$BAD $sym" ;;
    esac
done
if [ -n "$BAD" ]; then
    echo "check_symbols: $1 calls functions outside the subject:$BAD"
    exit 1
fi
echo "check_symbols: $1 only calls malloc, free, read and write"
