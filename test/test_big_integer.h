/*
** test_big_integer.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#ifndef		TEST_BIG_INTEGER_H_
# define	TEST_BIG_INTEGER_H_

# include	"big_integer_internal.h"

/*
** TEST HELPERS ONLY: the calculator never reads a number in base 10.
** They let the unit tests of the number module write test_big_integer("-123")
** instead of building a value table for every number.
*/
# define	TEST_DECIMAL	"0123456789"

t_bool		test_is_decimal(const char *str);
t_big_integer		*test_big_integer_base(const char *text, size_t len,
					       const char *base);
const t_notation	*test_notation(const char *base);
t_big_integer		*test_big_integer(const char *str);

#endif		/* !TEST_BIG_INTEGER_H_ */
