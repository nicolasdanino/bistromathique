/*
** big_integer_internal.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_BIG_INTEGER_INTERNAL_H_
# define	BISTRO_BIG_INTEGER_INTERNAL_H_

# include	<limits.h>
# include	"big_integer.h"
# include	"counter.h"

/*
** The largest value of the type the products are computed in. make
** NARROW=1 lowers it to 32 bits, to check on a 64-bit machine the
** smaller limbs a 32-bit unsigned long would give (4 decimal digits).
*/
# ifdef		LIMB_NARROW
#  define	LIMB_MAX_WIDE	4294967295UL
# else
#  define	LIMB_MAX_WIDE	ULONG_MAX
# endif

/*
** INTERNAL API of the number module: reserved for the files number*.c and
** operator_*.c (and for the unit tests).
*/

/*
** A LIMB holds several digits of the user's base at once: k digits of a
** base of b symbols make one limb, a number from 0 to b^k - 1. The
** computations work on limbs, like the schoolbook does on digits, in
** the "limb base" B = b^k: with 9 decimal digits per limb, a
** multiplication makes 81 times fewer products.
**
** k is the largest number such that B = b^k satisfies two limits, which
** big_integer_choose_limb_base checks against the real sizes of the types
** (C89 only
** promises 32 bits for an unsigned long, often 64 in practice):
** - B fits in a t_limb (an unsigned int);
** - B * B fits in an unsigned long: the worst step of a multiplication,
**   limb * limb + limb + carry, is at most B * B - 1.
** For example, with a 64-bit unsigned long: 9 digits per limb in base
** 10, 7 in base 16, 31 in base 2, 4 in base 200.
**
** Since B is a power of the user's base, reading and writing a number
** only group or split its digits k by k: no base conversion.
*/
/* t_limb and t_sign: see big_integer.h */

typedef struct	s_big_natural_view_only
{
  const t_limb	*limbs;
  size_t	limb_count;
}		t_big_natural_view_only;

typedef struct	s_big_natural
{
  t_limb	*limbs;
  size_t	limb_count;
}		t_big_natural;

/*
** A big integer, an element of Z: a sign and an absolute value.
** abs           : the absolute value, a natural number: its limbs, MOST
**                 SIGNIFICANT FIRST, and their number
** limb_capacity : the number of limbs allocated (a recycled number keeps
**                 its array: big_integer_init_zeros only reallocates it
**                 if it is too small)
** sign          : POSITIVE or NEGATIVE (zero is always POSITIVE)
** own_limb      : make INLINE=1: the limb of a number that holds in one,
**                 in the struct itself, next to sign where padding would
**                 be. Such a number has abs.limbs == &own_limb and needs
**                 no array of its own; it gets one when it grows. Beware
**                 of struct copies (big_integer_subtract): the copy's
**                 limbs still point to the original's own limb.
** limb_base     : B = b^k, the base the limbs are digits of: they mean
**                 nothing without it, and every carry needs it. k, the
**                 number of digits of the user's base in one limb, is not
**                 kept here: it only serves to read and write the number
**                 as text, which is the notation's business (t_notation).
** recycler_link : reserved for a recycler, which stores there the
**                 address of the next number when this one is no longer
**                 used.
** To read or write a limb by its position from the units (pos = 0), go
** through big_integer_get_limb and big_integer_set_limb.
*/
struct		s_big_integer
{
  t_big_natural	abs;
  size_t	limb_capacity;
  t_sign	sign;
  t_limb	own_limb;
  unsigned long	limb_base;
  void		*recycler_link;
};

/*
** An operation: an operator, two operands (left, right) and the number
** to write the result into. It is the future node of the
** Bistromathique's tree.
*/
typedef struct s_operation	t_operation;

/*
** An operator, described by three functions:
** max_len     : the maximal number of limbs of the result
** sign        : the sign of the result
** write_limbs : writes the limbs into a result already set to zero,
**               and returns FALSE if an allocation fails
*/
typedef struct	s_operator
{
  size_t	(*max_len)(const t_operation *op);
  t_sign	(*sign)(const t_operation *op);
  t_bool	(*write_limbs)(const t_operation *op);
}		t_operator;

