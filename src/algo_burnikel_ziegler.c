/*
** algo_burnikel_ziegler.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sun Sep 27 22:00:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "xlib.h"
#include "debug.h"

/*
** BURNIKEL-ZIEGLER DIVISION (make BZ=1), all of it in this file.
**
** 1. THE IDEA
** Knuth's long division finds the quotient one limb at a time, and each
** limb costs a pass over the whole divisor: n * m operations for a
** divisor of n limbs and a quotient of m. Burnikel and Ziegler ("Fast
** Recursive Division", 1998) find it one half at a time instead, and
** turn most of the work into multiplications of halves, which Karatsuba
** does faster than the schoolbook.
**
** 2. THE RECURSION
** Two functions call each other. With a "half" of h limbs and a divisor
** b of 2h limbs (b1 its high half, b2 its low half):
**   algo_burnikel_ziegler_2by1  divides 4 halves by 2, in two steps of 3 by
** 2, the way
**                the schoolbook brings digits down
**   algo_burnikel_ziegler_3by2  divides 3 halves by 2: it estimates the
** quotient with a
**                division 2 by 1 of half the size, then corrects it
** The sizes halve at each level. Below ALGO_BURNIKEL_ZIEGLER_LIMBS limbs, or
** for an odd
** size that cannot be halved, Knuth's division takes over
** (burnikel_ziegler_base).
** The recursion is therefore bounded by the size of the numbers, not by
** the input: about 2 * log2(n / ALGO_BURNIKEL_ZIEGLER_LIMBS) levels.
**
** 3. THE STEP 3 BY 2: ESTIMATE, THEN CORRECT
** a = [a1 a2 a3] is divided by b = [b1 b2], knowing that a < b * B^h,
** so that the quotient fits in one half. Like the schoolbook, which
** guesses a digit of the quotient from the first digits, the quotient is
** first estimated from the first halves only:
**   qhat = [a1 a2] / b1, with its remainder r1 (a division 2 by 1)
**   or, when a1 = b1 and that quotient would not fit in one half, qhat
**   = B^h - 1, the largest value of a half.
** Because b is normalized, qhat is never too small, and too large by 2
** at most. The remainder of the estimate is
**   x = a - qhat * b = r1 * B^h + a3 - qhat * b2
** and while x is negative, qhat was too large: qhat - 1, and x + b.
** Limbs cannot hold a negative x, so the product d = qhat * b2 is kept
** apart: b is added to x until x >= d, and only then x = x - d.
**
** 4. THE WHOLE DIVISION: PREPARING THE OPERANDS
** The recursion needs conditions that the operands of the calculator do
** not meet by themselves. They are prepared in a work room
** (t_burnikel_ziegler_division):
**   normalized : both are multiplied by f = B / (first limb + 1) of the
**                divisor, like Knuth's division. The quotient is the
**                same; the remainder is multiplied by f (divided back at
**                the end).
**   padded     : the divisor gets zero limbs at the bottom, up to a block
**                size s that halves evenly down to fewer than
**                ALGO_BURNIKEL_ZIEGLER_LIMBS limbs; the dividend gets as
** many.
** The
**                quotient is the same; the remainder gets as many zero
**                limbs (removed at the end).
**   cut        : into t blocks of s limbs, the dividend starting with at
**                least one zero limb, so that its first block is below
**                the divisor.
** Then, like the schoolbook with digits, from the most significant block
** down: two blocks [r | next] are divided by the divisor, which gives
** one block of the quotient and a remainder r below the divisor, and the
** next block is brought down next to r.
**
** Every number here is a span of limbs, most significant first (see
** t_big_natural_view_only in big_integer_internal.h, and their operations in
** big_natural_ops.c). The
** file follows the order above: the base case, the step 3 by 2, the
** step 2 by 1, the whole division.
*/

/*
** ---- The base case: Knuth's division, on views ----
*/

/*
** A number over the limbs of a span, with no copy: what Knuth's division
** reads and writes. A view owns nothing, and is never freed.
**
** Called by: burnikel_ziegler_base
*/
static void	burnikel_ziegler_view(t_big_integer *view,
				      const t_burnikel_ziegler *bz,
				      t_big_natural s)
{
  big_integer_view(view, s, bz->limb_base);
}

