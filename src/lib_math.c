/*
** lib_math.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include "lib.h"
#include "debug.h"

/*
** Called by: algo_burnikel_ziegler_fits (algo_burnikel_ziegler.c),
**            algo_karatsuba_middle (algo_karatsuba.c),
**            algo_karatsuba_need (algo_karatsuba.c),
**            big_integer_init_zeros (big_integer_limbs.c),
**            big_integer_limbs_new (big_integer_limbs.c),
**            big_integer_multiply_need (operator_multiplication.c),
**            big_natural_view_compare (big_natural_ops.c),
**            blocks_need (operator_multiplication.c),
**            burnikel_ziegler_prepare (algo_burnikel_ziegler.c),
**            counter_create (counter.c), counter_reuse (counter.c),
**            eval_stack_init (eval_stack.c),
**            operator_addition_max_len (operator_addition.c)
*/
size_t		my_max_size(size_t a, size_t b)
{
  size_t	max;

  max = (a > b) ? a : b;
  return (max);
}

/*
** Called by: algo_schoolbook_columns_fit (algo_schoolbook.c),
**            big_integer_multiply_blocks (operator_multiplication.c),
**            big_integer_multiply_need (operator_multiplication.c),
**            parser_close (parser_rules.c),
**            repeated_subtraction_write (algo_repeated_subtraction.c)
*/
size_t		my_min_size(size_t a, size_t b)
{
  size_t	min;

  min = (a < b) ? a : b;
  return (min);
}

/*
** Like atoi, for a size_t: the value of the decimal digits of str, which
** my_str_is_decimal has already checked (for the size_read argument of
** the command line, not for the expression, whose numbers are written in
** the user's base). Unlike atoi, it refuses an overflow and returns
** FALSE: the value would wrap around (2^64 + 3 would read as 3). Only the
** conversion can tell, so this check stays here.
**
** Called by: parse_expr_len (bistro_run.c)
*/
t_bool		my_atoi_size(const char *str, size_t *number)
{
  size_t	i;
  size_t	digit;
  t_bool	ok;

  BISTRO_ASSERT(str != NULL && number != NULL
		&& my_str_is_decimal(str) == TRUE);
  i = 0;
  *number = 0;
  ok = TRUE;
  while (str[i] != '\0' && ok == TRUE)
    {
      digit = (size_t)(str[i] - '0');
      ok = (*number <= (MY_LARGEST_SIZE - digit) / 10) ? TRUE : FALSE;
      *number = (ok == TRUE) ? *number * 10 + digit : *number;
      ++i;
    }
  return (ok);
}

/*
** *sum = a + b when it fits in a size_t. Otherwise *sum is set to the
** largest size_t and the answer is FALSE: a size that does not fit stays
** too large for any allocation, instead of wrapping around to a small
** one (an allocation too small, then written past its end).
**
** Called by: big_integer_text_size (big_integer.c), lexer_pool_size (lexer.c)
*/
t_bool		my_add_size(size_t a, size_t b, size_t *sum)
{
  t_bool	fits;

  fits = (a <= MY_LARGEST_SIZE - b) ? TRUE : FALSE;
  *sum = (fits == TRUE) ? a + b : MY_LARGEST_SIZE;
  return (fits);
}

/*
** *product = a * b when it fits in a size_t; otherwise the largest size_t
** and FALSE, like my_add_size.
**
** Called by: big_integer_text_size (big_integer.c), xgrow (xlib.c),
**            xmalloc_array (xlib.c)
*/
t_bool		my_mul_size(size_t a, size_t b, size_t *product)
{
  t_bool	fits;

  fits = (b == 0 || a <= MY_LARGEST_SIZE / b) ? TRUE : FALSE;
  *product = (fits == TRUE) ? a * b : MY_LARGEST_SIZE;
  return (fits);
}
