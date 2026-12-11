/*
** big_integer_ops.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 12:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "debug.h"

/*
** Builds an operation: write into result the result of the operator
** applied to left and right. No allocation: the structure is returned by
** value.
**
** Called by: big_integer_apply
*/
static t_operation	operation_new(t_big_integer *result,
				      const t_big_integer *left,
				      const t_big_integer *right,
				      const t_operator *operator)
{
  t_operation	op;

  op.result = result;
  op.left = left;
  op.right = right;
  op.operator = operator;
  return (op);
}

/*
** An operation needs two operands in the same base, and a result that
** does not share its limbs with an operand: preparing the result would
** free them before they are read.
**
** Called by: operation_compute
*/
static t_bool	operation_is_valid(const t_operation *op)
{
  t_bool	valid;

  valid = (op->left->limb_base == op->right->limb_base
	   && op->result->abs.limbs != op->left->abs.limbs
	   && op->result->abs.limbs != op->right->abs.limbs) ? TRUE : FALSE;
  return (valid);
}

/*
** make NATIVE=1: both operands hold in one limb, so they are ordinary
** integers below the limb base B. Any result fits in an unsigned long
** (a sum is below 2 * B, a product below B * B), and in one or two
** limbs.
**
** Called by: operation_compute
*/
static t_bool	operation_is_native(const t_operation *op)
{
  t_bool	native;

  native = (ALGO_NATIVE_ENABLED == 1 && op->left->abs.limb_count == 1
	    && op->right->abs.limb_count == 1) ? TRUE : FALSE;
  return (native);
}

/*
** The sum of two signed one-limb numbers: a + b when the signs agree,
** otherwise the difference, with the sign of the larger.
**
** Called by: native_value
*/
static unsigned long	native_add(const t_operation *op, t_sign *sign)
{
  unsigned long		a;
  unsigned long		b;
  unsigned long		value;

  a = op->left->abs.limbs[0];
  b = op->right->abs.limbs[0];
  *sign = (a >= b || op->left->sign == op->right->sign)
    ? op->left->sign : op->right->sign;
  if (op->left->sign == op->right->sign)
    value = a + b;
  else
    value = (a >= b) ? a - b : b - a;
  return (value);
}

/*
** The absolute value and the sign of the result. Division truncates
** toward zero, the remainder has the sign of the dividend (C's rules,
** like the general algorithms); the divisor is never zero here.
**
** Called by: operation_compute_native
*/
static unsigned long	native_value(const t_operation *op, t_sign *sign)
{
  unsigned long		a;
  unsigned long		b;
  unsigned long		value;

  a = op->left->abs.limbs[0];
  b = op->right->abs.limbs[0];
  *sign = (op->left->sign == op->right->sign) ? POSITIVE : NEGATIVE;
  if (op->operator == &g_operator_addition)
    value = native_add(op, sign);
  else if (op->operator == &g_operator_multiplication)
    value = a * b;
  else if (op->operator == &g_operator_division)
    value = a / b;
  else
    {
      *sign = op->left->sign;
      value = a % b;
    }
  return (value);
}

/*
** The native result, written in one or two limbs.
**
** Called by: operation_compute
*/
static t_bool	operation_compute_native(const t_operation *op)
{
  unsigned long	value;
  t_sign	sign;
  t_bool	ok;
  t_big_integer		*r;

  r = op->result;
  value = native_value(op, &sign);
  ok = big_integer_init_zeros(r, (value >= r->limb_base) ? 2 : 1, sign);
  if (ok == TRUE)
    {
      r->abs.limbs[r->abs.limb_count - 1] = (t_limb)(value % r->limb_base);
      r->abs.limbs[0] = (t_limb)((r->abs.limb_count == 2) ? value / r->limb_base
			     : r->abs.limbs[0]);
      big_integer_trim_zeros(r);
    }
  return (ok);
}

/*
** The general way, for numbers of any length: prepare the result, write
** its limbs, remove the leading zeros.
**
** Called by: operation_compute
*/
static t_bool	operation_compute_general(const t_operation *op)
{
  t_bool	ok;

  ok = big_integer_init_zeros(op->result, op->operator->max_len(op),
			      op->operator->sign(op));
  if (ok == TRUE)
    ok = op->operator->write_limbs(op);
  if (ok == TRUE)
    big_integer_trim_zeros(op->result);
  return (ok);
}

/*
** The engine shared by every operation. The result takes the base of
** the operands, then is computed the native way when both hold in one
** limb (make NATIVE=1), the general way otherwise.
**
** Called by: big_integer_apply
*/
static t_bool	operation_compute(const t_operation *op)
{
  t_bool	ok;

  ok = FALSE;
  if (operation_is_valid(op) == TRUE)
    {
      big_integer_copy_base(op->result, op->left);
      ok = (operation_is_native(op) == TRUE) ? operation_compute_native(op)
	: operation_compute_general(op);
    }
  return (ok);
}

/*
** Applies an operator to two numbers: result = left <operator> right.
**
** Called by: big_integer_add, big_integer_divide_by, big_integer_multiply
*/
static t_bool	big_integer_apply(t_big_integer *result,
				  const t_big_integer *left,
				  const t_big_integer *right,
				  const t_operator *operator)
{
  t_operation	op;
  t_bool	ok;

  op = operation_new(result, left, right, operator);
  ok = operation_compute(&op);
  return (ok);
}