/*
** The base case: out = [q | r] = a / b, by Knuth's long division on views of
** the spans. out has as many limbs as a: the quotient takes its high
** a.limb_count - b.limb_count limbs (it fits, since a < b * B^(a.limb_count -
** b.limb_count)), and the remainder its low b.limb_count limbs.
**
** Called by: algo_burnikel_ziegler_2by1
*/
static t_bool	burnikel_ziegler_base(const t_burnikel_ziegler *bz,
				      t_big_natural a, t_big_natural b,
				      t_big_natural out)
{
  t_big_integer		left;
  t_big_integer		right;
  t_big_integer		quotient;
  t_big_integer		remainder;
  t_bool	ok;

  burnikel_ziegler_view(&left, bz, a);
  burnikel_ziegler_view(&right, bz, b);
  big_natural_fill_zero(out);
  burnikel_ziegler_view(&quotient, bz,
			big_natural_part(out, b.limb_count,
					 a.limb_count - b.limb_count));
  burnikel_ziegler_view(&remainder, bz, big_natural_part(out, 0, b.limb_count));
  ok = algo_knuth_divide(&left, &right, &quotient, &remainder);
  return (ok);
}

/*
** ---- The step 3 by 2: estimate, then correct ----
*/

/*
** Cuts the work room of a step (see t_burnikel_ziegler_step) for halves of h
** limbs:
** est, x and d one after the other, then the scratch limbs of the
** multiplication d = qhat * b2.
**
** Called by: algo_burnikel_ziegler_3by2
*/
static void	burnikel_ziegler_step_cut(t_burnikel_ziegler_step *step,
					  t_limb *work, size_t h,
					  unsigned long base)
{
  step->est.limbs = work;
  step->est.limb_count = 2 * h;
  step->x.limbs = work + 2 * h;
  step->x.limb_count = 2 * h + 1;
  step->d.limbs = work + 4 * h + 1;
  step->d.limb_count = 2 * h;
  step->multiplication.limb_base = base;
  step->multiplication.scratch = work + 6 * h + 1;
}

/*
** x = [r1 a3], once [qhat | r1] = [a1 a2] / b1 is in step->est: r1, its
** low half, above a3, the low h limbs of a.
**
** Called by: burnikel_ziegler_estimate
*/
static void	burnikel_ziegler_join(t_burnikel_ziegler_step *step,
				      t_big_natural a, size_t h)
{
  big_natural_copy(big_natural_part(step->x, h, h + 1),
		   big_natural_part_view(step->est, 0, h));
  big_natural_copy(big_natural_part(step->x, 0, h),
		   big_natural_part_view(a, 0, h));
}

/*
** Step 1, the estimate: qhat (the high half of step->est), and the
** remainder before correction x = r1 * B^h + a3.
**   a1 < b1 : [qhat | r1] = [a1 a2] / b1, then x = [r1 a3]
**   a1 = b1 : qhat = B^h - 1, and r1 = [a1 a2] - qhat * b1 = a2 + b1
**             (since a1 = b1), so x = [a2 a3] + b1 * B^h
** a1 > b1 cannot happen, since a < b * B^h.
**
** Called by: algo_burnikel_ziegler_3by2
*/
static t_bool	burnikel_ziegler_estimate(const t_burnikel_ziegler *bz,
					  t_burnikel_ziegler_step *step,
					  t_big_natural a,
					  t_big_natural b)
{
  t_big_natural_view_only	a1;
  t_big_natural_view_only	b1;
  size_t	h;
  t_bool	ok;

  h = b.limb_count / 2;
  a1 = big_natural_part_view(a, 2 * h, h);
  b1 = big_natural_part_view(b, h, h);
  ok = TRUE;
  if (big_natural_view_compare(a1, b1) < 0)
    {
      ok = algo_burnikel_ziegler_2by1(bz, big_natural_part(a, h, 2 * h),
				      big_natural_part(b, h, h),
				      step->est);
      burnikel_ziegler_join(step, a, h);
    }
  else
    {
      BISTRO_ASSERT(big_natural_view_compare(a1, b1) == 0);
      big_natural_fill_max(bz->limb_base, big_natural_part(step->est, h, h));
      big_natural_copy(step->x, big_natural_part_view(a, 0, 2 * h));
      big_natural_add_at(bz->limb_base, step->x, b1, h);
    }
  return (ok);
}

