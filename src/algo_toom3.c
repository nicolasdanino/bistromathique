/*
** algo_toom3.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "debug.h"

/*
** TOOM-COOK 3-WAY MULTIPLICATION (make TOOM=1).
**
** 1. THE IDEA
** Karatsuba cuts each operand in two and makes 3 multiplications of
** halves instead of 4. Toom-3 cuts each operand in three, a = a2 X^2 +
** a1 X + a0 with X = B^k, and makes 5 multiplications of thirds instead
** of 9: its cost grows like n^1.465 instead of n^1.585. The product is
** a polynomial of degree 4, r(X) = a(X) * b(X), and 5 values of it are
** enough to find its 5 coefficients.
**
** 2. THE THREE STEPS (the sequence of Bodrato, 2007, as GMP uses it)
**   evaluation    : a and b at the points 0, 1, -1, -2 and infinity,
**                   with additions only:
**                     a(0) = a0             a(1)  = a0 + a1 + a2
**                     a(-1) = a0 - a1 + a2   a(-2) = 2 (a(-1) + a2) - a0
**                     a(inf) = a2
**   multiplication: r(p) = a(p) * b(p) at the 5 points, each by
** big_integer_multiply_into
**                   (Toom again, Karatsuba or the schoolbook)
**   interpolation : the coefficients from the 5 values, with additions,
**                   subtractions and exact divisions by 2 and by 3:
**                     R0 = r(0)          R4 = r(inf)
**                     R3 = (r(-2) - r(1)) / 3
**                     R1 = (r(1) - r(-1)) / 2
**                     R2 = r(-1) - r(0)
**                     R3 = (R2 - R3) / 2 + 2 r(inf)
**                     R2 = R2 + R1 - R4
**                     R1 = R1 - R3
**   then a * b = R0 + R1 X + R2 X^2 + R3 X^3 + R4 X^4.
**
** 3. WHAT IS DIFFERENT HERE
**   - Values can be negative (a(-1), a(-2), and the interpolation), and
**     limbs cannot: each value carries its sign apart (t_sval).
**   - Dividing by 2 or by 3 is not a shift in the limb base B = b^k of
**     the user's base, and the binary libraries' trick (multiplying by
**     the inverse of 3 modulo 2^64) fails when 3 divides B (base 180):
**     each division is exact, done limb by limb from the top
**     (big_natural_unscale), which works in every base.
**   - No step writes into one of its own operands: the interpolation
**     uses three more values instead, so that an operand is never
**     overwritten before it is read.
** Every value has k + 1 limbs (every product 2k + 2): the sums of
** thirds, times at most 7, stay below B^(k + 1) since B >= 8.
*/

/*
** A signed value set to a piece of an operand (positive, copied at the
** bottom of its limbs).
**
** Called by: algo_toom3_evaluate
*/
static void	sv_load(t_sval *dst, t_big_natural_view_only src)
{
  big_natural_copy(dst->s, src);
  dst->sign = POSITIVE;
}

/*
** dst = x + y, signed. Same signs: the magnitudes are added. Different
** signs: the smaller magnitude is taken from the larger, which gives its
** sign; zero is positive. dst is never x or y.
**
** Called by: algo_toom3_evaluate, algo_toom3_interpolate, sv_subtract
*/
static void	sv_add(unsigned long base, t_sval *dst, const t_sval *x,
		       const t_sval *y)
{
  const t_sval	*big;
  const t_sval	*small;
  int		cmp;

  if (x->sign == y->sign)
    {
      big_natural_add(base, dst->s, big_natural_to_view_only(x->s),
		      big_natural_to_view_only(y->s));
      dst->sign = x->sign;
    }
  else
    {
      cmp = big_natural_view_compare(big_natural_to_view_only(x->s),
				     big_natural_to_view_only(y->s));
      big = (cmp >= 0) ? x : y;
      small = (cmp >= 0) ? y : x;
      big_natural_copy(dst->s, big_natural_to_view_only(big->s));
      big_natural_subtract(base, dst->s, big_natural_to_view_only(small->s));
      dst->sign = (cmp == 0) ? POSITIVE : big->sign;
    }
}

/*
** dst = x - y, signed: x plus the opposite of y.
**
** Called by: algo_toom3_evaluate, algo_toom3_interpolate
*/
static void	sv_subtract(unsigned long base, t_sval *dst, const t_sval *x,
			    const t_sval *y)
{
  t_sval	opposite;

  opposite = *y;
  opposite.sign = (y->sign == POSITIVE) ? NEGATIVE : POSITIVE;
  sv_add(base, dst, x, &opposite);
}

