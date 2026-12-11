/*
** algo_karatsuba.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "debug.h"

/*
** Karatsuba's multiplication. With a = a1 * B^h + a0 and b = b1 * B^h
** + b0 (B the limb base, h the size of the low halves):
**
**   a * b = z2 * B^(2h) + (z1 - z2 - z0) * B^h + z0
**   z0 = a0 * b0    z2 = a1 * b1    z1 = (a0 + a1) * (b0 + b1)
**
** three multiplications of halves instead of four. Each of them is
** again a multiplication, done the same way down to ALGO_KARATSUBA_LIMBS
** limbs, where the schoolbook takes over. The recursion only depends on
** the size of the numbers, halved at each level.
**
** In every function, r is set to zero and has exactly a.limb_count +
** b.limb_count limbs, a is the longer operand, and m.scratch has the room
** computed by big_integer_multiply_need.
*/

/*
** s = x0 + x1: the sum of the two halves of x, cut at h limbs (the
** operands of the middle product).
**
** Called by: algo_karatsuba_middle
*/
static void	algo_karatsuba_sum_halves(unsigned long limb_base,
					  t_big_natural s,
					  t_big_natural_view_only x,
					  size_t h)
{
  big_natural_add(limb_base, s, big_natural_view_part(x, 0, h),
		  big_natural_view_part(x, h, x.limb_count - h));
}

/*
** The middle term: sa = a0 + a1 and sb = b0 + b1 in the scratch, then
** their product, minus z0 and z2 (already in the low and high parts of
** r), added into r at position h.
**
** Called by: algo_karatsuba_multiply
*/
static void	algo_karatsuba_middle(t_multiplication m, t_big_natural r,
				      t_big_natural_view_only a,
				      t_big_natural_view_only b)
{
  size_t		h;
  t_big_natural		sa;
  t_big_natural		sb;
  t_big_natural		mid;
  t_multiplication	child;

  h = a.limb_count / 2;
  sa.limbs = m.scratch;
  sa.limb_count = my_max_size(h, a.limb_count - h) + 1;
  sb.limbs = sa.limbs + sa.limb_count;
  sb.limb_count = my_max_size(h, b.limb_count - h) + 1;
  mid.limbs = sb.limbs + sb.limb_count;
  mid.limb_count = sa.limb_count + sb.limb_count;
  algo_karatsuba_sum_halves(m.limb_base, sa, a, h);
  algo_karatsuba_sum_halves(m.limb_base, sb, b, h);
  big_natural_fill_zero(mid);
  child.limb_base = m.limb_base;
  child.scratch = mid.limbs + mid.limb_count;
  big_integer_multiply_into(child, mid, big_natural_to_view_only(sa),
			    big_natural_to_view_only(sb));
  big_natural_subtract(m.limb_base, mid,
		       big_natural_part_view(r, 0, 2 * h));
  big_natural_subtract(m.limb_base, mid,
		       big_natural_part_view(r, 2 * h, r.limb_count - 2 * h));
  big_natural_add_at(m.limb_base, r, big_natural_to_view_only(mid), h);
}

/*
** Two operands of close sizes (b more than half of a): z0 into the low
** 2h limbs of r, z2 into the others, then the middle term.
**
** Called by: algo_karatsuba_run
*/
void	algo_karatsuba_multiply(t_multiplication m, t_big_natural r,
				t_big_natural_view_only a,
				t_big_natural_view_only b)
{
  size_t	h;

  h = a.limb_count / 2;
  BISTRO_ASSERT(b.limb_count > h);
  big_integer_multiply_into(m, big_natural_part(r, 0, 2 * h),
			    big_natural_view_part(a, 0, h),
			    big_natural_view_part(b, 0, h));
  big_integer_multiply_into(m,
			    big_natural_part(r, 2 * h, r.limb_count - 2 * h),
			    big_natural_view_part(a, h, a.limb_count - h),
			    big_natural_view_part(b, h, b.limb_count - h));
  algo_karatsuba_middle(m, r, a, b);
}

/*
** The scratch limbs of a balanced step of Karatsuba (n and m the longer
** and shorter lengths): the two sums of halves, their product, plus the
** largest need of the three multiplications, which run one after the
** other and reuse the same room.
**
** Called by: the global g_algo_karatsuba
*/
size_t	algo_karatsuba_need(size_t n, size_t m)
{
  size_t	sa;
  size_t	sb;
  size_t	need;

  sa = my_max_size(n / 2, n - n / 2) + 1;
  sb = my_max_size(n / 2, m - n / 2) + 1;
  need = my_max_size(big_integer_multiply_need(n / 2, n / 2),
		     big_integer_multiply_need(n - n / 2, m - n / 2));
  need = my_max_size(need, big_integer_multiply_need(sa, sb));
  need = need + 2 * (sa + sb);
  return (need);
}

/*
** Karatsuba suits two operands of close sizes (the shorter more than half
** of the longer), from ALGO_KARATSUBA_LIMBS limbs.
**
** Called by: the global g_algo_karatsuba
*/
static t_bool	algo_karatsuba_fits(size_t left_count, size_t right_count)
{
  t_bool	fits;

  fits = (right_count >= ALGO_KARATSUBA_LIMBS
	  && right_count > left_count / 2) ? TRUE : FALSE;
  return (fits);
}

/*
** Called by: the global g_algo_karatsuba
*/
static void	algo_karatsuba_run(const t_task *task)
{
  algo_karatsuba_multiply(big_integer_multiply_context(task), task->result,
			  task->left, task->right);
}

const t_algorithm	g_algo_karatsuba =
{
  "karatsuba",
  ALGO_KARATSUBA_ENABLED,
  &algo_karatsuba_fits,
  &algo_karatsuba_need,
  &algo_karatsuba_run
};