/*
** Steps 2 and 3, the correction: d = qhat * b2 (by Karatsuba above its
** threshold). While x < d, the remainder would be negative, so qhat was
** too large: qhat - 1, and x + b (twice at most). Then x = x - d: the
** remainder, below b.
**
** Called by: algo_burnikel_ziegler_3by2
*/
static void	burnikel_ziegler_correct(t_burnikel_ziegler_step *step,
					 t_big_natural b)
{
  t_big_natural	qhat;
  t_big_natural_view_only	unit;
  t_limb	one;
  size_t	h;

  h = b.limb_count / 2;
  qhat = big_natural_part(step->est, h, h);
  one = 1;
  unit.limbs = &one;
  unit.limb_count = 1;
  big_natural_fill_zero(step->d);
  big_integer_multiply_into(step->multiplication, step->d,
			    big_natural_to_view_only(qhat),
			    big_natural_part_view(b, 0, h));
  while (big_natural_view_compare(big_natural_to_view_only(step->x),
				  big_natural_to_view_only(step->d)) < 0)
    {
      big_natural_subtract(step->multiplication.limb_base, qhat, unit);
      big_natural_add_at(step->multiplication.limb_base, step->x,
			 big_natural_to_view_only(b), 0);
    }
  big_natural_subtract(step->multiplication.limb_base, step->x,
		       big_natural_to_view_only(step->d));
}

/*
** out = [qhat | remainder]: the quotient qhat (the high half of
** step->est) above the 2h low limbs of the corrected remainder x.
**
** Called by: algo_burnikel_ziegler_3by2
*/
static void	burnikel_ziegler_store(const t_burnikel_ziegler_step *step,
				       t_big_natural out, size_t h)
{
  big_natural_copy(big_natural_part(out, 2 * h, h),
		   big_natural_part_view(step->est, h, h));
  big_natural_copy(big_natural_part(out, 0, 2 * h),
		   big_natural_part_view(step->x, 0, 2 * h));
}

/*
** [q | r] = a / b, the division 3 by 2: b has 2h limbs and is
** normalized, a has 3h limbs and is below b * B^h; out = [q | r] has 3h
** limbs, q one half and r two. The work room is allocated, the estimate
** made and corrected, and out gathered: q is qhat, r the low 2h limbs of
** x (its extra limb is 0 again, since the remainder is below b). False
** if an allocation fails.
**
** Called by: burnikel_ziegler_quarters
*/
t_bool		algo_burnikel_ziegler_3by2(const t_burnikel_ziegler *bz,
					   t_big_natural a, t_big_natural b,
					   t_big_natural out)
{
  t_burnikel_ziegler_step	step;
  t_limb	*work;
  size_t	h;
  t_bool	ok;

  BISTRO_ASSERT(b.limb_count % 2 == 0
		&& a.limb_count == 3 * (b.limb_count / 2));
  h = b.limb_count / 2;
  work = big_integer_limbs_new(6 * h + 1 + big_integer_multiply_need(h, h));
  ok = (work != NULL) ? TRUE : FALSE;
  if (ok == TRUE)
    {
      burnikel_ziegler_step_cut(&step, work, h, bz->limb_base);
      ok = burnikel_ziegler_estimate(bz, &step, a, b);
    }
  if (ok == TRUE)
    {
      burnikel_ziegler_correct(&step, b);
      BISTRO_ASSERT(step.x.limbs[0] == 0 && out.limb_count == a.limb_count);
      burnikel_ziegler_store(&step, out, h);
    }
  xfree(work);
  return (ok);
}

/*
** ---- The step 2 by 1: two steps of 3 by 2 ----
*/