/*
** dst = x * f for f = 2, or x / f exactly for f = 2 or 3 (divide set):
** the magnitude only, the sign stays. In place when dst is x.
**
** Called by: algo_toom3_evaluate, algo_toom3_interpolate
*/
static void	sv_scale(unsigned long base, t_sval *dst, const t_sval *x,
			 int divide)
{
  if (divide != 0)
    big_natural_unscale(base, dst->s, (unsigned long)divide);
  else
    {
      big_natural_scale(base, dst->s, big_natural_to_view_only(x->s), 2);
      dst->sign = x->sign;
    }
}

/*
** The evaluation of one operand x at the 5 points, into v[0] to v[4]:
**   v[0] = x0, v[4] = x2, t->x1 = x1 (the three thirds, copied)
**   e = x0 + x2, then v[1] = e + x1 and v[2] = e - x1
**   e = 2 (v[2] + x2), then v[3] = e - x0
**
** Called by: algo_toom3_multiply
*/
static void	algo_toom3_evaluate(t_toom *t, t_sval *v,
				    t_big_natural_view_only x,
				    unsigned long base)
{
  sv_load(&v[0], big_natural_view_part(x, 0, t->k));
  sv_load(&t->x1, big_natural_view_part(x, t->k, t->k));
  sv_load(&v[4], big_natural_view_part(x, 2 * t->k, x.limb_count - 2 * t->k));
  sv_add(base, &t->e, &v[0], &v[4]);
  sv_add(base, &v[1], &t->e, &t->x1);
  sv_subtract(base, &v[2], &t->e, &t->x1);
  sv_add(base, &t->e, &v[2], &v[4]);
  sv_scale(base, &t->e, &t->e, 0);
  sv_subtract(base, &v[3], &t->e, &v[0]);
}

/*
** The interpolation (see 2. at the top), with w[5], w[6] and w[7] as
** the three more values; at the end R0 = w[0], R1 = w[1], R2 = w[2],
** R3 = w[5] and R4 = w[4]:
**   w5 = (w3 - w1) / 3      w6 = (w1 - w2) / 2      w7 = w2 - w0
**   w1 = (w7 - w5) / 2      w3 = 2 w4               w5 = w1 + w3
**   w1 = w7 + w6            w2 = w1 - w4            w1 = w6 - w5
**
** Called by: algo_toom3_multiply
*/
static void	algo_toom3_interpolate(t_sval *w, unsigned long base)
{
  sv_subtract(base, &w[5], &w[3], &w[1]);
  sv_scale(base, &w[5], &w[5], 3);
  sv_subtract(base, &w[6], &w[1], &w[2]);
  sv_scale(base, &w[6], &w[6], 2);
  sv_subtract(base, &w[7], &w[2], &w[0]);
  sv_subtract(base, &w[1], &w[7], &w[5]);
  sv_scale(base, &w[1], &w[1], 2);
  sv_scale(base, &w[3], &w[4], 0);
  sv_add(base, &w[5], &w[1], &w[3]);
  sv_add(base, &w[1], &w[7], &w[6]);
  sv_subtract(base, &w[2], &w[1], &w[4]);
  sv_subtract(base, &w[1], &w[6], &w[5]);
}

/*
** Gives a value the next len limbs of the work room.
**
** Called by: algo_toom3_cut
*/
static void	algo_toom3_take(t_sval *v, t_limb **next, size_t len)
{
  v->s.limbs = *next;
  v->s.limb_count = len;
  v->sign = POSITIVE;
  *next = *next + len;
}

/*
** Cuts the work room (see t_toom): the 10 values of the operands, x1 and
** e (k + 1 limbs each), the 8 values of the products (2k + 2 each), and
** the rest for the multiplications.
**
** Called by: algo_toom3_multiply
*/
static void	algo_toom3_cut(t_toom *t, t_multiplication m)
{
  t_limb	*next;
  size_t	i;

  next = m.scratch;
  i = 0;
  while (i < 5)
    {
      algo_toom3_take(&t->a[i], &next, t->k + 1);
      algo_toom3_take(&t->b[i], &next, t->k + 1);
      ++i;
    }
  algo_toom3_take(&t->x1, &next, t->k + 1);
  algo_toom3_take(&t->e, &next, t->k + 1);
  i = 0;
  while (i < 8)
    {
      algo_toom3_take(&t->w[i], &next, 2 * t->k + 2);
      ++i;
    }
  t->child.limb_base = m.limb_base;
  t->child.scratch = next;
}

