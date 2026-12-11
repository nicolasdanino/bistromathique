/*
** algo_short_quotient.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "debug.h"

/*
** DIVISION WITH A SHORT QUOTIENT (make SHORTDIV=1).
**
** 1. WHY
** Dividing a (n + q limbs) by b (n limbs) when the quotient is short, q
** much smaller than n: Knuth's division makes q passes over the whole
** divisor, q * n operations, and Burnikel-Ziegler, whose blocks are as
** long as the divisor, wastes most of its work. Yet the quotient depends
** almost only on the first limbs of a and b: 123456789 / 123456 starts
** like 1234 / 1.
**
** 2. HOW
**   estimate : bt, the first t = q + 2 limbs of b, and at, the limbs of
**              a down to the same position; qhat = at / bt, a division
**              of about 2q limbs by q (Burnikel-Ziegler or Knuth)
**   check    : p = qhat * b, one multiplication, which Karatsuba and
**              Toom-3 do by blocks of q limbs
**   correct  : if p > a, qhat was too large: qhat - 1 and p - b. Then
**              r = a - p: qhat is the quotient, r the remainder.
**
** 3. WHY ONE CORRECTION AT MOST, AND ONLY DOWNWARDS
** a and b lost the same s low limbs: a = at * B^s + (below B^s), and so
** does b. qhat is at / bt rounded down, so at + 1 <= (qhat + 1) * bt,
** and a < (at + 1) * B^s <= (qhat + 1) * bt * B^s <= (qhat + 1) * b:
** the true quotient is never above qhat. The other way, a / b >= at /
** (bt + 1), which is below at / bt by at most qhat / bt; and bt, which
** has q + 2 limbs, is at least B^(q + 1), above qhat: that gap is below
** 1. The true quotient is qhat or qhat - 1.
*/

/*
** A view of the first len limbs of a number (its most significant ones,
** stored first), positive, over its own limbs: no copy, never freed.
**
** Called by: algo_short_quotient_divide, short_quotient_estimate,
**            short_quotient_init
*/
static void	short_quotient_top(t_big_integer *view,
				   const t_big_integer *number,
				   size_t len)
{
  t_big_natural	top;

  top.limbs = number->abs.limbs;
  top.limb_count = len;
  big_integer_view(view, top, number->limb_base);
}

/*
** A new number of the base of model, or NULL.
**
** Called by: short_quotient_init
*/
static t_big_integer	*short_quotient_new(const t_big_integer *model)
{
  t_big_integer		*number;

  number = big_integer_new_empty();
  if (number != NULL)
    big_integer_copy_base(number, model);
  return (number);
}

/*
** The three numbers of the division, and the number 1 (a view over its
** own limb, set in place: s is never copied). False if one of them
** cannot be allocated.
**
** Called by: algo_short_quotient_divide
*/
static t_bool	short_quotient_init(t_short_quotient *s,
				    const t_big_integer *model)
{
  s->estimate = short_quotient_new(model);
  s->product = short_quotient_new(model);
  s->spare = short_quotient_new(model);
  short_quotient_top(&s->one, model, 1);
  s->one.own_limb = 1;
  s->one.abs.limbs = &s->one.own_limb;
  return ((s->estimate != NULL && s->product != NULL && s->spare != NULL)
	  ? TRUE : FALSE);
}

/*
** *x = *x op y, through the spare number (an operation cannot write into
** its own operand): spare = *x op y, then the spare and *x swap.
**
** Called by: short_quotient_correct
*/
static t_bool	short_quotient_update(t_short_quotient *s, t_big_integer **x,
				      const t_big_integer *y,
				      t_big_integer_op op)
{
  t_big_integer		*done;
  t_bool	ok;

  ok = op(s->spare, *x, y);
  if (ok == TRUE)
    {
      done = s->spare;
      s->spare = *x;
      *x = done;
    }
  return (ok);
}

/*
** The estimate: at / bt (see 2. above), by big_integer_divide_into. The
** estimate
** has room for the whole quotient of at.
**
** Called by: algo_short_quotient_divide
*/
static t_bool	short_quotient_estimate(t_short_quotient *s,
					const t_big_integer *dividend,
					const t_big_integer *divisor)
{
  t_big_integer		at;
  t_big_integer		bt;
  size_t	t;
  t_bool	ok;

  t = dividend->abs.limb_count - divisor->abs.limb_count + 3;
  short_quotient_top(&at, dividend,
		     dividend->abs.limb_count - (divisor->abs.limb_count - t));
  short_quotient_top(&bt, divisor, t);
  ok = big_integer_init_zeros(s->estimate, at.abs.limb_count, POSITIVE);
  if (ok == TRUE)
    ok = big_integer_divide_into(&at, &bt, s->estimate, NULL);
  if (ok == TRUE)
    big_integer_trim_zeros(s->estimate);
  return (ok);
}

/*
** The product replaced by the remainder a - product (a >= product):
** into the spare number, then the two swap.
**
** Called by: short_quotient_correct
*/
static t_bool	short_quotient_compute_remainder(t_short_quotient *s,
						 const t_big_integer *a)
{
  t_big_integer		*done;
  t_bool	ok;

  ok = big_integer_subtract(s->spare, a, s->product);
  if (ok == TRUE)
    {
      done = s->spare;
      s->spare = s->product;
      s->product = done;
    }
  return (ok);
}