struct		s_operation
{
  t_big_integer			*result;
  const t_big_integer		*left;
  const t_big_integer		*right;
  const t_operator	*operator;
};

extern const t_operator	g_operator_addition;
extern const t_operator	g_operator_multiplication;
extern const t_operator	g_operator_division;
extern const t_operator	g_operator_modulo;

t_bool		big_integer_divide_into(const t_big_integer *dividend,
					const t_big_integer *divisor,
					t_big_integer *quotient,
					t_big_integer *remainder);

/*
** A division task: the operands, and where the results go (either of
** them may be NULL when it is not wanted; otherwise it is already set to
** zero).
*/
typedef struct	s_division_task
{
  const t_big_integer	*dividend;
  const t_big_integer	*divisor;
  t_big_integer		*quotient;
  t_big_integer		*remainder;
}		t_division_task;

/*
** An algorithm of division, as its operator sees it: the same shape as
** t_algorithm (name, enabled, fits, run), with two differences. fits reads
** the task, not two lengths: the division by repeated subtraction looks at
** the top limbs. And there is no need: each division reserves its own
** memory, so run can fail, and answers FALSE then.
**
** THE ALGORITHMS OF DIVISION, in their order of preference:
** g_algo_repeated_subtraction : a quotient of a few units
** g_algo_short_quotient       : a quotient much shorter than the divisor
** g_algo_burnikel_ziegler     : a long divisor and a long quotient
** g_algo_knuth                : everything else
** make DISPATCH=if or table chooses the way to walk them, as for the
** multiplication.
*/
typedef struct	s_division_algorithm
{
  const char	*name;
  t_bool	enabled;
  t_bool	(*fits)(const t_division_task *task);
  t_bool	(*run)(const t_division_task *task);
}		t_division_algorithm;

extern const t_division_algorithm	g_algo_repeated_subtraction;
extern const t_division_algorithm	g_algo_short_quotient;
extern const t_division_algorithm	g_algo_burnikel_ziegler;
extern const t_division_algorithm	g_algo_knuth;
const t_division_algorithm	*big_integer_divide_choose(const t_division_task
							    *task);
t_bool		algo_knuth_divide(const t_big_integer *dividend,
				  const t_big_integer *divisor,
				  t_big_integer *quotient,
				  t_big_integer *remainder);


/*
** make NATIVE=1 (the default): when both operands hold in one limb, the
** operation is done at once in an unsigned long (big_integer_ops.c) instead of
** the general loops over the limbs. make INLINE=1 (the default): a new
** number keeps its only limb in its struct (see own_limb above).
*/
# ifdef		USE_NATIVE
#  define	ALGO_NATIVE_ENABLED	1
# else
#  define	ALGO_NATIVE_ENABLED	0
# endif
# ifdef		USE_INLINE
#  define	BIG_INTEGER_INLINE_ENABLED	1
# else
#  define	BIG_INTEGER_INLINE_ENABLED	0
# endif

/*
** MULTIPLICATION (operator_multiplication.c, algo_karatsuba.c)
** Both algorithms work on pieces of limb arrays, most significant limb
** first like a number: a t_big_natural_view_only is read (an operand, or a
** part of it),
** a t_big_natural is written (the result, or a part of it). The limb at
** position pos (from the units) of a piece of len limbs is
** limbs[len - 1 - pos]: cutting a number in two is only an address.
**
** make KARATSUBA=1 (the default): when both operands have at least
** ALGO_KARATSUBA_LIMBS limbs, Karatsuba's algorithm (3 multiplications
** of halves instead of 4), recursively; below, the schoolbook one.
** The recursion only depends on the size of the numbers, halved at
** each level: about 12 levels for a million digits. make KARATSUBA=0:
** the schoolbook multiplication only.
*/
# ifdef		USE_KARATSUBA
#  define	ALGO_KARATSUBA_ENABLED	1
# else
#  define	ALGO_KARATSUBA_ENABLED	0
# endif
# ifndef	ALGO_KARATSUBA_LIMBS
#  define	ALGO_KARATSUBA_LIMBS	32
# endif
/*
** The middle term multiplies sums of halves, which have one limb more
** than a half: from 4 limbs up, that is still smaller than the number
** (4 -> 3 -> ...); at 3 limbs it would not shrink, and never end.
*/
# if		ALGO_KARATSUBA_LIMBS < 4
#  error	"ALGO_KARATSUBA_LIMBS must be at least 4"
# endif



