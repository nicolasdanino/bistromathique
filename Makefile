##
## Makefile for bistro
##
## Made by Nicolas Danino
##
## Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
## Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
##

NAME		=	calc
NAME_TEST	=	unit_tests

LIB		=	src/lib_output.c	\
			src/lib_str.c		\
			src/lib_math.c		\
			src/xlib.c		\
			src/pool.c		\
			src/recycler.c		\
			src/counter.c		\
			src/list.c		\
			src/binary_tree.c	\
			src/binary_tree_walk.c

BIG_INTEGER		=	src/big_integer.c		\
			src/big_integer_limbs.c		\
			src/big_integer_ops.c		\
			src/operator_addition.c	\
			src/operator_multiplication.c	\
			src/operator_division.c	\
			src/algo_schoolbook.c	\
			src/algo_karatsuba.c	\
			src/algo_toom3.c	\
			src/big_natural.c		\
			src/big_natural_ops.c	\
			src/algo_knuth.c	\
			src/algo_repeated_subtraction.c	\
			src/algo_burnikel_ziegler.c	\
			src/algo_short_quotient.c

EXPR		=	src/error.c		\
			src/status.c		\
			src/syntax.c		\
			src/token.c		\
			src/lexer.c		\
			src/parser.c		\
			src/parser_rules.c	\
			src/parser_check.c	\
			src/bistro.c		\
			src/bistro_eval.c	\
			src/bistro_stat.c	\
			src/subject.c		\
			src/parser_tree.c	\
			src/parser_rpn.c	\
			src/bistro_tree.c	\
			src/eval_stack.c	\
			src/bistro_modes.c	\
			src/bistro_run.c	\
			src/eval_expr.c

SRCS		=	$(LIB) $(BIG_INTEGER) $(EXPR)
MAIN		=	src/main.c

TEST_SRCS	=	test/unit.c				\
			test/test_big_integer.c				\
			test/tests_main.c			\
			test/tests_big_integer.c			\
			test/tests_lexer.c			\
			test/tests_parser.c			\
			test/tests_eval.c			\
			test/tests_pool.c			\
			test/tests_bases.c			\
			test/tests_faults.c			\
			test/tests_lib.c			\
			test/tests_death.c			\
			test/tests_edge.c

OBJS		=	$(SRCS:.c=.o)
MAIN_OBJ	=	$(MAIN:.c=.o)

CC		=	gcc
## -fno-tree-loop-distribute-patterns: gcc would turn loops into calls to
## memset or strlen; -fno-stack-protector: it would call __stack_chk_fail.
## The subjects allow only malloc, free, read and write
## (test/check_symbols.sh checks the binary).
CFLAGS		=	-W -Wall -Werror -Wstrict-prototypes -ansi -pedantic \
			-O2 -Iinclude -fno-tree-loop-distribute-patterns \
			-fno-stack-protector
## The same flags before any option is added: make test-big builds with
## them a second program, every option off, to check the first one
PLAIN_FLAGS	:=	$(CFLAGS)
TEST_FLAGS	=	-W -Wall -Werror -Wstrict-prototypes -std=c99 \
			-D_DEFAULT_SOURCE -O2 -Iinclude
RM		=	rm -f

## make SUBJECT=2017 or SUBJECT=42 : the arguments, messages and exit
## codes of those subjects (see include/subject.h); 2012 by default
SUBJECT		?=	2012
ifeq ($(SUBJECT),2017)
CFLAGS		+=	-DSUBJECT_2017
TEST_FLAGS	+=	-DSUBJECT_2017
endif
ifeq ($(SUBJECT),42)
CFLAGS		+=	-DSUBJECT_42
TEST_FLAGS	+=	-DSUBJECT_42
endif

## make NARROW=1 : limbs as small as with a 32-bit unsigned long (4
## decimal digits instead of 9), to test that case on a 64-bit machine
ifeq ($(NARROW),1)
CFLAGS		+=	-DLIMB_NARROW
TEST_FLAGS	+=	-DLIMB_NARROW
endif

