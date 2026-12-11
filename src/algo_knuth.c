/*
** algo_knuth.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "xlib.h"
#include "debug.h"

/*
** Long division, limb by limb, like the schoolbook does digit by digit
** (Knuth's algorithm D). Both operands are first multiplied by the same
** factor f = B / (top + 1), where top is the first limb of the divisor:
** the quotient does not change, and the first limb of the divisor now
** weighs at least half the limb base. Each limb of the quotient can
** then be estimated from two limbs of the remainder and one of the
** divisor (which fits in an unsigned long), never too large and too
** small by at most 3. At the end, the remainder is divided back by f.
**
** The normalized dividend (u), divisor (v) and the running remainder
** share one allocation.
*/
typedef struct	s_division
{
  t_big_integer		u;
  t_big_integer		v;
  t_big_integer		rem;
  unsigned long	f;
  t_limb	*block;
}		t_division;

/*
** A number of the same base as model, over capacity limbs of an
** existing array, set to 0.
**
** Called by: division_init
*/
static void	division_view(t_big_integer *view, const t_big_integer *model,
			      t_limb *limbs,
			      size_t capacity)
{
  t_big_natural	window;

  window.limbs = limbs;
  window.limb_count = capacity;
  big_integer_view(view, window, model->limb_base);
  view->abs.limb_count = 1;
  limbs[0] = 0;
}

/*
** dst = |src| * f, with f < B: one limb more than src at most.
**
** Called by: division_init
*/
static void	division_scale(t_big_integer *dst, const t_big_integer *src,
			       unsigned long f)
{
  size_t	pos;
  unsigned long	carry;
  unsigned long	current;

  pos = 0;
  carry = 0;
  dst->abs.limb_count = src->abs.limb_count + 1;
  while (pos < dst->abs.limb_count)
    {
      current = big_integer_get_limb(src, pos) * f + carry;
      big_integer_set_limb(dst, pos, current % dst->limb_base);
      carry = current / dst->limb_base;
      ++pos;
    }
  big_integer_trim_zeros(dst);
}

/*
** Allocates the three numbers and normalizes the operands. Returns
** FALSE if the allocation fails.
**
** Called by: algo_knuth_divide
*/
static t_bool	division_init(t_division *d, const t_big_integer *dividend,
			      const t_big_integer *divisor)
{
  size_t	n;
  size_t	m;

  n = dividend->abs.limb_count + 1;
  m = divisor->abs.limb_count + 1;
  d->block = big_integer_limbs_new(n + m + m);
  if (d->block != NULL)
    {
      d->f = divisor->limb_base / ((unsigned long)divisor->abs.limbs[0] + 1);
      division_view(&d->u, divisor, d->block, n);
      division_view(&d->v, divisor, d->block + n, m);
      division_view(&d->rem, divisor, d->block + n + m, m);
      division_scale(&d->u, dividend, d->f);
      division_scale(&d->v, divisor, d->f);
    }
  return ((d->block != NULL) ? TRUE : FALSE);
}

/*
** Brings a limb down: rem = rem * B + value. The limbs are stored most
** significant first: it only has to be appended to the array.
**
** Called by: algo_knuth_divide
*/
static void	remainder_push_limb(t_big_integer *rem, unsigned long value)
{
  rem->abs.limbs[rem->abs.limb_count] = (t_limb)value;
  ++rem->abs.limb_count;
  big_integer_trim_zeros(rem);
}

/*
** rem = rem - v, knowing that rem >= v: the correction step, free of
** any multiplication or division.
**
** Called by: remainder_reduce
*/
static void	remainder_subtract_one(t_big_integer *rem,
				       const t_big_integer *v)
{
  size_t	pos;
  unsigned long	from;
  unsigned long	taken;
  unsigned long	borrow;

  pos = 0;
  borrow = 0;
  while (pos < rem->abs.limb_count)
    {
      from = big_integer_get_limb(rem, pos);
      taken = big_integer_get_limb(v, pos) + borrow;
      big_integer_set_limb(rem, pos, (from >= taken) ? from - taken
		   : from + rem->limb_base - taken);
      borrow = (from >= taken) ? 0 : 1;
      ++pos;
    }
  big_integer_trim_zeros(rem);
}

/*
** rem = rem - q * v, knowing that q * v <= rem and that 1 < q < B. In
** place, from the units up: each limb of q * v is subtracted with its
** carry, and a limb that would go below zero borrows from the next.
**
** Called by: remainder_reduce
*/
static void	remainder_subtract_many(t_big_integer *rem,
					const t_big_integer *v,
					unsigned long q)
{
  size_t	pos;
  unsigned long	carry;
  unsigned long	taken;
  unsigned long	from;

  pos = 0;
  carry = 0;
  while (pos < rem->abs.limb_count)
    {
      taken = big_integer_get_limb(v, pos) * q + carry;
      carry = taken / rem->limb_base;
      taken = taken % rem->limb_base;
      from = big_integer_get_limb(rem, pos);
      carry = carry + ((from < taken) ? 1 : 0);
      big_integer_set_limb(rem, pos, (from >= taken) ? from - taken
		   : from + rem->limb_base - taken);
      ++pos;
    }
  big_integer_trim_zeros(rem);
}

