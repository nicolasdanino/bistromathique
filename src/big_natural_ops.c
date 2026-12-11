/*
** big_natural_ops.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sun Sep 27 22:30:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "debug.h"

/*
** The operations on pieces of limb arrays (t_big_natural_view_only,
** t_big_natural, see
** big_integer_internal.h): stored most significant limb first like a number, a
** position counting from the units. Adding and subtracting serve
** Karatsuba; copying, comparing, scaling by a small factor and filling
** serve Burnikel-Ziegler's division (algo_burnikel_ziegler.c).
*/

/*
** sum = left + right, over all the limbs of sum (one more than the longer
** of left and right is enough: a sum has at most one limb more). Two
** limbs and a carry make less than 2B: comparing their sum with B gives
** the carry, and subtracting B the limb, with no division.
**
** Called by: algo_karatsuba_sum_halves (algo_karatsuba.c),
**            operator_addition_write_limbs (operator_addition.c),
**            sv_add (algo_toom3.c)
*/
void		big_natural_add(unsigned long base, t_big_natural sum,
				t_big_natural_view_only left,
				t_big_natural_view_only right)
{
  size_t	pos;
  unsigned long	limb_sum;
  unsigned long	carry;

  pos = 0;
  carry = 0;
  while (pos < sum.limb_count)
    {
      limb_sum = carry + big_natural_view_limb(left, pos)
	+ big_natural_view_limb(right, pos);
      carry = (limb_sum >= base) ? 1 : 0;
      sum.limbs[sum.limb_count - 1 - pos] = (t_limb)(limb_sum - carry * base);
      ++pos;
    }
  BISTRO_ASSERT(carry == 0);
}

/*
** augend = augend + addend, in the augend itself (the number added to),
** knowing that the sum fits in it: the caller checks that the carry
** stops inside it. Stops as soon as the addend is used up and nothing is
** carried any more, so a small addend costs a few limbs, whatever the
** length of the augend.
**
** Called by: big_integer_add_abs_in_place (big_integer_ops.c)
*/
void		big_natural_add_in_place(unsigned long base,
					 t_big_natural augend,
					 t_big_natural_view_only addend)
{
  size_t	pos;
  unsigned long	limb_sum;
  unsigned long	carry;

  pos = 0;
  carry = 0;
  while (pos < augend.limb_count && (pos < addend.limb_count || carry > 0))
    {
      limb_sum = augend.limbs[augend.limb_count - 1 - pos]
	+ big_natural_view_limb(addend, pos) + carry;
      carry = (limb_sum >= base) ? 1 : 0;
      augend.limbs[augend.limb_count - 1 - pos]
	= (t_limb)(limb_sum - carry * base);
      ++pos;
    }
  BISTRO_ASSERT(carry == 0);
}

/*
** minuend = minuend - subtrahend, in the minuend itself, which becomes the
** difference; the minuend must be the larger. Stops as soon as the
** subtrahend is used up and nothing is borrowed any more.
**
** Called by: algo_karatsuba_middle (algo_karatsuba.c),
**            algo_repeated_subtraction_divide (algo_repeated_subtraction.c),
**            big_integer_subtract_abs_in_place (big_integer_ops.c),
**            burnikel_ziegler_correct (algo_burnikel_ziegler.c),
**            operator_addition_write_limbs (operator_addition.c),
**            sv_add (algo_toom3.c)
*/
void		big_natural_subtract(unsigned long base, t_big_natural minuend,
				     t_big_natural_view_only subtrahend)
{
  size_t	pos;
  unsigned long	from;
  unsigned long	taken;
  unsigned long	borrow;

  pos = 0;
  borrow = 0;
  while (pos < minuend.limb_count
	 && (pos < subtrahend.limb_count || borrow > 0))
    {
      from = minuend.limbs[minuend.limb_count - 1 - pos];
      taken = big_natural_view_limb(subtrahend, pos) + borrow;
      minuend.limbs[minuend.limb_count - 1 - pos] = (t_limb)((from >= taken)
					      ? from - taken
					      : from + base - taken);
      borrow = (from >= taken) ? 0 : 1;
      ++pos;
    }
  BISTRO_ASSERT(borrow == 0);
}

/*
** dst = dst + src shifted by shift positions, knowing that the sum fits
** in dst: stops as soon as src is used up and nothing is carried.
**
** Called by: algo_karatsuba_middle (algo_karatsuba.c),
**            algo_toom3_assemble (algo_toom3.c),
**            big_integer_multiply_blocks (operator_multiplication.c),
**            burnikel_ziegler_correct (algo_burnikel_ziegler.c),
**            burnikel_ziegler_estimate (algo_burnikel_ziegler.c)
*/
void		big_natural_add_at(unsigned long base, t_big_natural dst,
				   t_big_natural_view_only src,
				   size_t shift)
{
  size_t	pos;
  unsigned long	carry;
  t_limb	*limb;

  pos = 0;
  carry = 0;
  while (shift + pos < dst.limb_count && (pos < src.limb_count || carry > 0))
    {
      limb = &dst.limbs[dst.limb_count - 1 - shift - pos];
      carry = carry + *limb + big_natural_view_limb(src, pos);
      *limb = (t_limb)((carry >= base) ? carry - base : carry);
      carry = (carry >= base) ? 1 : 0;
      ++pos;
    }
  BISTRO_ASSERT(carry == 0);
}

