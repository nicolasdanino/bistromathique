/*
** operator_addition.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 12:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"

/*
** The addition of two integers, by the rule of signs: it comes down to a
** single operation on their absolute values, two natural numbers.
**
**   12 + 7       |12| + |7| = 19   +
**   -12 + -7     |12| + |7| = 19   -
**   12 + -7      |12| - |7| = 5    + (the sign of the larger)
**   -12 + 7      |12| - |7| = 5    - (the sign of the larger)
**
** A subtraction of natural numbers only exists when the first is the
** larger: the smaller is always taken from the larger. (The subtraction
** of integers is a - b = a + (-b): it lands in the same table.)
*/

/*
** Called by: the global g_operator_addition
*/
static size_t	operator_addition_max_len(const t_operation *op)
{
  size_t	size;

  size = my_max_size(op->left->abs.limb_count, op->right->abs.limb_count) + 1;
  return (size);
}

/*
** Called by: the global g_operator_addition
*/
static t_sign	operator_addition_sign(const t_operation *op)
{
  t_sign	sign;

  sign = (big_integer_compare_abs(op->left, op->right) >= 0)
    ? op->left->sign : op->right->sign;
  return (sign);
}

/*
** The limbs of the result: |left| + |right| when the signs agree, the
** larger absolute value minus the smaller otherwise.
**
** Called by: the global g_operator_addition
*/
static t_bool	operator_addition_write_limbs(const t_operation *op)
{
  t_big_natural_view_only	larger;
  t_big_natural_view_only	smaller;
  unsigned long			base;

  base = op->result->limb_base;
  larger = big_natural_to_view_only(op->left->abs);
  smaller = big_natural_to_view_only(op->right->abs);
  if (big_natural_view_compare(larger, smaller) < 0)
    {
      larger = big_natural_to_view_only(op->right->abs);
      smaller = big_natural_to_view_only(op->left->abs);
    }
  if (op->left->sign == op->right->sign)
    big_natural_add(base, op->result->abs, larger, smaller);
  else
    {
      big_natural_copy(op->result->abs, larger);
      big_natural_subtract(base, op->result->abs, smaller);
    }
  return (TRUE);
}

const t_operator	g_operator_addition =
{
  &operator_addition_max_len,
  &operator_addition_sign,
  &operator_addition_write_limbs
};