## make TOKEN=copy : tokens copy their text (the older version)
ifeq ($(TOKEN),copy)
CFLAGS		+=	-DTOKEN_COPY
TEST_FLAGS	+=	-DTOKEN_COPY
endif

## make DEBUG=1 : error diagnostics on the error output, and the
## information gdb needs (-g); test/tools/gdb_numbers.py then shows the
## big numbers by their value
ifeq ($(DEBUG),1)
CFLAGS		+=	-DBISTRO_DEBUG -g
TEST_FLAGS	+=	-DBISTRO_DEBUG -g
endif

## By default, the numbers of the computation are recycled and the
## tokens, list nodes and tree nodes come from an exact-size pool.
## make re POOL=0 RECYCLE=0 goes back to one malloc per object.
POOL		?=	1
RECYCLE		?=	1

## make EVAL=tree or EVAL=rpn : the default evaluation (see
## include/bistro.h); EVAL=stream, the best measured, by default. All
## three are compiled in, and the tests run each of them.
EVAL		?=	stream
ifeq ($(EVAL),rpn)
CFLAGS		+=	-DBISTRO_EVAL_RPN
TEST_FLAGS	+=	-DBISTRO_EVAL_RPN
endif
ifeq ($(EVAL),stream)
CFLAGS		+=	-DBISTRO_EVAL_STREAM
TEST_FLAGS	+=	-DBISTRO_EVAL_STREAM
endif

## make KARATSUBA=0 : the schoolbook multiplication only (see
## include/big_integer_internal.h); Karatsuba above a size by default
KARATSUBA	?=	1
ifeq ($(KARATSUBA),1)
CFLAGS		+=	-DUSE_KARATSUBA
TEST_FLAGS	+=	-DUSE_KARATSUBA
endif

## make NATIVE=0 : no native computation of one-limb numbers; make
## INLINE=0 : no limb kept in the number's struct (include/big_integer_internal.h)
NATIVE		?=	1
INLINE		?=	1
## make TOOM=0 : no Toom-3, Karatsuba above its threshold
## (include/big_integer_internal.h)
TOOM		?=	1
ifeq ($(TOOM),1)
CFLAGS		+=	-DUSE_TOOM
TEST_FLAGS	+=	-DUSE_TOOM
endif
## make SUBDIV=0 : no division by repeated subtraction (for a quotient
## of a few units)
SUBDIV		?=	1
ifeq ($(SUBDIV),1)
CFLAGS		+=	-DUSE_SUBDIV
TEST_FLAGS	+=	-DUSE_SUBDIV
endif
## make LTO=0 : no link-time optimization. By default (-flto), the small
## functions called from another file, like big_natural_view_limb for
## every limb, are inlined where they are called: 1.5 times faster. The
## machine code is then produced at link time, which is why the link gets
## the compilation flags too (-fno-tree-loop-distribute-patterns above
## all: without it, GCC could bring back calls to memset).
LTO		?=	1
ifeq ($(LTO),1)
CFLAGS		+=	-flto
endif
## make DEFER=0 : the schoolbook multiplication divides by the limb base
## after every product (by rows), instead of deferring its carries (by
## columns, see algo_schoolbook.c)
DEFER		?=	1
ifeq ($(DEFER),1)
CFLAGS		+=	-DUSE_DEFERRED_CARRY
TEST_FLAGS	+=	-DUSE_DEFERRED_CARRY
endif
## make DISPATCH=table : the algorithm of a multiplication or of a
## division is chosen by walking the table of its algorithms, instead of
## the chain of if (the default); the same order of preference either way
DISPATCH	?=	if
ifeq ($(DISPATCH),table)
CFLAGS		+=	-DUSE_DISPATCH_TABLE
TEST_FLAGS	+=	-DUSE_DISPATCH_TABLE
endif