/*
** dst = src, over all the limbs of dst: the limbs of src are copied at
** the bottom (the units), and the limbs above them are set to zero. src
** must fit in dst.
**
** Called by: algo_repeated_subtraction_divide (algo_repeated_subtraction.c),
**            burnikel_ziegler_blocks (algo_burnikel_ziegler.c),
**            burnikel_ziegler_estimate (algo_burnikel_ziegler.c),
**            burnikel_ziegler_halves (algo_burnikel_ziegler.c),
**            burnikel_ziegler_join (algo_burnikel_ziegler.c),
**            burnikel_ziegler_quarters (algo_burnikel_ziegler.c),
**            burnikel_ziegler_store (algo_burnikel_ziegler.c),
**            operator_addition_write_limbs (operator_addition.c),
**            repeated_subtraction_write (algo_repeated_subtraction.c),
**            sv_add (algo_toom3.c), sv_load (algo_toom3.c)
*/
void		big_natural_copy(t_big_natural dst, t_big_natural_view_only src)
{
  size_t	pos;

  BISTRO_ASSERT(src.limb_count <= dst.limb_count);
  pos = 0;
  while (pos < dst.limb_count)
    {
      dst.limbs[dst.limb_count - 1 - pos] = (t_limb)big_natural_view_limb(src,
									  pos);
      ++pos;
    }
}

/*
** Compares the values of two pieces, whatever their lengths (a missing
** limb counts as a zero): -1, 0 or 1, like big_integer_compare_abs. From the
** most
** significant limb down, the first limb that differs decides.
**
** Called by: algo_repeated_subtraction_divide (algo_repeated_subtraction.c),
**            algo_toom3_multiply_points (algo_toom3.c),
**            big_integer_compare_abs (big_integer_limbs.c),
**            burnikel_ziegler_correct (algo_burnikel_ziegler.c),
**            burnikel_ziegler_estimate (algo_burnikel_ziegler.c),
**            operator_addition_write_limbs (operator_addition.c),
**            sv_add (algo_toom3.c)
*/
int		big_natural_view_compare(t_big_natural_view_only a,
					 t_big_natural_view_only b)
{
  size_t	pos;
  int		cmp;

  pos = my_max_size(a.limb_count, b.limb_count);
  cmp = 0;
  while (cmp == 0 && pos > 0)
    {
      --pos;
      if (big_natural_view_limb(a, pos) != big_natural_view_limb(b, pos))
	{
	  cmp = (big_natural_view_limb(a, pos) > big_natural_view_limb(b, pos))
	    ? 1 : -1;
	}
    }
  return (cmp);
}

/*
** dst = src * f, for a small factor f below the limb base B, over all
** the limbs of dst (the product has one limb more than src at most, and
** must fit). Each limb times f plus the carry stays below B * B.
**
** Called by: burnikel_ziegler_prepare (algo_burnikel_ziegler.c),
**            sv_scale (algo_toom3.c)
*/
void		big_natural_scale(unsigned long base, t_big_natural dst,
				  t_big_natural_view_only src,
				  unsigned long f)
{
  size_t	pos;
  unsigned long	carry;

  pos = 0;
  carry = 0;
  while (pos < dst.limb_count)
    {
      carry = carry + big_natural_view_limb(src, pos) * f;
      dst.limbs[dst.limb_count - 1 - pos] = (t_limb)(carry % base);
      carry = carry / base;
      ++pos;
    }
  BISTRO_ASSERT(carry == 0);
}

/*
** s = s / f, in place, for a small factor f below B that divides s
** exactly: from the most significant limb down, like a division by a
** one-digit number, each limb with the remainder of the one above.
**
** Called by: burnikel_ziegler_finish (algo_burnikel_ziegler.c),
**            sv_scale (algo_toom3.c)
*/
void		big_natural_unscale(unsigned long base, t_big_natural s,
				    unsigned long f)
{
  size_t	i;
  unsigned long	carry;
  unsigned long	current;

  i = 0;
  carry = 0;
  while (i < s.limb_count)
    {
      current = carry * base + s.limbs[i];
      s.limbs[i] = (t_limb)(current / f);
      carry = current % f;
      ++i;
    }
  BISTRO_ASSERT(carry == 0);
}

/*
** Sets every limb of s to B - 1: the largest value of its length (the
** estimate of a quotient that would not fit, see algo_burnikel_ziegler_3by2).
**
** Called by: burnikel_ziegler_estimate (algo_burnikel_ziegler.c)
*/
void		big_natural_fill_max(unsigned long base, t_big_natural s)
{
  size_t	i;

  i = 0;
  while (i < s.limb_count)
    {
      s.limbs[i] = (t_limb)(base - 1);
      ++i;
    }
}