/*
** The two steps of the recursive case, for a divisor b of 2h limbs and a
** dividend a of four quarters a1 a2 a3 a4 (h limbs each, a1 the most
** significant). The work room has 7h limbs: its high 4h hold first =
** [q1 | r | a4], its low 3h hold [q2 | s].
**   1. [q1 | r] = [a1 a2 a3] / b: the high half of the quotient, and a
**      remainder r of 2h limbs, below b
**   2. a4 is brought down next to r, like a digit in the schoolbook
**   3. [q2 | s] = [r a4] / b: the low half of the quotient, and the
**      final remainder s
**
** Called by: burnikel_ziegler_halves
*/
static t_bool	burnikel_ziegler_quarters(const t_burnikel_ziegler *bz,
					  t_big_natural a, t_big_natural b,
					  t_big_natural work)
{
  t_big_natural	first;
  size_t	h;
  t_bool	ok;

  h = b.limb_count / 2;
  first = big_natural_part(work, 3 * h, 4 * h);
  ok = algo_burnikel_ziegler_3by2(bz, big_natural_part(a, h, 3 * h), b,
				  big_natural_part(first, h, 3 * h));
  big_natural_copy(big_natural_part(first, 0, h),
		   big_natural_part_view(a, 0, h));
  if (ok == TRUE)
    {
      ok = algo_burnikel_ziegler_3by2(bz, big_natural_part(first, 0, 3 * h), b,
				      big_natural_part(work, 0, 3 * h));
    }
  return (ok);
}

/*
** The recursive case: the work room is allocated, the two steps are
** made (burnikel_ziegler_quarters), and the result is gathered: out = [q1 q2
** | s],
** q1 from the top of the work room, [q2 | s] from its bottom.
**
** Called by: algo_burnikel_ziegler_2by1
*/
static t_bool	burnikel_ziegler_halves(const t_burnikel_ziegler *bz,
					t_big_natural a, t_big_natural b,
					t_big_natural out)
{
  t_big_natural	work;
  size_t	h;
  t_bool	ok;

  h = b.limb_count / 2;
  work.limb_count = 7 * h;
  work.limbs = big_integer_limbs_new(work.limb_count);
  ok = (work.limbs != NULL) ? burnikel_ziegler_quarters(bz, a, b, work) : FALSE;
  if (ok == TRUE)
    {
      big_natural_copy(big_natural_part(out, 3 * h, h),
		       big_natural_part_view(work, 6 * h, h));
      big_natural_copy(big_natural_part(out, 0, 3 * h),
		       big_natural_part_view(work, 0, 3 * h));
    }
  xfree(work.limbs);
  return (ok);
}

/*
** [q | r] = a / b, Burnikel and Ziegler's division 2 by 1: b has n limbs
** and is normalized, a has 2n limbs and is below b * B^n, so that q and
** r have n limbs each; out = [q | r] has 2n. Knuth's division when n is
** small or odd, the two steps of 3 by 2 otherwise. False if an
** allocation fails.
**
** Called by: burnikel_ziegler_blocks, burnikel_ziegler_estimate
*/
t_bool		algo_burnikel_ziegler_2by1(const t_burnikel_ziegler *bz,
					   t_big_natural a, t_big_natural b,
					   t_big_natural out)
{
  t_bool	ok;

  BISTRO_ASSERT(a.limb_count == 2 * b.limb_count
		&& out.limb_count == a.limb_count);
  if (b.limb_count < ALGO_BURNIKEL_ZIEGLER_LIMBS || b.limb_count % 2 == 1)
    ok = burnikel_ziegler_base(bz, a, b, out);
  else
    ok = burnikel_ziegler_halves(bz, a, b, out);
  return (ok);
}

/*
** ---- The whole division: prepare, divide block by block, finish ----
*/

/*
** The block size for a divisor of n limbs: n, rounded up to m * 2^k with
** m below ALGO_BURNIKEL_ZIEGLER_LIMBS, so that it halves evenly down to the
** base case.
** (n rounded up by less than one part in ALGO_BURNIKEL_ZIEGLER_LIMBS / 2.)
**
** Called by: burnikel_ziegler_prepare
*/
static size_t	burnikel_ziegler_block_size(size_t n)
{
  size_t	m;
  size_t	k;

  m = n;
  k = 0;
  while (m >= ALGO_BURNIKEL_ZIEGLER_LIMBS)
    {
      m = (m + 1) / 2;
      ++k;
    }
  return (m << k);
}