/*
** The context of a multiplication: the limb base, and the scratch
** memory where Karatsuba writes its intermediate results.
*/
typedef struct	s_multiplication
{
  unsigned long	limb_base;
  t_limb	*scratch;
}		t_multiplication;

/*
** A task: what an algorithm reads and writes, all natural numbers (the
** operator has already settled the signs).
** limb_base : B
** left      : the first operand (for a multiplication, the longer one)
** right     : the second operand
** result    : where the result goes, already set to zero
** work      : the scratch memory, as many limbs as need() said: an
**             algorithm never allocates
*/
typedef struct	s_task
{
  unsigned long			limb_base;
  t_big_natural_view_only	left;
  t_big_natural_view_only	right;
  t_big_natural			result;
  t_big_natural			work;
}		t_task;

/*
** An algorithm, as its operator sees it: every algorithm of an operation
** has the same shape, whatever it computes inside.
** name    : for the tests and for reading a trace
** enabled : its make option (make TOOM=0 turns g_algo_toom3 off)
** fits    : whether it suits these lengths (left the longer one)
** need    : how many scratch limbs it needs for them
** run     : the computation itself
*/
typedef struct	s_algorithm
{
  const char	*name;
  t_bool	enabled;
  t_bool	(*fits)(size_t left_count, size_t right_count);
  size_t	(*need)(size_t left_count, size_t right_count);
  void		(*run)(const t_task *task);
}		t_algorithm;

unsigned long	big_natural_view_limb(t_big_natural_view_only s, size_t pos);
t_big_natural_view_only		big_natural_view_part(t_big_natural_view_only s,
						      size_t from,
						      size_t len);
t_big_natural		big_natural_part(t_big_natural s, size_t from,
					 size_t len);
t_big_natural_view_only		big_natural_to_view_only(t_big_natural s);
t_big_natural_view_only		big_natural_part_view(t_big_natural s,
						      size_t from,
						      size_t count);
void		big_natural_fill_zero(t_big_natural s);
void		big_natural_add(unsigned long base, t_big_natural sum,
				t_big_natural_view_only left,
				t_big_natural_view_only right);
void		big_natural_add_in_place(unsigned long base,
					 t_big_natural augend,
					 t_big_natural_view_only addend);
void		big_natural_subtract(unsigned long base, t_big_natural minuend,
				     t_big_natural_view_only subtrahend);
void		big_natural_add_at(unsigned long base, t_big_natural dst,
				   t_big_natural_view_only src,
				   size_t shift);
void		big_natural_copy(t_big_natural dst,
				 t_big_natural_view_only src);
int		big_natural_view_compare(t_big_natural_view_only a,
					 t_big_natural_view_only b);
void		big_natural_scale(unsigned long base, t_big_natural dst,
				  t_big_natural_view_only src,
				  unsigned long f);
void		big_natural_unscale(unsigned long base, t_big_natural s,
				    unsigned long f);
void		big_natural_fill_max(unsigned long base, t_big_natural s);

/*
** make TOOM=1 (the default; independent of KARATSUBA): when the shorter
** operand has at least ALGO_TOOM3_LIMBS limbs and more than two thirds of
** the longer, Toom-Cook's 3-way multiplication (algo_toom3.c): each
** operand cut into three, 5 multiplications of thirds instead of 9.
** Karatsuba between the two thresholds, the schoolbook below.
*/
# ifdef		USE_TOOM
#  define	ALGO_TOOM3_ENABLED	1
# else
#  define	ALGO_TOOM3_ENABLED	0
# endif
# ifndef	ALGO_TOOM3_LIMBS
#  define	ALGO_TOOM3_LIMBS	192
# endif
# if		ALGO_TOOM3_LIMBS < 9
#  error	"ALGO_TOOM3_LIMBS must be at least 9"
# endif

/*
** A signed value over a limb span (algo_toom3.c): its magnitude, and its
** sign (zero is always POSITIVE).
*/
typedef struct	s_sval
{
  t_big_natural	s;
  t_sign	sign;
}		t_sval;