/*
** The 5 multiplications r(p) = a(p) * b(p), one after the other in the
** same scratch: the magnitudes by big_integer_multiply_into, the sign apart
** (a zero
** product is positive).
**
** Called by: algo_toom3_multiply
*/
static void	algo_toom3_multiply_points(t_toom *t)
{
  t_big_natural_view_only	zero;
  size_t	i;

  zero.limbs = NULL;
  zero.limb_count = 0;
  i = 0;
  while (i < 5)
    {
      big_natural_fill_zero(t->w[i].s);
      big_integer_multiply_into(t->child, t->w[i].s,
				big_natural_to_view_only(t->a[i].s),
				big_natural_to_view_only(t->b[i].s));
      t->w[i].sign = (t->a[i].sign == t->b[i].sign) ? POSITIVE : NEGATIVE;
      if (big_natural_view_compare(big_natural_to_view_only(t->w[i].s),
				   zero) == 0)
	t->w[i].sign = POSITIVE;
      ++i;
    }
}

/*
** r = R0 + R1 X + R2 X^2 + R3 X^3 + R4 X^4, with X = B^k: each
** coefficient (all positive: they are those of the product of two
** positive polynomials) added into r, which is zero, at position i * k.
**
** Called by: algo_toom3_multiply
*/
static void	algo_toom3_assemble(const t_toom *t, t_big_natural r,
				    unsigned long base)
{
  const t_sval	*coefficient[5];
  size_t	i;

  coefficient[0] = &t->w[0];
  coefficient[1] = &t->w[1];
  coefficient[2] = &t->w[2];
  coefficient[3] = &t->w[5];
  coefficient[4] = &t->w[4];
  i = 0;
  while (i < 5)
    {
      BISTRO_ASSERT(coefficient[i]->sign == POSITIVE);
      big_natural_add_at(base, r, big_natural_to_view_only(coefficient[i]->s),
			 i * t->k);
      ++i;
    }
}

/*
** Whether Toom-3 suits a (la limbs) times b (lb limbs, lb <= la): b has
** at least ALGO_TOOM3_LIMBS limbs, and more than two of the thirds of a
** (k limbs each), so that its own last third is not empty. Whether it is
** on is g_algo_toom3.enabled (make TOOM=0).
**
** Called by: algo_toom3_multiply, the global g_algo_toom3
*/
t_bool		algo_toom3_fits(size_t la, size_t lb)
{
  size_t	k;
  t_bool	fits;

  k = (la + 2) / 3;
  fits = (lb >= ALGO_TOOM3_LIMBS && lb > 2 * k) ? TRUE : FALSE;
  return (fits);
}

/*
** The scratch limbs of one level of Toom-3 (see algo_toom3_cut), plus the
** largest need of its multiplications of k + 1 limbs, which run one
** after the other in the same room.
**
** Called by: the global g_algo_toom3
*/
size_t		algo_toom3_need(size_t la, size_t lb)
{
  size_t	k;
  size_t	need;

  (void)lb;
  k = (la + 2) / 3;
  need = 12 * (k + 1) + 8 * (2 * k + 2) + big_integer_multiply_need(k + 1,
								    k + 1);
  return (need);
}

/*
** r = a * b by Toom-3, for a the longer operand, when algo_toom3_fits: the
** work room is cut, both operands evaluated at the 5 points, the 5
** products made, the coefficients found, and added into r (set to zero,
** a.limb_count + b.limb_count limbs).
**
** Called by: algo_toom3_run
*/
void		algo_toom3_multiply(t_multiplication m, t_big_natural r,
				    t_big_natural_view_only a,
				    t_big_natural_view_only b)
{
  t_toom	t;

  BISTRO_ASSERT(algo_toom3_fits(a.limb_count, b.limb_count) == TRUE);
  BISTRO_ASSERT(r.limb_count == a.limb_count + b.limb_count);
  t.k = (a.limb_count + 2) / 3;
  algo_toom3_cut(&t, m);
  algo_toom3_evaluate(&t, t.a, a, m.limb_base);
  algo_toom3_evaluate(&t, t.b, b, m.limb_base);
  algo_toom3_multiply_points(&t);
  algo_toom3_interpolate(t.w, m.limb_base);
  algo_toom3_assemble(&t, r, m.limb_base);
}

/*
** Called by: the global g_algo_toom3
*/
static void	algo_toom3_run(const t_task *task)
{
  COUNT_TOOM3_RUN();
  algo_toom3_multiply(big_integer_multiply_context(task), task->result,
		      task->left, task->right);
}

const t_algorithm	g_algo_toom3 =
{
  "toom3",
  ALGO_TOOM3_ENABLED,
  &algo_toom3_fits,
  &algo_toom3_need,
  &algo_toom3_run
};

#if BISTRO_COUNTERS_ENABLED == 1

/*
** The count behind COUNT_TOOM3_RUN (big_integer_internal.h): the tests
** only.
*/
size_t		g_toom3_runs = 0;

#endif