/*
** Cuts the work room, s * (2t + 4) limbs: the divisor v (1 block), the
** dividend u (t blocks), the two blocks being divided z (2 blocks), the
** result of their division out (2 blocks) and the quotient q (t - 1
** blocks).
**
** Called by: burnikel_ziegler_prepare
*/
static void	burnikel_ziegler_cut(t_burnikel_ziegler_division *d)
{
  d->v.limbs = d->work;
  d->v.limb_count = d->s;
  d->u.limbs = d->v.limbs + d->v.limb_count;
  d->u.limb_count = d->t * d->s;
  d->z.limbs = d->u.limbs + d->u.limb_count;
  d->z.limb_count = 2 * d->s;
  d->out.limbs = d->z.limbs + d->z.limb_count;
  d->out.limb_count = 2 * d->s;
  d->q.limbs = d->out.limbs + d->out.limb_count;
  d->q.limb_count = (d->t - 1) * d->s;
}

/*
** A number seen as a piece of limbs, to be read.
**
** Called by: burnikel_ziegler_prepare
*/
static t_big_natural_view_only	burnikel_ziegler_slice(const t_big_integer *x)
{
  t_big_natural_view_only	s;

  s.limbs = x->abs.limbs;
  s.limb_count = x->abs.limb_count;
  return (s);
}

/*
** Steps 1 to 3 of the preparation: the sizes (the dividend, times f,
** has one limb more at most, plus the padding, plus a zero limb on top),
** the work room, and both operands normalized and padded into it. False
** if the allocation fails.
**
** Called by: algo_burnikel_ziegler_divide
*/
static t_bool	burnikel_ziegler_prepare(t_burnikel_ziegler_division *d,
					 const t_big_integer *dividend,
					 const t_big_integer *divisor)
{
  d->bz.limb_base = divisor->limb_base;
  d->s = burnikel_ziegler_block_size(divisor->abs.limb_count);
  d->shift = d->s - divisor->abs.limb_count;
  d->t = my_max_size(2, (dividend->abs.limb_count + d->shift + 2 + d->s - 1)
		     / d->s);
  d->f = divisor->limb_base / ((unsigned long)divisor->abs.limbs[0] + 1);
  d->work = big_integer_limbs_new(d->s * (2 * d->t + 4));
  if (d->work != NULL)
    {
      burnikel_ziegler_cut(d);
      big_natural_scale(d->bz.limb_base,
			big_natural_part(d->v, d->shift,
					 divisor->abs.limb_count),
			burnikel_ziegler_slice(divisor), d->f);
      big_natural_scale(d->bz.limb_base,
			big_natural_part(d->u, d->shift,
					 d->u.limb_count - d->shift),
			burnikel_ziegler_slice(dividend), d->f);
    }
  return ((d->work != NULL) ? TRUE : FALSE);
}

/*
** The division block by block. z starts with the two most significant
** blocks of u. Each round divides z by v into out = [one block of the
** quotient | remainder r], stores that block at its place in q, and, if
** a block of u is left, brings it down: z = [r | next block].
**
** Called by: algo_burnikel_ziegler_divide
*/
static t_bool	burnikel_ziegler_blocks(t_burnikel_ziegler_division *d)
{
  size_t	i;
  t_bool	ok;

  big_natural_copy(d->z, big_natural_part_view(d->u, (d->t - 2) * d->s,
					       2 * d->s));
  i = d->t - 1;
  ok = TRUE;
  while (ok == TRUE && i > 0)
    {
      --i;
      ok = algo_burnikel_ziegler_2by1(&d->bz, d->z, d->v, d->out);
      big_natural_copy(big_natural_part(d->q, i * d->s, d->s),
		       big_natural_part_view(d->out, d->s, d->s));
      if (i > 0)
	{
	  big_natural_copy(big_natural_part(d->z, d->s, d->s),
			   big_natural_part_view(d->out, 0, d->s));
	  big_natural_copy(big_natural_part(d->z, 0, d->s),
			   big_natural_part_view(d->u, (i - 1) * d->s, d->s));
	}
    }
  return (ok);
}