## make SHORTDIV=0 : no division with a short quotient (Knuth there)
## (include/big_integer_internal.h)
SHORTDIV	?=	1
ifeq ($(SHORTDIV),1)
CFLAGS		+=	-DUSE_SHORTDIV
TEST_FLAGS	+=	-DUSE_SHORTDIV
endif
## make BZ=0 : Knuth's long division only, no Burnikel-Ziegler
## (include/big_integer_internal.h)
BZ		?=	1
ifeq ($(BZ),1)
CFLAGS		+=	-DUSE_BZ
TEST_FLAGS	+=	-DUSE_BZ
endif
## make COMPACT=0 : numbers of one limb not kept as small values in the
## stack of EVAL=rpn and EVAL=stream (include/eval_stack.h)
COMPACT		?=	1
ifeq ($(COMPACT),1)
CFLAGS		+=	-DUSE_COMPACT
TEST_FLAGS	+=	-DUSE_COMPACT
endif

## make INPLACE=0 : in the evaluation stack, left + right and left - right
## always written into a new number, never into left itself
INPLACE		?=	1
ifeq ($(INPLACE),1)
CFLAGS		+=	-DUSE_IN_PLACE
TEST_FLAGS	+=	-DUSE_IN_PLACE
endif

ifeq ($(NATIVE),1)
CFLAGS		+=	-DUSE_NATIVE
TEST_FLAGS	+=	-DUSE_NATIVE
endif
ifeq ($(INLINE),1)
CFLAGS		+=	-DUSE_INLINE
TEST_FLAGS	+=	-DUSE_INLINE
endif

## make RECYCLE=0 : numbers are freed instead of recycled
ifeq ($(RECYCLE),1)
CFLAGS		+=	-DUSE_RECYCLER
TEST_FLAGS	+=	-DUSE_RECYCLER
endif

## make POOL=0 : tokens, list nodes and tree nodes allocated one by one
ifeq ($(POOL),1)
CFLAGS		+=	-DUSE_POOL
TEST_FLAGS	+=	-DUSE_POOL
endif

.SUFFIXES	:	.c .o
.PHONY		:	all clean fclean re test test-all test-big fuzz coverage bench \
			callers sanitize norm check-tools FORCE

all		:	$(NAME)

$(NAME)		:	$(OBJS) $(MAIN_OBJ)
			$(CC) $(CFLAGS) -o $(NAME) $(OBJS) $(MAIN_OBJ)