/*
** The work room of one level of Toom-3, for thirds of k limbs (every
** value has k + 1 limbs, every product 2k + 2), cut out of the scratch:
**   a, b  : the operands at the 5 points 0, 1, -1, -2 and infinity
**   x1, e : the middle third of an operand, and a partial sum
**   w     : the 5 products (w[0] to w[4]), then 3 values of the
**           interpolation (w[5] to w[7])
**   child : the rest of the scratch, for the 5 multiplications
*/
typedef struct	s_toom
{
  size_t	k;
  t_sval	a[5];
  t_sval	b[5];
  t_sval	x1;
  t_sval	e;
  t_sval	w[8];
  t_multiplication		child;
}		t_toom;

t_bool		algo_toom3_fits(size_t la, size_t lb);
size_t		algo_toom3_need(size_t la, size_t lb);
void		algo_toom3_multiply(t_multiplication m, t_big_natural r,
				    t_big_natural_view_only a,
				    t_big_natural_view_only b);
void		algo_schoolbook_multiply(unsigned long base, t_big_natural r,
					 t_big_natural_view_only a,
					 t_big_natural_view_only b);

/*
** DEFERRED CARRIES (algo_schoolbook.c, where the idea is explained)
** make DEFER=1 (the default): the schoolbook adds up the products of each
** column of the result and divides by B only once every
** algo_schoolbook_products_per_division(B) products (18 in base 10),
** instead of once per product. make DEFER=0: once per product, row by
** row, the way it is done by hand.
*/
# ifdef		USE_DEFERRED_CARRY
#  define	ALGO_DEFERRED_CARRY_ENABLED	1
# else
#  define	ALGO_DEFERRED_CARRY_ENABLED	0
# endif

/*
** The schoolbook by columns: B, how many products a sum takes before it
** must be cut (stack), and the two operands.
*/
typedef struct	s_columns
{
  unsigned long			limb_base;
  size_t			stack;
  t_big_natural_view_only	left;
  t_big_natural_view_only	right;
}		t_columns;

size_t		algo_schoolbook_products_per_division(unsigned long base);
t_bool		algo_schoolbook_columns_fit(unsigned long base, size_t la,
					    size_t lb);
void		algo_schoolbook_multiply_rows(unsigned long base,
					      t_big_natural r,
					      t_big_natural_view_only a,
					      t_big_natural_view_only b);
void		algo_schoolbook_multiply_columns(unsigned long base,
						 t_big_natural r,
						 t_big_natural_view_only a,
						 t_big_natural_view_only b);

/*
** The divisions by B of the schoolbook's inner loops, counted for the
** tests only (tests_big_integer.c proves that deferred carries divide
** less): like the other counters, the count vanishes from the program.
*/
# if BISTRO_COUNTERS_ENABLED == 1
extern size_t		g_limb_divisions;
#  define	COUNT_LIMB_DIVISION()	(++g_limb_divisions)
# else
#  define	COUNT_LIMB_DIVISION()	((void)0)
# endif

/*
** The runs of Toom-3, counted for the tests only: they check that the
** algorithm really runs when its option is on, whatever the others.
*/
# if BISTRO_COUNTERS_ENABLED == 1
extern size_t		g_toom3_runs;
#  define	COUNT_TOOM3_RUN()	(++g_toom3_runs)
# else
#  define	COUNT_TOOM3_RUN()	((void)0)
# endif
void		big_integer_multiply_into(t_multiplication m, t_big_natural r,
					  t_big_natural_view_only a,
					  t_big_natural_view_only b);
void		algo_karatsuba_multiply(t_multiplication m, t_big_natural r,
					t_big_natural_view_only a,
					t_big_natural_view_only b);
size_t		algo_karatsuba_need(size_t n, size_t m);
void		big_integer_view(t_big_integer *view, t_big_natural limbs,
				 unsigned long limb_base);
t_sign		operator_sign_of_product(const t_operation *op);
size_t		big_integer_multiply_need(size_t la, size_t lb);