/*
** Writes the results that are wanted (quotient and remainder can be
** NULL, see algo_knuth_divide). The quotient is q, as is. The remainder is
** the last r without its padding limbs (zeros), divided back by f.
**
** Called by: algo_burnikel_ziegler_divide
*/
static void	burnikel_ziegler_finish(t_burnikel_ziegler_division *d,
					t_big_integer *quotient,
					t_big_integer *remainder)
{
  t_big_natural	r;
  size_t	pos;

  pos = 0;
  while (quotient != NULL && pos < d->q.limb_count)
    {
      big_integer_set_limb(quotient, pos,
			   big_natural_view_limb(big_natural_to_view_only(d->q),
						 pos));
      ++pos;
    }
  r = big_natural_part(d->out, d->shift, d->s - d->shift);
  big_natural_unscale(d->bz.limb_base, r, d->f);
  pos = 0;
  while (remainder != NULL && pos < r.limb_count)
    {
      big_integer_set_limb(remainder, pos,
			   big_natural_view_limb(big_natural_to_view_only(r),
						 pos));
      ++pos;
    }
}

/*
** quotient = |dividend| / |divisor| and remainder = |dividend| % |divisor|, by
** Burnikel and Ziegler's division, with the contract of algo_knuth_divide: each
** result can be NULL, or is already set to zero at its length. False if an
** allocation fails.
**
** Called by: algo_burnikel_ziegler_run
*/
t_bool		algo_burnikel_ziegler_divide(const t_big_integer *dividend,
					     const t_big_integer *divisor,
					     t_big_integer *quotient,
					     t_big_integer *remainder)
{
  t_burnikel_ziegler_division	d;
  t_bool	ok;

  BISTRO_ASSERT(big_integer_is_zero(divisor) == FALSE);
  ok = burnikel_ziegler_prepare(&d, dividend, divisor);
  if (ok == TRUE)
    ok = burnikel_ziegler_blocks(&d);
  if (ok == TRUE)
    burnikel_ziegler_finish(&d, quotient, remainder);
  xfree(d.work);
  return (ok);
}

/*
** Whether Burnikel-Ziegler's division fits: the divisor has at least
** 2 * ALGO_BURNIKEL_ZIEGLER_LIMBS limbs, and the quotient at least
** ALGO_BURNIKEL_ZIEGLER_LIMBS limbs and the divisor's length /
** ALGO_SHORT_QUOTIENT_PART: its blocks are as long as the divisor, so
** for a shorter quotient most of that work would be wasted. Whether it
** is on is g_algo_burnikel_ziegler.enabled (make BZ).
**
** Called by: the global g_algo_burnikel_ziegler
*/
static t_bool	algo_burnikel_ziegler_fits(const t_division_task *task)
{
  size_t	left;
  size_t	right;
  t_bool	fits;

  left = task->dividend->abs.limb_count;
  right = task->divisor->abs.limb_count;
  fits = (right >= 2 * ALGO_BURNIKEL_ZIEGLER_LIMBS
	  && left >= right + my_max_size(ALGO_BURNIKEL_ZIEGLER_LIMBS,
					 right / ALGO_SHORT_QUOTIENT_PART))
    ? TRUE : FALSE;
  return (fits);
}

/*
** Called by: the global g_algo_burnikel_ziegler
*/
static t_bool	algo_burnikel_ziegler_run(const t_division_task *task)
{
  return (algo_burnikel_ziegler_divide(task->dividend, task->divisor,
				       task->quotient, task->remainder));
}

const t_division_algorithm	g_algo_burnikel_ziegler =
{
  "burnikel_ziegler",
  ALGO_BURNIKEL_ZIEGLER_ENABLED,
  &algo_burnikel_ziegler_fits,
  &algo_burnikel_ziegler_run
};