/*
** The correction (see 2. and 3. above), a and b being |left| and
** |right|: the product brought down to a at most (once at most), then
** replaced by the remainder, which is then below b.
**
** Called by: algo_short_quotient_divide
*/
static t_bool	short_quotient_correct(t_short_quotient *s,
				       const t_big_integer *a,
				       const t_big_integer *b)
{
  t_bool	ok;

  ok = TRUE;
  while (ok == TRUE && big_integer_compare_abs(s->product, a) > 0)
    {
      ok = short_quotient_update(s, &s->estimate, &s->one,
				 &big_integer_subtract);
      ok = (ok == TRUE) ? short_quotient_update(s, &s->product, b,
						&big_integer_subtract)
	  : FALSE;
    }
  ok = (ok == TRUE) ? short_quotient_compute_remainder(s, a) : FALSE;
  BISTRO_ASSERT(ok == FALSE || big_integer_compare_abs(s->product, b) < 0);
  return (ok);
}

/*
** Copies the limbs of a result into a number already set to zero, if it
** is wanted (dst not NULL).
**
** Called by: algo_short_quotient_divide
*/
static void	short_quotient_write(t_big_integer *dst,
				     const t_big_integer *src)
{
  size_t	pos;

  pos = 0;
  while (dst != NULL && pos < src->abs.limb_count)
    {
      big_integer_set_limb(dst, pos, big_integer_get_limb(src, pos));
      ++pos;
    }
}

/*
** quotient = |dividend| / |divisor| and remainder = |dividend| % |divisor| (the
** contract of algo_knuth_divide), for a quotient short enough that its estimate
** fits: divisor has more than q + 2 limbs. The three numbers are made, the
** estimate, its product by |divisor| and its correction computed, and the
** results written. False if an allocation fails.
**
** Called by: algo_short_quotient_run
*/
t_bool		algo_short_quotient_divide(const t_big_integer *dividend,
					   const t_big_integer *divisor,
					   t_big_integer *quotient,
					   t_big_integer *remainder)
{
  t_short_quotient	s;
  t_big_integer		a;
  t_big_integer		b;
  t_bool	ok;

  BISTRO_ASSERT(dividend->abs.limb_count >= divisor->abs.limb_count);
  BISTRO_ASSERT(divisor->abs.limb_count
		> dividend->abs.limb_count - divisor->abs.limb_count + 3);
  short_quotient_top(&a, dividend, dividend->abs.limb_count);
  short_quotient_top(&b, divisor, divisor->abs.limb_count);
  ok = short_quotient_init(&s, divisor);
  ok = (ok == TRUE) ? short_quotient_estimate(&s, dividend, divisor) : FALSE;
  ok = (ok == TRUE) ? big_integer_multiply(s.product, s.estimate, &b) : FALSE;
  ok = (ok == TRUE) ? short_quotient_correct(&s, &a, &b) : FALSE;
  if (ok == TRUE)
    {
      short_quotient_write(quotient, s.estimate);
      short_quotient_write(remainder, s.product);
    }
  big_integer_delete(s.estimate);
  big_integer_delete(s.product);
  big_integer_delete(s.spare);
  return (ok);
}

/*
** Whether the division with a short quotient fits: the divisor has at
** least 2 * ALGO_BURNIKEL_ZIEGLER_LIMBS limbs, and the quotient (q limbs
** at most) has at least ALGO_KARATSUBA_LIMBS limbs (below, its product
** would be the schoolbook's, no faster than Knuth) and is short: below
** the divisor's length / ALGO_SHORT_QUOTIENT_PART. The divisor must also
** have more than q + 3 limbs, which the estimate needs to be exact (and
** which keeps the estimate, q + 2 limbs by about 2q, from taking this way
** again). Whether it is on is g_algo_short_quotient.enabled (make
** SHORTDIV).
**
** Called by: the global g_algo_short_quotient
*/
static t_bool	algo_short_quotient_fits(const t_division_task *task)
{
  size_t	left;
  size_t	right;
  size_t	q;
  t_bool	fits;

  left = task->dividend->abs.limb_count;
  right = task->divisor->abs.limb_count;
  q = (left >= right) ? left - right + 1 : 0;
  fits = (right >= 2 * ALGO_BURNIKEL_ZIEGLER_LIMBS
	  && q >= ALGO_KARATSUBA_LIMBS
	  && q * ALGO_SHORT_QUOTIENT_PART < right
	  && right > q + 3) ? TRUE : FALSE;
  return (fits);
}

/*
** Called by: the global g_algo_short_quotient
*/
static t_bool	algo_short_quotient_run(const t_division_task *task)
{
  return (algo_short_quotient_divide(task->dividend, task->divisor,
				     task->quotient, task->remainder));
}

const t_division_algorithm	g_algo_short_quotient =
{
  "short_quotient",
  ALGO_SHORT_QUOTIENT_ENABLED,
  &algo_short_quotient_fits,
  &algo_short_quotient_run
};
