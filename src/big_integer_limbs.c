/*
** big_integer_limbs.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <limits.h>
#include <stdlib.h>
#include "big_integer_internal.h"
#include "xlib.h"
#include "debug.h"

/*
** The limb base for a base of symbols symbols: the largest power
** B = symbols^k that fits in a t_limb and whose square fits in an
** unsigned long (see big_integer_internal.h). k goes into digits_per_limb.
**
** Called by: big_integer_notation_init (big_integer.c)
*/
unsigned long	big_integer_choose_limb_base(unsigned int symbols,
					     unsigned int *group)
{
  unsigned long	limb;
  unsigned int	k;

  BISTRO_ASSERT(symbols >= 2 && group != NULL);
  limb = symbols;
  k = 1;
  while (limb <= UINT_MAX / symbols
	 && limb * symbols <= LIMB_MAX_WIDE / (limb * symbols))
    {
      limb = limb * symbols;
      ++k;
    }
  *group = k;
  return (limb);
}

/*
** An array of len limbs (at least one), all zero.
**
** Called by: algo_burnikel_ziegler_3by2 (algo_burnikel_ziegler.c),
**            algo_repeated_subtraction_divide (algo_repeated_subtraction.c),
**            big_integer_init_zeros,
**            burnikel_ziegler_halves (algo_burnikel_ziegler.c),
**            burnikel_ziegler_prepare (algo_burnikel_ziegler.c),
**            division_init (algo_knuth.c),
**            operator_multiplication_write_limbs (operator_multiplication.c)
*/
t_limb		*big_integer_limbs_new(size_t len)
{
  t_big_natural	zero;

  zero.limb_count = my_max_size(len, 1);
  zero.limbs = xmalloc_array(zero.limb_count, sizeof(*zero.limbs));
  if (zero.limbs != NULL)
    big_natural_fill_zero(zero);
  return (zero.limbs);
}

/*
** Frees the limb array of the number, unless it is its own limb (make
** INLINE=1), which lives in the struct.
**
** Called by: big_integer_delete (big_integer.c), big_integer_init_zeros
*/
void		big_integer_limbs_free(t_big_integer *number)
{
  if (number->abs.limbs != &number->own_limb)
    xfree(number->abs.limbs);
  number->abs.limbs = NULL;
}

/*
** Sets the number to len zero limbs, with the given sign. Its array is
** reused if it has enough room (capacity), otherwise replaced. An
** operation calls it to prepare its result at the right size.
**
** Called by: big_integer_set_values (big_integer.c), big_integer_set_zero,
**            operation_compute_general (big_integer_ops.c),
**            operation_compute_native (big_integer_ops.c),
**            short_quotient_estimate (algo_short_quotient.c)
*/
t_bool		big_integer_init_zeros(t_big_integer *number, size_t len,
				       t_sign sign)
{
  size_t	i;

  BISTRO_ASSERT(number != NULL);
  i = 0;
  len = my_max_size(len, 1);
  if (number->limb_capacity < len)
    {
      big_integer_limbs_free(number);
      number->abs.limbs = big_integer_limbs_new(len);
      number->limb_capacity = (number->abs.limbs != NULL) ? len : 0;
    }
  while (number->abs.limbs != NULL && i < len)
    {
      number->abs.limbs[i] = 0;
      ++i;
    }
  number->sign = sign;
  number->abs.limb_count = (number->abs.limbs != NULL) ? len : 0;
  return ((number->abs.limbs != NULL) ? TRUE : FALSE);
}

/*
** Removes the leading zero limbs: 0 0 120 becomes 120, 0 0 0 becomes 0.
** Zero has no sign: -0 becomes 0.
**
** Called by: big_integer_set_values (big_integer.c),
**            big_integer_subtract_abs_in_place (big_integer_ops.c),
**            division_scale (algo_knuth.c),
**            operation_compute_general (big_integer_ops.c),
**            operation_compute_native (big_integer_ops.c),
**            remainder_push_limb (algo_knuth.c),
**            remainder_subtract_many (algo_knuth.c),
**            remainder_subtract_one (algo_knuth.c),
**            remainder_unscale_into (algo_knuth.c),
**            short_quotient_estimate (algo_short_quotient.c)
*/
void		big_integer_trim_zeros(t_big_integer *number)
{
  size_t	lead_zeros;
  size_t	i;

  lead_zeros = 0;
  i = 0;
  while (lead_zeros + 1 < number->abs.limb_count
	 && number->abs.limbs[lead_zeros] == 0)
    ++lead_zeros;
  while (lead_zeros > 0 && i + lead_zeros < number->abs.limb_count)
    {
      number->abs.limbs[i] = number->abs.limbs[i + lead_zeros];
      ++i;
    }
  number->abs.limb_count = number->abs.limb_count - lead_zeros;
  if (number->abs.limb_count == 1 && number->abs.limbs[0] == 0)
    number->sign = POSITIVE;
}

