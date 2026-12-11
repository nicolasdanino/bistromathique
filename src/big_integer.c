/*
** big_integer.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <stddef.h>
#include <stdlib.h>
#include "big_integer_internal.h"
#include "xlib.h"
#include "debug.h"

/*
** An empty number, with no base yet (0): the caller gives it one
** (big_integer_set_base, big_integer_new_values, or an operation, which gives
** its
** result the base of its operands). No base is assumed here. With
** make INLINE=1, it starts with its own limb as its array (room for one
** limb, allocated with the struct); otherwise with no array at all.
**
** Called by: big_integer_new_values, bistro_big_integer_get (bistro_eval.c),
**            short_quotient_new (algo_short_quotient.c)
*/
t_big_integer		*big_integer_new_empty(void)
{
  t_big_integer		*number;

  number = xmalloc(sizeof(*number));
  if (number != NULL)
    {
      number->own_limb = 0;
      number->abs.limbs = (BIG_INTEGER_INLINE_ENABLED == 1) ? &number->own_limb
	  : NULL;
      number->abs.limb_count = 0;
      number->limb_capacity = (BIG_INTEGER_INLINE_ENABLED == 1) ? 1 : 0;
      number->sign = POSITIVE;
      number->limb_base = 0;
      number->recycler_link = NULL;
    }
  return (number);
}

/*
** Describes the user's base once (see t_notation in big_integer.h): its
** symbols,
** their values, and the limb base computed from their number.
**
** Called by: bistro_eval (bistro_eval.c)
*/
void		big_integer_notation_init(t_notation *notation,
					  const char *text,
					  const unsigned char *digit_of)
{
  BISTRO_ASSERT(notation != NULL && text != NULL);
  notation->symbols = text;
  notation->digit_of = digit_of;
  notation->symbol_count = (unsigned int)my_strlen(text);
  notation->limb_base = big_integer_choose_limb_base(notation->symbol_count,
						&notation->digits_per_limb);
}

/*
** Gives the number the limb base of the notation: k digits per limb, and
** B = b^k.
**
** Called by: big_integer_set_values, bistro_big_integer_get (bistro_eval.c)
*/
void		big_integer_set_base(t_big_integer *number,
				     const t_notation *notation)
{
  number->limb_base = notation->limb_base;
}

/*
** Gives the number the limb base of another number: the result of an
** operation takes the one of its operands.
**
** Called by: operation_compute (big_integer_ops.c),
**            short_quotient_new (algo_short_quotient.c)
*/
void		big_integer_copy_base(t_big_integer *number,
				      const t_big_integer *model)
{
  number->limb_base = model->limb_base;
}

/*
** Groups the len digits of text into the limbs, k by k from the units:
** the most significant limb takes what is left (1 to k digits). Each
** digit is read through the values table. Returns FALSE if a character
** is not a digit of the base.
**
** Called by: big_integer_set_values
*/
static t_bool	big_integer_read_limbs(t_big_integer *number, const char *text,
				       size_t len,
				       const t_notation *notation)
{
  size_t	i;
  size_t	limb;
  size_t	left;
  unsigned long	value;

  i = 0;
  limb = 0;
  value = 0;
  left = len - (number->abs.limb_count - 1) * notation->digits_per_limb;
  while (i < len
	 && notation->digit_of[(unsigned char)text[i]] < notation->symbol_count)
    {
      value = value * notation->symbol_count
	+ notation->digit_of[(unsigned char)text[i]];
      ++i;
      --left;
      if (left == 0)
	{
	  number->abs.limbs[limb] = (t_limb)value;
	  ++limb;
	  value = 0;
	  left = notation->digits_per_limb;
	}
    }
  return ((i == len) ? TRUE : FALSE);
}

/*
** The value of a number written with at most k significant digits (the
** leading zeros do not count), read straight into one limb, with no big
** number: FALSE for a longer or invalid text, in which case the value
** may have been partly read and must not be used.
**
** Called by: eval_stack_push_number (eval_stack.c)
*/
t_bool		big_integer_read_small(const char *text, size_t len,
				       const t_notation *notation, t_limb *limb)
{
  size_t	i;
  unsigned long	value;

  i = 0;
  while (i < len && notation->digit_of[(unsigned char)text[i]] == 0)
    ++i;
  value = 0;
  while (len - i <= notation->digits_per_limb && i < len
	 && notation->digit_of[(unsigned char)text[i]] < notation->symbol_count)
    {
      value = value * notation->symbol_count
	+ notation->digit_of[(unsigned char)text[i]];
      ++i;
    }
  *limb = (t_limb)value;
  return ((len > 0 && i == len) ? TRUE : FALSE);
}

