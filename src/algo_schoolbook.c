/*
** algo_schoolbook.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 12:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "debug.h"

/*
** ====================================================================
** DEFERRED CARRIES
** ====================================================================
** By hand, 7 x 8 = 56 is written 6 and carries 5: cutting 56 into 5 and
** 6 is a division by the base. Here the base is B (10^9 in base 10),
** and a division is the slowest instruction of the processor, 20 to 40
** times an addition. The row loop (algo_schoolbook_multiply_rows) pays
** one for every product of two limbs.
**
** A column of the result does not need its carry at once. Like the coins
** of a piggy bank, counted first and changed into notes only at the end,
** the products of a column are added up first, and their sum is cut into
** "limb + carry" once. The only question is how many products the sum
** holds: each one is at most (B - 1)^2, and the sum, which starts below
** B, must stay below the largest unsigned long. With 64 bits:
**
**   base   2 : B = 2^31     4 products    base  16 : B = 16^7  256 products
**   base   8 : B = 8^10    16 products    base  36 : B = 36^6    3 products
**   base  10 : B = 10^9    18 products    base  60 : B = 60^5   30 products
**   base   3 : B = 3^20     1 product     base 248 : B = 248^4   1 product
**
** So a column divides once at its start (to split the carry it
** receives), once every "stack" products, and once at its end: for the
** base case under Karatsuba (up to 31 products per column), 3 divisions
** instead of 31 in base 10. Where a single product fits (bases 3 or 248,
** whose B^2 is already close to 2^64), nothing can wait: the row loop is
** kept, and nothing is lost.
**
** make DEFER=0 keeps the row loop everywhere, to compare.
** ====================================================================
*/

/*
** Whether the columns may compute a * b (la and lb limbs): a sum of limbs
** must take at least 2 products before being cut, and the carry of a
** column must fit too. A column of k products carries at most k (B - 1)
** to the next one (with an incoming carry that small, k (B - 1) + k
** (B - 1)^2 over B is k (B - 1) again), and k is at most the shorter
** length: so that length must not exceed LIMB_MAX_WIDE / (B - 1). Only a
** 32-bit unsigned long with no Karatsuba and no Toom-3, on numbers of
** millions of digits, gets near that limit; the rows take over then.
**
** Called by: algo_schoolbook_multiply
*/
t_bool		algo_schoolbook_columns_fit(unsigned long base, size_t la,
					    size_t lb)
{
  t_bool	fits;

  fits = (algo_schoolbook_products_per_division(base) >= 2
	  && my_min_size(la, lb) <= LIMB_MAX_WIDE / (base - 1)) ? TRUE : FALSE;
  return (fits);
}

/*
** How many products of two limbs a sum can take before it must be cut:
** (B - 1)^2 each, above a start value below B, all within LIMB_MAX_WIDE.
**
** Called by: algo_schoolbook_columns_fit, algo_schoolbook_multiply_columns
*/
size_t		algo_schoolbook_products_per_division(unsigned long base)
{
  unsigned long	largest;

  largest = (base - 1) * (base - 1);
  return ((size_t)((LIMB_MAX_WIDE - (base - 1)) / largest));
}

/*
** r = a * b by rows, the way it is done by hand, into r already set to
** zero, of exactly a.limb_count + b.limb_count limbs: one division per
** product. Row i adds a * (limb i of b) at position i; its last carry
** lands at position i + a.limb_count, which no earlier row reached: it is
** written, not added (a zero limb of b skips its row, and writes the 0
** that was already there).
**
** Called by: algo_schoolbook_multiply
*/
void		algo_schoolbook_multiply_rows(unsigned long base,
					      t_big_natural r,
					      t_big_natural_view_only a,
					      t_big_natural_view_only b)
{
  size_t	i;
  size_t	j;
  unsigned long	limb;
  unsigned long	carry;
  t_limb	*out;

  BISTRO_ASSERT(r.limb_count == a.limb_count + b.limb_count);
  i = 0;
  while (i < b.limb_count)
    {
      limb = b.limbs[b.limb_count - 1 - i];
      out = r.limbs + (r.limb_count - 1 - i);
      carry = 0;
      j = 0;
      while (limb != 0 && j < a.limb_count)
	{
	  carry = carry + *(out - j) + limb * a.limbs[a.limb_count - 1 - j];
	  COUNT_LIMB_DIVISION();
	  *(out - j) = (t_limb)(carry % base);
	  carry = carry / base;
	  ++j;
	}
      *(out - a.limb_count) = (t_limb)((limb != 0) ? carry : 0);
      ++i;
    }
}