/*
** THE ALGORITHMS OF MULTIPLICATION, in their order of preference (the
** first one that is enabled and fits is chosen):
** g_algo_toom3      : close sizes, at least ALGO_TOOM3_LIMBS limbs
** g_algo_karatsuba  : close sizes, at least ALGO_KARATSUBA_LIMBS limbs
** g_algo_blocks     : the longer cut into blocks of the shorter's size,
**                     each block multiplied by the algorithm that fits it
**                     (static in operator_multiplication.c)
** g_algo_schoolbook : everything else
** make DISPATCH=if (the default) writes this choice as a chain of if;
** make DISPATCH=table as a walk through the table g_multiplication.
*/
extern const t_algorithm	g_algo_toom3;
extern const t_algorithm	g_algo_karatsuba;
extern const t_algorithm	g_algo_schoolbook;
const t_algorithm	*big_integer_multiply_choose(size_t la, size_t lb);
t_multiplication	big_integer_multiply_context(const t_task *task);

/*
** DIVISION OF LONG NUMBERS (algo_burnikel_ziegler.c)
** make BZ=1 (the default): Burnikel and Ziegler's recursive division,
** when the divisor has at least 2 * ALGO_BURNIKEL_ZIEGLER_LIMBS limbs and the
** quotient
** at least ALGO_BURNIKEL_ZIEGLER_LIMBS limbs and the divisor's length /
** ALGO_SHORT_QUOTIENT_PART
** (big_integer_divide_into, operator_division.c). Knuth's long
** division finds the quotient limb by limb, each limb costing a pass
** over the whole divisor; Burnikel-Ziegler finds it half by half, and
** turns most of the work into multiplications of halves, which
** Karatsuba speeds up. Below ALGO_BURNIKEL_ZIEGLER_LIMBS limbs, its recursion
** hands
** the pieces to Knuth. make BZ=0: Knuth's division only.
*/
# ifdef		USE_BZ
#  define	ALGO_BURNIKEL_ZIEGLER_ENABLED	1
# else
#  define	ALGO_BURNIKEL_ZIEGLER_ENABLED	0
# endif
# ifndef	ALGO_BURNIKEL_ZIEGLER_LIMBS
#  define	ALGO_BURNIKEL_ZIEGLER_LIMBS	32
# endif
# if		ALGO_BURNIKEL_ZIEGLER_LIMBS < 2
#  error	"ALGO_BURNIKEL_ZIEGLER_LIMBS must be at least 2"
# endif

/*
** The context of a Burnikel-Ziegler division: the limb base B (also given
** to the numbers lent to Knuth's division).
*/
typedef struct	s_burnikel_ziegler
{
  unsigned long	limb_base;
}		t_burnikel_ziegler;

/*
** The work room of one step 3 halves / 2 halves, for halves of h limbs
** (algo_burnikel_ziegler_3by2, algo_burnikel_ziegler.c), cut out of one
** allocation:
**   est            : [qhat | r1], 2h limbs: the estimate of the quotient
**                    (its high half) and the remainder of that estimate
**                    (its low half)
**   x              : 2h + 1 limbs: the partial remainder, before and
**                    after its corrections
**   d              : 2h limbs: qhat * b2, what the estimate takes out of x
**   multiplication : the limb base, and the scratch limbs of that
**                    multiplication
*/
typedef struct	s_burnikel_ziegler_step
{
  t_big_natural	est;
  t_big_natural	x;
  t_big_natural	d;
  t_multiplication		multiplication;
}		t_burnikel_ziegler_step;

/*
** A whole Burnikel-Ziegler division (algo_burnikel_ziegler_divide,
** algo_burnikel_ziegler.c), in one work
** room. s is the block size (the length of the padded divisor), t the
** number of blocks of the dividend, shift the zero limbs added at the
** bottom of both, f the normalization factor (see algo_knuth_divide). v is
** the divisor, u the dividend (t blocks), z the two blocks being
** divided, out their quotient block and remainder, q the whole quotient.
*/
typedef struct	s_burnikel_ziegler_division
{
  t_burnikel_ziegler		bz;
  size_t	s;
  size_t	t;
  size_t	shift;
  unsigned long	f;
  t_limb	*work;
  t_big_natural	v;
  t_big_natural	u;
  t_big_natural	z;
  t_big_natural	out;
  t_big_natural	q;
}		t_burnikel_ziegler_division;

t_bool		algo_burnikel_ziegler_divide(const t_big_integer *dividend,
					     const t_big_integer *divisor,
					     t_big_integer *quotient,
					     t_big_integer *remainder);

