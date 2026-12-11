/*
** operator_division.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "xlib.h"
#include "debug.h"

#if defined(USE_DISPATCH_TABLE)

/*
** The algorithms of division, in their order of preference; Knuth's comes
** last and fits everything.
*/
static const t_division_algorithm	*const g_division[] =
{
  &g_algo_repeated_subtraction,
  &g_algo_short_quotient,
  &g_algo_burnikel_ziegler,
  &g_algo_knuth
};

/*
** make DISPATCH=table: the first algorithm of the table that is enabled
** and fits the task.
**
** Called by: big_integer_divide_into
*/
const t_division_algorithm	*big_integer_divide_choose(const t_division_task
							    *task)
{
  size_t	i;

  i = 0;
  while (g_division[i]->enabled == FALSE
	 || g_division[i]->fits(task) == FALSE)
    ++i;
  return (g_division[i]);
}

#else

/*
** make DISPATCH=if (the default): the same order of preference, written
** as a chain of if; Knuth's comes last and fits everything.
**
** Called by: big_integer_divide_into
*/
const t_division_algorithm	*big_integer_divide_choose(const t_division_task
							    *task)
{
  const t_division_algorithm	*chosen;

  if (g_algo_repeated_subtraction.enabled == TRUE
      && g_algo_repeated_subtraction.fits(task) == TRUE)
    chosen = &g_algo_repeated_subtraction;
  else if (g_algo_short_quotient.enabled == TRUE
	   && g_algo_short_quotient.fits(task) == TRUE)
    chosen = &g_algo_short_quotient;
  else if (g_algo_burnikel_ziegler.enabled == TRUE
	   && g_algo_burnikel_ziegler.fits(task) == TRUE)
    chosen = &g_algo_burnikel_ziegler;
  else
    chosen = &g_algo_knuth;
  return (chosen);
}

#endif

/*
** The division of the operators, with the contract of algo_knuth_divide,
** by the algorithm big_integer_divide_choose picks for the task.
**
** Called by: operator_division_write_limbs, operator_modulo_write_limbs,
**            short_quotient_estimate (algo_short_quotient.c)
*/
t_bool		big_integer_divide_into(const t_big_integer *dividend,
					const t_big_integer *divisor,
					t_big_integer *quotient,
					t_big_integer *remainder)
{
  t_division_task	task;

  task.dividend = dividend;
  task.divisor = divisor;
  task.quotient = quotient;
  task.remainder = remainder;
  return (big_integer_divide_choose(&task)->run(&task));
}

/*
** Called by: the global g_operator_division
*/
static size_t	operator_division_max_len(const t_operation *op)
{
  size_t	len;

  len = op->left->abs.limb_count;
  return (len);
}


/*
** Called by: the global g_operator_division
*/
static t_bool	operator_division_write_limbs(const t_operation *op)
{
  t_bool	ok;

  ok = big_integer_divide_into(op->left, op->right, op->result, NULL);
  return (ok);
}

const t_operator	g_operator_division =
{
  &operator_division_max_len,
  &operator_sign_of_product,
  &operator_division_write_limbs
};

/*
** The modulo operator: the remainder of the integer division. It has at
** most as many digits as the divisor, and the sign of the dividend: -7 %
** 2 = -1, 7 % -2 = 1.
*/

/*
** Called by: the global g_operator_modulo
*/
static size_t	operator_modulo_max_len(const t_operation *op)
{
  size_t	len;

  len = op->right->abs.limb_count;
  return (len);
}

/*
** Called by: the global g_operator_modulo
*/
static t_sign	operator_modulo_sign(const t_operation *op)
{
  t_sign	sign;

  sign = op->left->sign;
  return (sign);
}

/*
** Called by: the global g_operator_modulo
*/
static t_bool	operator_modulo_write_limbs(const t_operation *op)
{
  t_bool	ok;

  ok = big_integer_divide_into(op->left, op->right, NULL, op->result);
  return (ok);
}

const t_operator	g_operator_modulo =
{
  &operator_modulo_max_len,
  &operator_modulo_sign,
  &operator_modulo_write_limbs
};