/*
** The limb at position pos, counting from the units (pos = 0). Beyond
** the number, the limbs are 0.
**
** Called by: algo_knuth_divide (algo_knuth.c),
**            big_integer_add_abs_in_place (big_integer_ops.c),
**            division_scale (algo_knuth.c), remainder_estimate (algo_knuth.c),
**            remainder_subtract_many (algo_knuth.c),
**            remainder_subtract_one (algo_knuth.c),
**            remainder_unscale_into (algo_knuth.c),
**            short_quotient_write (algo_short_quotient.c)
*/
unsigned long	big_integer_get_limb(const t_big_integer *number, size_t pos)
{
  unsigned long	value;

  BISTRO_ASSERT(number != NULL);
  value = (pos < number->abs.limb_count)
      ? number->abs.limbs[number->abs.limb_count - 1 - pos] : 0;
  return (value);
}

/*
** Called by: algo_knuth_divide (algo_knuth.c),
**            burnikel_ziegler_finish (algo_burnikel_ziegler.c),
**            division_scale (algo_knuth.c),
**            remainder_subtract_many (algo_knuth.c),
**            remainder_subtract_one (algo_knuth.c),
**            remainder_unscale_into (algo_knuth.c),
**            repeated_subtraction_write (algo_repeated_subtraction.c),
**            short_quotient_write (algo_short_quotient.c)
*/
void		big_integer_set_limb(t_big_integer *number, size_t pos,
				     unsigned long value)
{
  BISTRO_ASSERT(value < number->limb_base);
  if (pos < number->abs.limb_count)
    number->abs.limbs[number->abs.limb_count - 1 - pos] = (t_limb)value;
}

/*
** Sets the number to zero, with room for one limb: false if that room
** cannot be allocated.
**
** Called by: eval_stack_operand_new (eval_stack.c)
*/
t_bool		big_integer_set_zero(t_big_integer *number)
{
  t_bool	ok;

  ok = big_integer_init_zeros(number, 1, POSITIVE);
  return (ok);
}

/*
** A number of one limb, read as a small value: its sign and its limb.
** False, and nothing read, for a longer number.
**
** Called by: eval_stack_value_of (eval_stack.c)
*/
t_bool		big_integer_get_small(const t_big_integer *number, t_sign *sign,
				      t_limb *limb)
{
  t_bool	small;

  small = (number->abs.limb_count == 1) ? TRUE : FALSE;
  if (small == TRUE)
    {
      *sign = number->sign;
      *limb = number->abs.limbs[0];
    }
  return (small);
}

/*
** Sets the number to a small value, in place: it must already have room
** for one limb (big_integer_set_zero), so nothing is allocated. Zero is
** positive.
**
** Called by: eval_stack_lend (eval_stack.c),
**            eval_stack_take_result (eval_stack.c)
*/
void		big_integer_set_small(t_big_integer *number, t_sign sign,
				      t_limb limb)
{
  BISTRO_ASSERT(number != NULL && number->limb_capacity >= 1
		&& limb < number->limb_base);
  number->abs.limb_count = 1;
  number->abs.limbs[0] = limb;
  number->sign = (limb == 0) ? POSITIVE : sign;
}

/*
** Compares |left| and |right|: -1, 0 or 1. Comparing the absolute values
** of two integers is comparing two natural numbers.
**
** Called by: big_integer_subtract_abs_in_place (big_integer_ops.c),
**            operator_addition_sign (operator_addition.c),
**            remainder_reduce (algo_knuth.c),
**            short_quotient_correct (algo_short_quotient.c)
*/
int		big_integer_compare_abs(const t_big_integer *left,
					const t_big_integer *right)
{
  int		cmp;

  cmp = big_natural_view_compare(big_natural_to_view_only(left->abs),
				 big_natural_to_view_only(right->abs));
  return (cmp);
}

/*
** Called by: algo_burnikel_ziegler_divide (algo_burnikel_ziegler.c),
**            algo_knuth_divide (algo_knuth.c),
**            big_integer_divide_by (big_integer_ops.c), big_integer_negate,
**            bistro_eval_divisor_ok (bistro_eval.c)
*/
t_bool		big_integer_is_zero(const t_big_integer *number)
{
  t_bool	zero;

  zero = (number->abs.limb_count == 1 && number->abs.limbs[0] == 0) ? TRUE
      : FALSE;
  return (zero);
}

/*
** -x in place: the sign flips, except for zero, which has none. The
** unary minus of the stack evaluation (EVAL=rpn and EVAL=stream).
**
** Called by: eval_stack_negate (eval_stack.c)
*/
void		big_integer_negate(t_big_integer *number)
{
  if (big_integer_is_zero(number) == FALSE)
    number->sign = (number->sign == POSITIVE) ? NEGATIVE : POSITIVE;
}

/*
** A number that is a view on existing limbs, without copying them: the
** window limbs, of base limb_base, positive. It owns nothing (no own
** limb, no recycler link): the algorithms lend it their scratch memory.
**
** Called by: burnikel_ziegler_view (algo_burnikel_ziegler.c),
**            division_view (algo_knuth.c),
**            short_quotient_top (algo_short_quotient.c)
*/
void		big_integer_view(t_big_integer *view, t_big_natural limbs,
				 unsigned long limb_base)
{
  view->abs = limbs;
  view->limb_capacity = limbs.limb_count;
  view->sign = POSITIVE;
  view->own_limb = 0;
  view->limb_base = limb_base;
  view->recycler_link = NULL;
}