/*
** An estimate of the quotient limb rem / v: the limbs of rem from the
** position of the first limb of v (two at most, which fits in an
** unsigned long) divided by that first limb plus one. Never too large;
** too small by 3 at most, since that limb weighs at least B / 2. Exact
** when v has a single limb.
**
** Called by: remainder_reduce
*/
static unsigned long	remainder_estimate(const t_big_integer *rem,
					   const t_big_integer *v)
{
  unsigned long		top;
  unsigned long		r;
  unsigned long		q;
  unsigned long		divisor;

  top = big_integer_get_limb(v, v->abs.limb_count - 1);
  r = big_integer_get_limb(rem, v->abs.limb_count - 1);
  if (rem->abs.limb_count > v->abs.limb_count)
    r = r + big_integer_get_limb(rem, v->abs.limb_count) * rem->limb_base;
  divisor = (v->abs.limb_count == 1) ? top : top + 1;
  q = (rem->abs.limb_count < v->abs.limb_count) ? 0 : r / divisor;
  return ((q < rem->limb_base) ? q : rem->limb_base - 1);
}

/*
** Takes the estimated number of divisors out of the remainder at once
** (nothing when the estimate is 0, a plain subtraction when it is 1),
** then the last 0 to 3 one by one. Returns the quotient limb.
**
** Called by: algo_knuth_divide
*/
static unsigned long	remainder_reduce(t_big_integer *rem,
					 const t_big_integer *v)
{
  unsigned long		estimate;
  unsigned long		count;

  estimate = remainder_estimate(rem, v);
  count = estimate;
  if (estimate == 1)
    remainder_subtract_one(rem, v);
  else if (estimate > 1)
    remainder_subtract_many(rem, v, estimate);
  while (big_integer_compare_abs(rem, v) >= 0)
    {
      remainder_subtract_one(rem, v);
      ++count;
    }
  BISTRO_ASSERT(count - estimate <= 3);
  return (count);
}

/*
** The final remainder, divided back by the factor f (exactly: it is a
** multiple of f), is copied into remainder.
**
** Called by: algo_knuth_divide
*/
static void	remainder_unscale_into(t_big_integer *rem, unsigned long f,
				       t_big_integer *remainder)
{
  size_t	i;
  unsigned long	carry;
  unsigned long	current;

  i = 0;
  carry = 0;
  while (i < rem->abs.limb_count)
    {
      current = carry * rem->limb_base + rem->abs.limbs[i];
      rem->abs.limbs[i] = (t_limb)(current / f);
      carry = current % f;
      ++i;
    }
  BISTRO_ASSERT(carry == 0);
  big_integer_trim_zeros(rem);
  i = 0;
  while (i < rem->abs.limb_count)
    {
      big_integer_set_limb(remainder, i, big_integer_get_limb(rem, i));
      ++i;
    }
}

/*
** quotient = |dividend| / |divisor| and remainder = |dividend| % |divisor|, by
** Knuth's long division. Each can be NULL if it is not wanted; otherwise it is
** already set to zero (as many limbs as the dividend for the quotient, as the
** divisor for the remainder). It is also the base case of Burnikel-Ziegler's
** division (algo_burnikel_ziegler.c).
**
** Called by: algo_knuth_run, burnikel_ziegler_base (algo_burnikel_ziegler.c)
*/
t_bool		algo_knuth_divide(const t_big_integer *dividend,
				  const t_big_integer *divisor,
				  t_big_integer *quotient,
				  t_big_integer *remainder)
{
  t_division		d;
  size_t	pos;
  unsigned long	limb;
  t_bool	ok;

  BISTRO_ASSERT(big_integer_is_zero(divisor) == FALSE);
  ok = division_init(&d, dividend, divisor);
  pos = (ok == TRUE) ? d.u.abs.limb_count : 0;
  while (pos > 0)
    {
      --pos;
      remainder_push_limb(&d.rem, big_integer_get_limb(&d.u, pos));
      limb = remainder_reduce(&d.rem, &d.v);
      BISTRO_ASSERT(quotient == NULL || pos < quotient->abs.limb_count
		    || limb == 0);
      if (quotient != NULL)
	big_integer_set_limb(quotient, pos, limb);
    }
  if (ok == TRUE && remainder != NULL)
    remainder_unscale_into(&d.rem, d.f, remainder);
  xfree(d.block);
  return (ok);
}

/*
** Knuth's division suits every length: it is the last choice, the one
** that is always there.
**
** Called by: the global g_algo_knuth
*/
static t_bool	algo_knuth_fits(const t_division_task *task)
{
  (void)task;
  return (TRUE);
}

/*
** Called by: the global g_algo_knuth
*/
static t_bool	algo_knuth_run(const t_division_task *task)
{
  return (algo_knuth_divide(task->dividend, task->divisor, task->quotient,
			    task->remainder));
}

const t_division_algorithm	g_algo_knuth =
{
  "knuth",
  TRUE,
  &algo_knuth_fits,
  &algo_knuth_run
};
