# Bistromathique

An infinite-precision integer calculator in C. It reads an arithmetic
expression written in any base (2 to 248 symbols, chosen by the user) with
any set of operator symbols, and prints the exact result, however many
digits it has. It was originally an EPITECH first-year project (2009); this
is a complete rebuild done in 2026, from the same subject, with the same
constraints: plain C89, only `malloc`, `free`, `read` and `write` from the
C library, and the Epitech coding norm of the time.

```
$ printf '3+6*(2-1)' | ./calc 0123456789 '()+-*/%' 9
9
```

## At a glance

| | |
|---|---|
| **Speed** | 1 M × 1 M digits multiplied in 0.585 s; 2 M / 1 M digits divided in 1.542 s |
| **Against 5 public implementations** | the only one to finish every benchmark case, with exact results |
| **Tests** | 1,708 unit test runs and 922 end-to-end checks across 15 build configurations |
| **Coverage** | no line of `src/` left unexecuted |
| **Size** | 45 source files, 283 functions, plain C89, four libc calls |

## How it was built

I directed an AI coding agent (Claude, by Anthropic) through the design,
implementation, testing and audits of this project. I did not write the code
by hand. My role was the one of a technical lead: setting the goals and
constraints, choosing between designs, reviewing the results, deciding what
to fix after each audit, and asking for proof (tests, measurements) before
accepting a claim.

## Performance against other public implementations

The two charts show how the time grows with the size of the numbers; the
full table follows.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/bench-multiplication-dark.svg">
  <img src="docs/bench-multiplication-light.svg" alt="Line chart, log scale: multiplication time against operand size, from 1,000 to 1 million digits. This project stays under 0.6 s; the other implementations reach the 15 s limit by 100,000 digits." width="760">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/bench-division-dark.svg">
  <img src="docs/bench-division-light.svg" alt="Line chart, log scale: division time against divisor size. This project takes 0.004 s at 10,000 digits, where the fastest other exact implementation takes about 5 s." width="760">
</picture>

Times in seconds, lower is better. Each column is a public GitHub
implementation of the same Epitech subject, built with its own Makefile.

| Case (digits) | This project | A | B | C (2014) | C (2017) | D | E |
|---|---|---|---|---|---|---|---|
| Addition 10,000 + 10,000 | **0.003** | 0.010 | wrong | 0.008 | 0.003 | 0.287 | 0.004 |
| Addition 1 M + 1 M | **0.016** | 0.609 | wrong | 0.586 | 0.099 | wrong | 0.175 |
| Multiplication 1,000 × 1,000 | **0.002** | 0.355 | wrong | 0.015 | 0.015 | > 15 | 0.030 |
| Multiplication 10,000 × 10,000 | **0.003** | > 15 | wrong | 1.667 | 1.802 | not run | 3.472 |
| Multiplication 100,000 × 100,000 | **0.024** | not run | wrong | > 15 | > 15 | not run | > 15 |
| Multiplication 1 M × 1 M | **0.585** | not run | wrong | not run | not run | not run | not run |
| Division 2,000 / 1,000 | **0.002** | > 15 | wrong | 0.055 | 0.054 | > 15 | wrong |
| Division 20,000 / 10,000 | **0.004** | not run | wrong | 5.325 | 5.049 | not run | wrong |
| Division 2 M / 1 M | **1.542** | not run | wrong | not run | not run | not run | wrong |
| 100,000 terms `123+123+...` | **0.007** | 0.044 | wrong | 0.046 | 0.025 | wrong | > 15 |
| Base 16: multiplication 10,000 × 10,000 | **0.003** | > 15 | wrong | 1.796 | 1.824 | not run | 4.720 |

Columns A to E are five public repositories (C holds two versions, 2014 and
2017). They are not named here: the point is the comparison, not the
authors.