/*
** The one place where a column divides: *low is cut into a limb, left in
** *low, and what goes above it, returned. One division by B, counted for
** the tests.
**
** Called by: schoolbook_column
*/
static unsigned long	schoolbook_cut(const t_columns *c, unsigned long *low)
{
  unsigned long	above;

  COUNT_LIMB_DIVISION();
  above = *low / c->limb_base;
  *low = *low % c->limb_base;
  return (above);
}

/*
** Column pos of the product (from the units): the products a_i * b_j with
** i + j = pos, above the carry of the previous column. Writes the limb
** into *out and returns the carry of the column. low never overflows: it
** starts below B, takes at most stack products, and is cut as soon as it
** has taken them.
**
** Called by: algo_schoolbook_multiply_columns
*/
static unsigned long	schoolbook_column(const t_columns *c, size_t pos,
					  unsigned long carry, t_limb *out)
{
  unsigned long	low;
  unsigned long	high;
  size_t	i;
  size_t	count;

  low = carry;
  high = schoolbook_cut(c, &low);
  i = (pos >= c->right.limb_count) ? pos - c->right.limb_count + 1 : 0;
  count = 0;
  while (i <= pos && i < c->left.limb_count)
    {
      low = low + (unsigned long)c->left.limbs[c->left.limb_count - 1 - i]
	* c->right.limbs[c->right.limb_count - 1 - (pos - i)];
      if (++count == c->stack)
	{
	  high = high + schoolbook_cut(c, &low);
	  count = 0;
	}
      ++i;
    }
  high = high + schoolbook_cut(c, &low);
  BISTRO_ASSERT(high <= LIMB_MAX_WIDE);
  *out = (t_limb)low;
  return (high);
}

/*
** r = a * b column by column, with deferred carries (explained at the
** top of this file): same contract as algo_schoolbook_multiply_rows,
** when a sum of limbs can take at least 2 products before being cut.
**
** Called by: algo_schoolbook_multiply
*/
void		algo_schoolbook_multiply_columns(unsigned long base,
						 t_big_natural r,
						 t_big_natural_view_only a,
						 t_big_natural_view_only b)
{
  t_columns	c;
  size_t	pos;
  unsigned long	carry;

  BISTRO_ASSERT(r.limb_count == a.limb_count + b.limb_count);
  c.limb_base = base;
  c.stack = algo_schoolbook_products_per_division(base);
  c.left = a;
  c.right = b;
  BISTRO_ASSERT(c.stack >= 2);
  carry = 0;
  pos = 0;
  while (a.limb_count > 0 && b.limb_count > 0 && pos + 1 < r.limb_count)
    {
      carry = schoolbook_column(&c, pos, carry,
				&r.limbs[r.limb_count - 1 - pos]);
      ++pos;
    }
  BISTRO_ASSERT(carry < base);
  if (pos > 0)
    r.limbs[0] = (t_limb)carry;
}

/*
** r = a * b, the schoolbook way, into r already set to zero, of exactly
** a.limb_count + b.limb_count limbs: by columns with deferred carries
** when B leaves room for them, by rows otherwise (or with make DEFER=0).
**
** Called by: algo_schoolbook_run
*/
void		algo_schoolbook_multiply(unsigned long base, t_big_natural r,
					 t_big_natural_view_only a,
					 t_big_natural_view_only b)
{
  if (ALGO_DEFERRED_CARRY_ENABLED == 1
      && algo_schoolbook_columns_fit(base, a.limb_count, b.limb_count) == TRUE)
    algo_schoolbook_multiply_columns(base, r, a, b);
  else
    algo_schoolbook_multiply_rows(base, r, a, b);
}

#if BISTRO_COUNTERS_ENABLED == 1

/*
** The count behind COUNT_LIMB_DIVISION (big_integer_internal.h): the
** tests only.
*/
size_t		g_limb_divisions = 0;

#endif

/*
** The schoolbook suits every length: it is the last choice, the one that
** is always there.
**
** Called by: the global g_algo_schoolbook
*/
static t_bool	algo_schoolbook_fits(size_t left_count, size_t right_count)
{
  (void)left_count;
  (void)right_count;
  return (TRUE);
}

/*
** It writes straight into the result: no scratch.
**
** Called by: the global g_algo_schoolbook
*/
static size_t	algo_schoolbook_need(size_t left_count, size_t right_count)
{
  (void)left_count;
  (void)right_count;
  return (0);
}

/*
** Called by: the global g_algo_schoolbook
*/
static void	algo_schoolbook_run(const t_task *task)
{
  algo_schoolbook_multiply(task->limb_base, task->result, task->left,
			   task->right);
}

const t_algorithm	g_algo_schoolbook =
{
  "schoolbook",
  TRUE,
  &algo_schoolbook_fits,
  &algo_schoolbook_need,
  &algo_schoolbook_run
};
