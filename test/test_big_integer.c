/*
** test_big_integer.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <string.h>
#include "test_big_integer.h"

/*
** A signed decimal integer: an optional '-', then at least one digit,
** and nothing else.
*/
t_bool		test_is_decimal(const char *str)
{
  size_t	i;

  i = (str[0] == '-') ? 1 : 0;
  if (str[i] == '\0')
    return (FALSE);
  while (str[i] >= '0' && str[i] <= '9')
    ++i;
  return ((str[i] == '\0') ? TRUE : FALSE);
}

/*
** A number written with the symbols of base, without a sign: the value
** table of the base is built, then the text is read through it, the
** way the calculator reads it.
*/
t_big_integer		*test_big_integer_base(const char *text, size_t len,
					       const char *base)
{
  unsigned char	values[256];
  size_t	i;
  t_notation	notation;

  memset(values, 255, sizeof(values));
  for (i = 0; base[i] != '\0' && i < 255; ++i)
    values[(unsigned char)base[i]] = (unsigned char)i;
  big_integer_notation_init(&notation, base, values);
  return (big_integer_new_values(text, len, &notation));
}

/*
** The radix of a base, to write a number in it (big_integer_to_str): kept in a
** static, valid until the next call.
*/
const t_notation	*test_notation(const char *base)
{
  static unsigned char	values[256];
  static t_notation	notation;
  size_t		i;

  memset(values, 255, sizeof(values));
  for (i = 0; base[i] != '\0' && i < 255; ++i)
    values[(unsigned char)base[i]] = (unsigned char)i;
  big_integer_notation_init(&notation, base, values);
  return (&notation);
}

/*
** A decimal integer with its sign: "-123".
*/
t_big_integer		*test_big_integer(const char *str)
{
  t_big_integer		*number;
  size_t	skip;

  skip = (str[0] == '-') ? 1 : 0;
  number = test_is_decimal(str)
    ? test_big_integer_base(str + skip, strlen(str + skip),
			    TEST_DECIMAL) : NULL;
  if (number != NULL && skip == 1 && big_integer_is_zero(number) == FALSE)
    number->sign = NEGATIVE;
  return (number);
}