/*
** Gives an existing number, whose base is set, the value written in
** text, without a sign. Its array is reused if it is large enough.
** Returns FALSE if text is empty, contains a character outside the
** base, or if the allocation fails.
**
** Called by: big_integer_new_values, bistro_eval_number (bistro_eval.c)
*/
t_bool		big_integer_set_values(t_big_integer *number, const char *text,
				       size_t len,
				       const t_notation *notation)
{
  size_t	limb_count;
  t_bool	ok;

  BISTRO_ASSERT(number != NULL && notation != NULL
		&& notation->digit_of != NULL);
  big_integer_set_base(number, notation);
  limb_count = (len + notation->digits_per_limb - 1)
    / notation->digits_per_limb;
  ok = (len > 0) ? big_integer_init_zeros(number, limb_count, POSITIVE)
    : FALSE;
  if (ok == TRUE)
    ok = big_integer_read_limbs(number, text, len, notation);
  if (ok == TRUE)
    big_integer_trim_zeros(number);
  return (ok);
}

/*
** A new number written with the digits of a base of symbols symbols,
** without a sign. Returns NULL if text is empty or contains a character
** outside the base.
**
** Called by: the tests only
*/
t_big_integer		*big_integer_new_values(const char *text, size_t len,
						const t_notation *notation)
{
  t_big_integer		*number;

  number = big_integer_new_empty();
  if (number != NULL && big_integer_set_values(number, text, len,
					       notation) == FALSE)
    {
      big_integer_delete(number);
      number = NULL;
    }
  return (number);
}

/*
** The byte of t_big_integer where a recycler can store its link (the link
** field).
**
** Called by: bistro_computation_init (bistro.c)
*/
size_t		big_integer_link_offset(void)
{
  size_t	offset;

  offset = offsetof(struct s_big_integer, recycler_link);
  return (offset);
}

/*
** Called by: algo_short_quotient_divide (algo_short_quotient.c),
**            big_integer_new_values, bistro_big_integer_delete (bistro.c),
**            bistro_big_integer_put (bistro_eval.c)
*/
void		big_integer_delete(t_big_integer *number)
{
  if (number != NULL)
    {
      big_integer_limbs_free(number);
      xfree(number);
    }
}

/*
** The number of digits of the most significant limb (at least one):
** it is written without leading zeros.
**
** Called by: big_integer_to_str, big_integer_write_limb
*/
static size_t	big_integer_top_digits(const t_big_integer *number,
				       unsigned long count)
{
  unsigned long	value;
  size_t	digits;

  value = number->abs.limbs[0] / count;
  digits = 1;
  while (value > 0)
    {
      value = value / count;
      ++digits;
    }
  return (digits);
}

/*
** Writes the digits of one limb so that they end just before end: k
** digits (zeros included), or just its own digits for the most
** significant limb (limb 0).
**
** Called by: big_integer_to_str
*/
static void	big_integer_write_limb(const t_big_integer *number, size_t limb,
				       char *end,
				       const t_notation *notation)
{
  unsigned long	value;
  size_t	n;

  value = number->abs.limbs[limb];
  n = (limb == 0) ? big_integer_top_digits(number, notation->symbol_count)
    : notation->digits_per_limb;
  while (n > 0)
    {
      --n;
      --end;
      *end = notation->symbols[value % notation->symbol_count];
      value = value / notation->symbol_count;
    }
}

/*
** The size of the text of number, final '\0' included: head characters
** (the minus sign and the digits of the top limb), then k digits for each
** other limb. Computed without wrapping around: a number too large to be
** written gets the largest size_t, which no allocation accepts.
**
** Called by: big_integer_to_str
*/
static size_t	big_integer_text_size(const t_big_integer *number,
				      const t_notation *notation, size_t head)
{
  size_t	size;

  my_mul_size(number->abs.limb_count - 1, notation->digits_per_limb, &size);
  my_add_size(size, head, &size);
  my_add_size(size, 1, &size);
  return (size);
}

/*
** Writes the number with the symbols of base, preceded by minus if it
** is negative: each limb is split back into its digits. Returns an
** allocated string, or NULL.
**
** Called by: bistro_eval_write (bistro_eval.c)
*/
char		*big_integer_to_str(const t_big_integer *number,
				    const t_notation *notation,
				    char minus)
{
  char		*str;
  size_t	head;
  size_t	size;
  size_t	limb;

  BISTRO_ASSERT(number != NULL && notation != NULL
		&& notation->limb_base == number->limb_base);
  head = (number->sign == NEGATIVE) + big_integer_top_digits(number,
							notation->symbol_count);
  size = big_integer_text_size(number, notation, head);
  str = xmalloc(size);
  if (str != NULL)
    {
      str[0] = minus;
      str[size - 1] = '\0';
    }
  limb = 0;
  while (str != NULL && limb < number->abs.limb_count)
    {
      big_integer_write_limb(number, limb,
			     str + head + limb * notation->digits_per_limb,
			     notation);
      ++limb;
    }
  return (str);
}