**Method.** Measured in September 2026, on one Linux x86-64 cloud machine,
all programs on the same inputs. The operands are random decimal numbers
drawn from a fixed seed. Each expression is given on standard input, with
its length in bytes as the size argument, base `0123456789` and operators
`()+-*/%`, as the subject defines. Each case is run once; the time is wall
clock, process start included, with a limit of 15 seconds. Every output is
compared byte for byte with Python's exact integers up to 100,000 digits; for
the 1-million-digit cases, with this project's output, which `make test-big`
checks against Python separately, up to 2 million digits.

- **wrong**: the program printed a result that differs from the exact one.
  B computes with machine integers, which overflow from about 19 digits; D
  reads its input with a single `read`, so inputs above 64 KB are cut; E's
  division is wrong at every size tried.
- **> 15**: stopped at the 15-second limit.
- **not run**: skipped, because the same operation already exceeded the limit
  at a smaller size.

This project was built with its default options (`-O2`, link-time
optimization). Only A and C gave exact results on every case they finished.

`make bench` runs this project's own benchmark (`test/bench.py`): about twenty
inputs with their peak memory. It can time any other program that takes the
same arguments: `./test/bench.py us=./calc them=../other/calc`.

## Data structures

The design idea I am most attached to: the number types follow the
mathematics. A signed integer (an element of Z) is a sign and a natural
number (an element of N), and a natural number is nothing more than an
address and a length over an array of limbs.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/number-in-memory-dark.svg">
  <img src="docs/number-in-memory-light.svg" alt="Diagram of one number in memory: a t_big_integer holds a sign, the limb base, a capacity and a t_big_natural, which is an address and a length over three limbs, most significant first. A view covers the two low limbs with another address and length, without a copy." width="760">
</picture>

- **`t_big_natural`**: a pointer to limbs and a count, most significant
  limb first. It can be written.
- **`t_big_natural_view_only`**: the same pair, read-only. An algorithm
  reads its operands through views and writes its result through a
  `t_big_natural`, so the compiler rejects a write into an operand.
- **A part of a number is another pair**: cutting a number in two, as
  Karatsuba, Toom-3 and Burnikel-Ziegler do at every level, is only an
  address and a length. No limb is copied.
- **`t_big_integer`**: the sign, the natural number, the limb base B and
  the capacity of the array. It is opaque outside the number module, which
  only exposes functions. A number that fits in one limb keeps it inside the
  struct (`own_limb`) and needs no array.

The layers above the numbers have one shape each, so adding an algorithm
does not touch the others:

```mermaid
classDiagram
    direction LR
    class t_operation {
        result
        left
        right
        operator
    }
    class t_operator {
        max_len()
        sign()
        write_limbs()
    }
    class t_algorithm {
        name
        enabled
        fits()
        need()
        run()
    }
    class t_task {
        limb_base
        left
        right
        result
        work
    }
    class t_big_integer {
        abs
        sign
        limb_base
        limb_capacity
        own_limb
        recycler_link
    }
    class t_big_natural {
        limbs
        limb_count
    }
    class t_big_natural_view_only {
        limbs, read-only
        limb_count
    }
    t_operation --> t_operator : which operator
    t_operation --> t_big_integer : operands and result
    t_operator ..> t_algorithm : picks the first that fits
    t_algorithm ..> t_task : runs on
    t_task *-- t_big_natural_view_only : left and right
    t_task *-- t_big_natural : result and work
    t_big_integer *-- t_big_natural : abs
```

- **`t_operator`** (addition, multiplication, division, modulo): three
  functions that give the maximal length of the result, its sign, and its
  limbs. Signs are settled here, so the algorithms only see natural numbers.
- **`t_algorithm`**: a name, a build switch, `fits` (does it suit these
  lengths), `need` (how many scratch limbs) and `run`. The operator
  reserves the scratch memory once; an algorithm of multiplication never
  allocates.
- **`t_task`**: what an algorithm reads and writes: two views, a result and
  a work area.

Memory follows the lifetime of the objects:

- **Pool** (`t_pool`): the tokens, their list nodes and the tree nodes all
  die together, so they are cut one after the other out of large blocks and
  freed at once.
- **Recycler** (`t_recycler`): a number that is no longer used is kept for
  the next request instead of being freed. The reserve costs no memory: the
  unused number's own `recycler_link` field holds the address of the next
  one, so storing or taking back a number is a single step.

## Parsing and evaluation

One parser, three ways to use what it finds. The parser reads the grammar

```
expr    := term   (additive term)*
term    := factor (multiplicative factor)*
factor  := unary factor | primary
primary := '(' expr ')' | number
```

without recursion: one loop and an explicit stack of waiting operators
(Dijkstra's shunting-yard). It announces each step in the order of Reverse
Polish Notation: `2+3*4` gives `2`, `3`, `4`, `*`, `+`. What happens at
each step is not the parser's business: it calls two actions, `on_number`
and `on_operator`, in the way yacc and bison call semantic actions.

```mermaid
flowchart LR
    X["expression text"] --> L["lexer"]
    L -- "list of tokens" --> P["parser<br/>one loop, one operator stack"]
    L -- "tokens on demand" --> P
    P -- "actions" --> T["build a tree,<br/>then walk it<br/>(EVAL=tree)"]
    P -- "actions" --> R["reorder the tokens in RPN,<br/>then evaluate on a stack<br/>(EVAL=rpn)"]
    P -- "actions" --> S["compute at once<br/>on a stack<br/>(EVAL=stream, default)"]
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/eval-three-ways-dark.svg">
  <img src="docs/eval-three-ways-light.svg" alt="Three ways to evaluate 2+3*4: a tree with + at the root and * below it; the tokens reordered as 2 3 4 * + and then evaluated on a stack; and the stream mode, which pushes 2, 3 and 4, replaces 3 and 4 with 12, then 2 and 12 with 14." width="760">
</picture>

All three are compiled in, and a build option chooses the default:

- **Tree** (`make EVAL=tree`): the tokens, then an abstract syntax tree,
  then its evaluation.
- **Reverse Polish Notation** (`make EVAL=rpn`): the list nodes of the
  tokens are moved into RPN order, with no new allocation, then evaluated
  on a stack.
- **Stream** (`make EVAL=stream`, the default): no token is kept. The
  lexer gives tokens on demand; a first pass checks the syntax alone, with
  two variables and no stack, and a second pass computes.

The three give the same result, and the tests run in each mode. Stream is
the default because it measured best:

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/eval-modes-dark.svg">
  <img src="docs/eval-modes-light.svg" alt="Bar charts for 1,000,000 terms: time is 0.030 s for stream, 0.082 s for RPN and 0.144 s for tree; peak memory is 17 MB, 97 MB and 181 MB." width="760">
</picture>

| Expression | Stream | RPN | Tree |
|---|---|---|---|
| 1,000,000 terms `123+123+...` (4.0 MB) | **0.030 s, 17 MB** | 0.082 s, 97 MB | 0.144 s, 181 MB |
| 200,000 times `(12*34-5)*(6+7)` (3.2 MB) | **0.043 s, 20 MB** | 0.119 s, 132 MB | 0.172 s, 186 MB |

Measured in December 2026 on a Linux x86-64 cloud machine: wall-clock time,
best of five runs, and peak resident memory.

A few details of the parser:

- **One table describes the operators** (`parser_rules.c`): the precedence
  of each and whether it can be unary. A unary operator binds tighter than
  any binary one, so `-2*3` is `(-2)*3`; only the parser can tell a unary
  minus from a binary one.
- **A run of identical parentheses is a single token**: `((((` waits on the
  stack as one entry that counts four levels.
- **The value stack holds small numbers directly**: a value that fits in
  one limb stays in the stack (16 bytes) instead of becoming a big number,
  and `huge + small` is written into the huge number in place.
- **Errors**: the first error is recorded with the token where it was
  found, and the stream mode's syntax pass reports the same errors at the
  same places as the full parser.

## Algorithms

How the program picks an algorithm:

```mermaid
flowchart LR
    M["a × b"] --> M1{"one limb each?"}
    M1 -- yes --> MN["native arithmetic"]
    M1 -- no --> M2{"very unequal lengths?"}
    M2 -- yes --> MB["block multiplication"]
    M2 -- no --> M3{"shorter operand"}
    M3 -- "under 32 limbs" --> MS["schoolbook"]
    M3 -- "32 to 191 limbs" --> MK["Karatsuba"]
    M3 -- "192 limbs or more" --> MT["Toom-3"]

    D["a / b"] --> D1{"quotient at most 4?"}
    D1 -- yes --> DR["repeated subtraction"]
    D1 -- no --> D2{"quotient much shorter than divisor?"}
    D2 -- yes --> DQ["short-quotient division"]
    D2 -- no --> D3{"long divisor and long quotient?"}
    D3 -- yes --> DB["Burnikel-Ziegler"]
    D3 -- no --> DK["Knuth Algorithm D"]
```

The diagram is a summary; the exact conditions are in the table of
algorithms in the source.

- **Limbs in base b^k**: a number is stored in limbs of k digits of the
  user's base (9 decimal digits per limb with a 64-bit `unsigned long`); k is
  computed at startup from the real type sizes, so no product can overflow.
- **Schoolbook multiplication with deferred carries**: the products of a
  column are summed and cut into limb and carry only when the sum could
  overflow, one division per column instead of one per product.
- **Karatsuba multiplication**: from 32 limbs, three half-size products
  instead of four.
- **Toom-3 multiplication**: from 192 limbs with balanced operands, five
  third-size products instead of nine.
- **Block multiplication**: unbalanced operands are cut into blocks the size
  of the shorter one.
- **Knuth's long division (Algorithm D)**: with normalization, for short
  divisors and as the fallback.
- **Burnikel-Ziegler recursive division**: for a long divisor and a long
  quotient, so that division benefits from fast multiplication.
- **Short-quotient division**: when the quotient is much shorter than the
  divisor, estimate it from the top limbs, then correct with one
  multiplication.
- **Division by repeated subtraction**: when the quotient is at most 4.
- **One-pass operator-precedence evaluation**: no recursion on the depth of
  the expression; a run of identical parentheses is a single token, so a
  million nested parentheses take a few milliseconds.
- **In-place addition**: `huge + small` only touches the limbs the carry
  reaches.
- **Native arithmetic** for one-limb operands, small values kept inside the
  number structure, and an arena allocator with a recycler of numbers.

Each algorithm has a build switch (for example `make TOOM=0` or `make BZ=0`),
so its effect can be measured, and the choice of algorithm is written once,
as a table of algorithms with their conditions.

## Quality

- **Tests**: 114 unit tests and 64 end-to-end checks of the program in the
  default build. `make test-all` runs them in 15 build configurations (the
  algorithm switches, the evaluation modes, the three subject versions):
  1,708 unit test runs and 922 end-to-end checks, all passing. `make
  test-big` adds 18 cases up to 2 million digits, checked against Python.
- **Differential fuzzers** (`make fuzz`): four fuzzers compare the program
  with Python on thousands of random expressions, bases and lengths.
- **Fault injection**: every memory allocation is made to fail once, in turn;
  the program must report the error and leak nothing.
- **Sanitizers**: `make sanitize` runs the unit tests and the fuzzers under
  AddressSanitizer and UndefinedBehaviorSanitizer.
- **Coverage**: `test/coverage.sh` measures line coverage; the union of its
  four build profiles leaves no line of `src/` unexecuted.
- **Meta-test of the verification tools**: `make check-tools` (also run by
  `make test-all`) gives each of the 8 checking tools a deliberate fault (a
  calculator that prints 0, a missing binary, a compiler that fails, an
  output with an extra newline) and requires each one to fail. A check that
  cannot fail proves nothing.
- **Norm and allowed functions**: `make norm` checks the coding norm on the
  program and on the tests; a symbol check confirms the binary calls only
  `malloc`, `free`, `read` and `write`.
- **Two external audits** (September 2026), each done by an AI reviewer
  that did not take part in the development, from the same written audit
  brief, on the full source:
  - **First audit, 69/100.** Found build options that did not do what they
    said (the 32-bit simulation was inactive, Toom-3 was bypassed when
    Karatsuba was off), fuzzers that always reported success, size
    computations that could overflow in the allocators, write errors that
    still exited with code 0, a buffer overflow in a test, and the norm
    deviation described below.
  - **Second audit, 80/100.** Concluded that the architecture is sound and
    does not need a rewrite. Found a freed pointer still being compared
    (undefined behavior, with no visible effect), a carry that could
    overflow on a true 32-bit build with the fast algorithms off,
    verification scripts that could pass falsely (a missing binary, a failed
    compilation, ignored exit codes), and an in-place addition that accepted
    numbers in different bases.

  The findings of both audits were fixed, with a test that fails on the old
  behavior wherever one could be written, except the accepted norm deviation
  and the second audit's longer-term suggestions (a run on real 32-bit
  hardware, a guided reading path for first-year students).

## Known limits and the norm deviation

- **Integers only**: `+`, `-`, `*`, `/`, `%` and parentheses. Division
  truncates toward zero and the remainder takes the sign of the dividend, as
  in C.
- **Slower than GMP on very large numbers**: multiplication stops at Toom-3
  and division at Burnikel-Ziegler (no FFT, no Newton iteration). Measured
  during development against the GNU multiple precision library: about 2.3
  times slower for a 1 M × 1 M multiplication and about 7 times slower for a
  2 M / 1 M division.
- **32-bit platforms** are simulated (`make NARROW=1`), never tested on real
  32-bit hardware.
- **Symbols are bytes**: the base and the operators are read byte by byte,
  with no UTF-8 decoding.
- **The whole expression is read into memory**, and its size must be given
  exactly, as the subject requires.
- **Epitech norm.** The code follows the Epitech norm of the time (25 lines
  and 4 parameters per function, 80 columns, no comment inside functions, one
  declaration per line, GNU indentation, and so on), checked by
  `test/check_norm.py`, with one deliberate deviation: **more than 5
  functions per file**. 27 of the 45 source files exceed that limit (up to 20
  functions in `algo_burnikel_ziegler.c`), 283 functions in all. 146 of them
  are `static`; splitting the files would force many of them to become
  public, widening internal interfaces to satisfy a layout rule. Each file
  keeps one module or one algorithm whole. The second audit agreed that the
  split is not a priority.

## Build and run

**Linux.** A C compiler (`gcc`), `make`, and for the tests Python 3 and
`bash`.

```
make                      # builds ./calc
printf '101*11' | ./calc 01 '()+-*/%' 6        # base 2: prints 1111
make test                 # unit tests, end-to-end checks, norm, symbols
make test-all             # the same in 15 configurations, then check-tools
make test-big             # up to 2 million digits, against Python
make fuzz                 # differential fuzzers
make sanitize             # tests and fuzzers under ASan and UBSan
make bench                # benchmark
```

The arguments are `base operators size`: the symbols of the base (from the
digit 0 up), the seven operator symbols in the order `()+-*/%`, and the
length of the expression in bytes, which is read on standard input. `make
SUBJECT=2017` and `make SUBJECT=42` build the argument layout, messages and
exit codes of those later versions of the subject.

**Windows.** Not supported natively: the program and its tests use POSIX
calls (`read`, `write`, `fork`, `waitpid`). Use WSL 2 with a Linux
distribution such as Ubuntu, install `gcc`, `make` and `python3`, and run the
commands above. A native build with MinGW or MSVC has not been tried.

## License

MIT, see `LICENSE`.
