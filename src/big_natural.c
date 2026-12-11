/*
** big_natural.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "debug.h"

/*
** Operations on pieces of limb arrays (see t_big_natural_view_only and
** t_big_natural in
** big_integer_internal.h), for Karatsuba's algorithm: cutting, adding,
** subtracting, without copying and without allocating.
*/

/*
** The limb at position pos (from the units), 0 beyond the piece.
**
** Called by: big_natural_add (big_natural_ops.c),
**            big_natural_add_at (big_natural_ops.c),
**            big_natural_add_in_place (big_natural_ops.c),
**            big_natural_copy (big_natural_ops.c),
**            big_natural_scale (big_natural_ops.c),
**            big_natural_subtract (big_natural_ops.c),
**            big_natural_view_compare (big_natural_ops.c),
**            burnikel_ziegler_finish (algo_burnikel_ziegler.c)
*/
unsigned long	big_natural_view_limb(t_big_natural_view_only s, size_t pos)
{
  unsigned long	value;

  value = (pos < s.limb_count) ? s.limbs[s.limb_count - 1 - pos] : 0;
  return (value);
}

/*
** The len limbs of s from position from (counted from the units).
**
** Called by: algo_karatsuba_multiply (algo_karatsuba.c),
**            algo_karatsuba_sum_halves (algo_karatsuba.c),
**            algo_toom3_evaluate (algo_toom3.c),
**            big_integer_multiply_blocks (operator_multiplication.c)
*/
t_big_natural_view_only		big_natural_view_part(t_big_natural_view_only s,
						      size_t from, size_t len)
{
  t_big_natural_view_only	part;

  BISTRO_ASSERT(from + len <= s.limb_count);
  part.limbs = s.limbs + (s.limb_count - from - len);
  part.limb_count = len;
  return (part);
}

/*
** Called by: algo_karatsuba_multiply (algo_karatsuba.c), big_natural_part_view,
**            burnikel_ziegler_base (algo_burnikel_ziegler.c),
**            burnikel_ziegler_blocks (algo_burnikel_ziegler.c),
**            burnikel_ziegler_correct (algo_burnikel_ziegler.c),
**            burnikel_ziegler_estimate (algo_burnikel_ziegler.c),
**            burnikel_ziegler_finish (algo_burnikel_ziegler.c),
**            burnikel_ziegler_halves (algo_burnikel_ziegler.c),
**            burnikel_ziegler_join (algo_burnikel_ziegler.c),
**            burnikel_ziegler_prepare (algo_burnikel_ziegler.c),
**            burnikel_ziegler_quarters (algo_burnikel_ziegler.c),
**            burnikel_ziegler_store (algo_burnikel_ziegler.c)
*/
t_big_natural		big_natural_part(t_big_natural s, size_t from,
					 size_t len)
{
  t_big_natural	part;

  BISTRO_ASSERT(from + len <= s.limb_count);
  part.limbs = s.limbs + (s.limb_count - from - len);
  part.limb_count = len;
  return (part);
}

/*
** Called by: algo_karatsuba_middle (algo_karatsuba.c),
**            algo_repeated_subtraction_divide (algo_repeated_subtraction.c),
**            algo_toom3_assemble (algo_toom3.c),
**            algo_toom3_multiply_points (algo_toom3.c),
**            big_integer_add_abs_in_place (big_integer_ops.c),
**            big_integer_compare_abs (big_integer_limbs.c),
**            big_integer_multiply_blocks (operator_multiplication.c),
**            big_integer_subtract_abs_in_place (big_integer_ops.c),
**            big_natural_part_view,
**            burnikel_ziegler_correct (algo_burnikel_ziegler.c),
**            burnikel_ziegler_finish (algo_burnikel_ziegler.c),
**            operator_addition_write_limbs (operator_addition.c),
**            sv_add (algo_toom3.c), sv_scale (algo_toom3.c)
*/
t_big_natural_view_only		big_natural_to_view_only(t_big_natural s)
{
  t_big_natural_view_only	slice;

  slice.limbs = s.limbs;
  slice.limb_count = s.limb_count;
  return (slice);
}

/*
** The part of s of count limbs from the limb from (counted from the
** units), read only: big_natural_part, then big_natural_to_view_only.
**
** Called by: algo_karatsuba_middle (algo_karatsuba.c),
**            burnikel_ziegler_blocks (algo_burnikel_ziegler.c),
**            burnikel_ziegler_correct (algo_burnikel_ziegler.c),
**            burnikel_ziegler_estimate (algo_burnikel_ziegler.c),
**            burnikel_ziegler_halves (algo_burnikel_ziegler.c),
**            burnikel_ziegler_join (algo_burnikel_ziegler.c),
**            burnikel_ziegler_quarters (algo_burnikel_ziegler.c),
**            burnikel_ziegler_store (algo_burnikel_ziegler.c),
**            repeated_subtraction_write (algo_repeated_subtraction.c)
*/
t_big_natural_view_only		big_natural_part_view(t_big_natural s,
						      size_t from,
						      size_t count)
{
  t_big_natural_view_only	part;

  part = big_natural_to_view_only(big_natural_part(s, from, count));
  return (part);
}

/*
** Called by: algo_karatsuba_middle (algo_karatsuba.c),
**            algo_toom3_multiply_points (algo_toom3.c),
**            big_integer_limbs_new (big_integer_limbs.c),
**            big_integer_multiply_blocks (operator_multiplication.c),
**            burnikel_ziegler_base (algo_burnikel_ziegler.c),
**            burnikel_ziegler_correct (algo_burnikel_ziegler.c)
*/
void		big_natural_fill_zero(t_big_natural s)
{
  size_t	i;

  i = 0;
  while (i < s.limb_count)
    {
      s.limbs[i] = 0;
      ++i;
    }
}