## Every object depends on the headers and on the flags of the build:
## changing an option (make EVAL=rpn) or a header rebuilds what needs it,
## instead of linking objects built another way. .build_flags keeps the
## flags of the last build, and is rewritten only when they change.
FLAGS_STAMP	=	.build_flags
HEADERS		=	$(wildcard include/*.h)

$(FLAGS_STAMP)	:	FORCE
			@echo '$(CFLAGS)' | cmp -s - $@ || echo '$(CFLAGS)' > $@

$(OBJS) $(MAIN_OBJ)	:	$(HEADERS) $(FLAGS_STAMP)

FORCE		:

## The unit tests are built from the sources with -DBISTRO_TEST, which
## lets them make any allocation fail (see xtest_fail_at in xlib.c)
test		:	$(NAME)
			$(CC) $(TEST_FLAGS) -DBISTRO_TEST -o $(NAME_TEST) \
			$(TEST_SRCS) $(SRCS)
			./$(NAME_TEST)
			SUBJECT=$(SUBJECT) ./test/test_calc.sh
			./test/check_symbols.sh ./$(NAME) $(DEBUG)
			python3 ./test/callers.py --check
			python3 ./test/check_norm.py

## Rewrites, in the comment of every function, the list of its callers
## (test/callers.py): make test fails while a list is out of date
callers		:
			python3 ./test/callers.py

## The whole test suite in every build option, one after the other
test-all	:
			$(MAKE) re test
			$(MAKE) re test DEBUG=1
			$(MAKE) re test POOL=0 RECYCLE=0 DEBUG=1
			$(MAKE) re test TOKEN=copy DEBUG=1
			$(MAKE) re test NARROW=1 DEBUG=1
			$(MAKE) re test KARATSUBA=0 DEBUG=1
			$(MAKE) re test DISPATCH=table DEBUG=1
			$(MAKE) re test BZ=0 DEBUG=1
			$(MAKE) re test TOOM=0 SHORTDIV=0 SUBDIV=0 DEBUG=1
			$(MAKE) re test NATIVE=0 INLINE=0 DEFER=0 DEBUG=1
			$(MAKE) re test COMPACT=0 INPLACE=0 EVAL=rpn DEBUG=1
			$(MAKE) re test EVAL=tree DEBUG=1
			$(MAKE) re test EVAL=rpn DEBUG=1
			$(MAKE) re test SUBJECT=2017 DEBUG=1
			$(MAKE) re test SUBJECT=42 DEBUG=1
			$(MAKE) re
			./test/check_tools.sh

## The very large numbers, up to 2 000 000 digits (about a minute):
## compared to Python, and to a second build with every option off
test-big	:	$(NAME)
			$(CC) $(PLAIN_FLAGS) -o $(NAME)_plain $(SRCS) $(MAIN)
			./test/test_big.py ./$(NAME) ./$(NAME)_plain
			$(RM) $(NAME)_plain

## The benchmark (test/bench.py), with the true peak memory
## (test/tools/memrun.c);
## other programs can be added: ./test/bench.py us=./calc them=../other
bench		:	$(NAME)
			./test/bench.py us=./$(NAME)

## Line and function coverage of the whole test suite (gcov)
coverage	:
			./test/coverage.sh

## Differential fuzzing against a Python reference (needs python3)
## make check-tools : every tool that accepts the code (check_symbols,
## check_norm, the fuzzers, test_calc.sh, coverage.sh) is given something
## wrong on purpose and must fail (test/check_tools.sh); make test-all
## runs it
check-tools	:
			./test/check_tools.sh

## make norm : checks the rules of the Epitech norm the project follows,
## on the program and on the tests (test/check_norm.py); make test runs
## it too, so that no deviation can come back unnoticed
norm		:
			python3 ./test/check_norm.py

## make sanitize : the unit tests, then the calculator on the four
## fuzzers, under AddressSanitizer and UndefinedBehaviorSanitizer, which
## stop at the first invalid memory access or undefined behavior, in the
## tests as much as in the program. check_symbols is left out: an
## instrumented binary calls the sanitizers' own functions.
SAN_FLAGS	=	-fsanitize=address,undefined -fno-sanitize-recover=all \
			-fno-omit-frame-pointer -g
sanitize	:
			$(MAKE) fclean
			$(CC) $(TEST_FLAGS) $(SAN_FLAGS) -DBISTRO_TEST \
			-o $(NAME_TEST) $(TEST_SRCS) $(SRCS)
			./$(NAME_TEST)
			$(CC) $(CFLAGS) $(SAN_FLAGS) -o $(NAME) $(SRCS) $(MAIN)
			./test/fuzz.py ./$(NAME) --cases 600
			./test/fuzz_limbs.py ./$(NAME) 2 300
			./test/fuzz_karatsuba.py ./$(NAME) 2 100
			./test/fuzz_bz.py ./$(NAME) 2 60
			$(MAKE) fclean

fuzz		:	$(NAME)
			./test/fuzz.py ./$(NAME) --cases 3000
			./test/fuzz_limbs.py ./$(NAME) 1 1500
			./test/fuzz_karatsuba.py ./$(NAME) 1 300
			./test/fuzz_bz.py ./$(NAME) 1 200

.c.o		:
			$(CC) $(CFLAGS) -c $< -o $(<:.c=.o)

clean		:
			$(RM) $(OBJS) $(MAIN_OBJ)

fclean		:	clean
			$(RM) $(NAME) $(NAME_TEST) $(FLAGS_STAMP)
			$(RM) -r coverage

re		:	fclean all