/*
** Called by: big_integer_subtract, the table g_eval_ops (bistro_eval.c)
*/
t_bool		big_integer_add(t_big_integer *sum,
				const t_big_integer *left,
				const t_big_integer *right)
{
  t_bool	ok;

  ok = big_integer_apply(sum, left, right, &g_operator_addition);
  return (ok);
}

/*
** minuend - subtrahend = minuend + (-subtrahend): the opposite of the
** subtrahend is a copy of its structure, which shares its limbs, so
** nothing is allocated.
**
** Called by: short_quotient_compute_remainder (algo_short_quotient.c),
**            short_quotient_correct (algo_short_quotient.c, as a callback),
**            the table g_eval_ops (bistro_eval.c)
*/
t_bool		big_integer_subtract(t_big_integer *difference,
				     const t_big_integer *minuend,
				     const t_big_integer *subtrahend)
{
  t_big_integer		opposite;
  t_bool	ok;

  opposite = *subtrahend;
  opposite.sign = (subtrahend->sign == POSITIVE) ? NEGATIVE : POSITIVE;
  ok = big_integer_add(difference, minuend, &opposite);
  return (ok);
}

/*
** |left| = |left| + |right| in left itself, when the sum surely fits:
** above the limbs of right, left has a limb below B - 1, where the carry
** stops at the latest (so left is also longer than right).
**
** Called by: big_integer_try_add_in_place
*/
static t_bool	big_integer_add_abs_in_place(t_big_integer *left,
					     const t_big_integer *right)
{
  size_t	pos;
  t_bool	fits;

  pos = right->abs.limb_count;
  while (pos < left->abs.limb_count
	 && big_integer_get_limb(left, pos) == left->limb_base - 1)
    ++pos;
  fits = (pos < left->abs.limb_count) ? TRUE : FALSE;
  if (fits == TRUE)
    {
      big_natural_add_in_place(left->limb_base, left->abs,
			       big_natural_to_view_only(right->abs));
    }
  return (fits);
}

/*
** |left| = |left| - |right| in left itself, when |left| >= |right|: the
** subtraction of natural numbers already works in place and stops as
** soon as nothing is borrowed; only leading zeros may remain.
**
** Called by: big_integer_try_add_in_place
*/
static t_bool	big_integer_subtract_abs_in_place(t_big_integer *left,
						  const t_big_integer *right)
{
  t_bool	fits;

  fits = (big_integer_compare_abs(left, right) >= 0) ? TRUE : FALSE;
  if (fits == TRUE)
    {
      big_natural_subtract(left->limb_base, left->abs,
			   big_natural_to_view_only(right->abs));
      big_integer_trim_zeros(left);
    }
  return (fits);
}

/*
** left = left + right, or left - right when subtract is TRUE, written in
** left itself when that is safe (see the two functions above): then only
** the limbs of right, and those the carry reaches, are touched, and "a
** million digits + 1" costs one limb instead of a million. Returns FALSE,
** and changes nothing, when it does not apply, numbers of different limb
** bases included (which the ordinary addition refuses too): the caller
** then computes the usual way. By the rule of signs, the same signs add
** the absolute values, and different signs subtract them.
**
** Called by: eval_stack_in_place (eval_stack.c)
*/
t_bool		big_integer_try_add_in_place(t_big_integer *left,
					     const t_big_integer *right,
					     t_bool subtract)
{
  t_sign	right_sign;
  t_bool	done;

  BISTRO_ASSERT(left != NULL && right != NULL && left != right);
  done = FALSE;
  if (left->limb_base == right->limb_base)
    {
      right_sign = right->sign;
      if (subtract == TRUE)
	right_sign = (right->sign == POSITIVE) ? NEGATIVE : POSITIVE;
      if (right_sign == left->sign)
	done = big_integer_add_abs_in_place(left, right);
      else
	done = big_integer_subtract_abs_in_place(left, right);
    }
  return (done);
}

/*
** Called by: algo_short_quotient_divide (algo_short_quotient.c),
**            the table g_eval_ops (bistro_eval.c)
*/
t_bool		big_integer_multiply(t_big_integer *product,
				     const t_big_integer *left,
				     const t_big_integer *right)
{
  t_bool	ok;

  ok = big_integer_apply(product, left, right, &g_operator_multiplication);
  return (ok);
}

/*
** The division and the modulo: nothing is computed for a zero divisor.
**
** Called by: big_integer_divide, big_integer_modulo
*/
static t_bool	big_integer_divide_by(t_big_integer *result,
				      const t_big_integer *dividend,
				      const t_big_integer *divisor,
				      const t_operator *operator)
{
  t_bool	ok;

  ok = FALSE;
  if (big_integer_is_zero(divisor) == FALSE)
    ok = big_integer_apply(result, dividend, divisor, operator);
  return (ok);
}

/*
** Division and modulo refuse a zero divisor before any computation.
**
** Called by: the table g_eval_ops (bistro_eval.c)
*/
t_bool		big_integer_divide(t_big_integer *quotient,
				   const t_big_integer *dividend,
				   const t_big_integer *divisor)
{
  return (big_integer_divide_by(quotient, dividend, divisor,
				&g_operator_division));
}

/*
** Called by: the table g_eval_ops (bistro_eval.c)
*/
t_bool		big_integer_modulo(t_big_integer *remainder,
				   const t_big_integer *dividend,
				   const t_big_integer *divisor)
{
  return (big_integer_divide_by(remainder, dividend, divisor,
				&g_operator_modulo));
}