/*
** make SUBDIV=0: no division by repeated subtraction, even for a
** quotient of a few units. ALGO_REPEATED_SUBTRACTION_MAX_QUOTIENT: the
** largest quotient it takes. Measured against Knuth for divisors of 2 to
** 10 000 limbs, it is faster at every size up to a quotient of 4 (from
** 8.7 times faster for a quotient of 1 on 1 000 limbs, to 1.05 times
** for a quotient of 4 on 2 limbs); at 6 and 8, it already loses on the
** smallest divisors.
*/
# ifdef		USE_SUBDIV
#  define	ALGO_REPEATED_SUBTRACTION_ENABLED	1
# else
#  define	ALGO_REPEATED_SUBTRACTION_ENABLED	0
# endif
# define	ALGO_REPEATED_SUBTRACTION_MAX_QUOTIENT	4

/*
** DIVISION WITH A SHORT QUOTIENT (algo_short_quotient.c)
** make SHORTDIV=1 (the default): when the quotient is much shorter than
** the divisor, it is estimated from the first limbs of both (a small
** division), then checked with one multiplication estimate * divisor,
** which Karatsuba speeds up, and corrected by one at most. The work of
** that division then grows with q^0.6 * n instead of Knuth's q * n.
** Used for a divisor of at least 2 * ALGO_BURNIKEL_ZIEGLER_LIMBS limbs and a
** quotient
** of at least ALGO_KARATSUBA_LIMBS limbs and below half the divisor
** (ALGO_SHORT_QUOTIENT_PART; big_integer_divide_into, operator_division.c);
** make
** SHORTDIV=0:
** Knuth or Burnikel-Ziegler there.
*/
# ifdef		USE_SHORTDIV
#  define	ALGO_SHORT_QUOTIENT_ENABLED	1
# else
#  define	ALGO_SHORT_QUOTIENT_ENABLED	0
# endif
/*
** A quotient is short below the divisor's length /
** ALGO_SHORT_QUOTIENT_PART: the
** division with a short quotient below, Burnikel-Ziegler above (whose
** blocks, as long as the divisor, cost the same whatever the quotient).
** Measured: the short one wins up to half the divisor, then loses.
*/
# ifndef	ALGO_SHORT_QUOTIENT_PART
#  define	ALGO_SHORT_QUOTIENT_PART	2
# endif

/*
** A division with a short quotient in progress: the estimate of the
** quotient, the product estimate * divisor (then the remainder), a spare
** number for the operations that cannot write into their operand, and
** the number 1 (a view over its own limb).
*/
typedef struct	s_short_quotient
{
  t_big_integer		*estimate;
  t_big_integer		*product;
  t_big_integer		*spare;
  t_big_integer		one;
}		t_short_quotient;

t_bool		algo_repeated_subtraction_divide(const t_big_integer *dividend,
						 const t_big_integer *divisor,
						 t_big_integer *quotient,
						 t_big_integer *remainder);
t_bool		algo_short_quotient_divide(const t_big_integer *dividend,
					   const t_big_integer *divisor,
					   t_big_integer *quotient,
					   t_big_integer *remainder);
t_bool		algo_burnikel_ziegler_2by1(const t_burnikel_ziegler *bz,
					   t_big_natural a, t_big_natural b,
					   t_big_natural out);
t_bool		algo_burnikel_ziegler_3by2(const t_burnikel_ziegler *bz,
					   t_big_natural a, t_big_natural b,
					   t_big_natural out);

unsigned long	big_integer_choose_limb_base(unsigned int symbols,
					     unsigned int *group);
t_bool		big_integer_init_zeros(t_big_integer *number, size_t len,
				       t_sign sign);
t_limb		*big_integer_limbs_new(size_t len);
void		big_integer_limbs_free(t_big_integer *number);
void		big_integer_copy_base(t_big_integer *number,
				      const t_big_integer *model);
void		big_integer_trim_zeros(t_big_integer *number);

unsigned long	big_integer_get_limb(const t_big_integer *number, size_t pos);
void		big_integer_set_limb(t_big_integer *number, size_t pos,
				     unsigned long value);
int		big_integer_compare_abs(const t_big_integer *left,
					const t_big_integer *right);

#endif		/* !BISTRO_BIG_INTEGER_INTERNAL_H_ */
