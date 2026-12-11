/*
** big_integer.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 12:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_BIG_INTEGER_H_
# define	BISTRO_BIG_INTEGER_H_

# include	"lib.h"

/*
** PUBLIC API of the number module.
**
** t_big_integer is an opaque type: its fields are only visible inside the
** module
** (big_integer_internal.h). Outside the module, a number is only handled
** through
** these functions.
**
** The module knows no base in particular: a digit is a value from 0 to
** base - 1, and the computations group several digits per limb (see
** big_integer_internal.h). A number is created from text with a 256-entry table
** that gives the value of each character (255: not a digit), built from
** the user's base (big_integer_new_values, big_integer_set_values).
** big_integer_to_str writes
** it back with the symbols of a base.
** A result is created and destroyed by the caller (big_integer_new_empty,
** big_integer_delete). An operation fills it and returns FALSE if an allocation
** fails, if result is also one of the operands, or if the two numbers
** are not in the same base.
*/
typedef struct s_big_integer	t_big_integer;

/*
** A limb: k digits of the user's base, a number below the limb base B
** (see big_integer_internal.h). The sign of a number: zero is always POSITIVE.
*/
typedef unsigned int	t_limb;

typedef enum	e_sign
{
  POSITIVE,
  NEGATIVE
}		t_sign;

/*
** The user's base, as the library reads and writes it, described once by
** big_integer_notation_init and owned by the caller (the bistro): symbols, the
** symbols of the base (digit i is symbols[i]); digit_of, the digit of
** each byte (symbol_count or more for a byte that is not a digit);
** symbol_count, the number b of symbols; digits_per_limb and limb_base,
** the k digits of a limb and the limb base B = b^k. A number keeps only
** B, which its operations need; k stays here, for reading and writing.
*/
typedef struct	s_notation
{
  const char		*symbols;
  const unsigned char	*digit_of;
  unsigned int		symbol_count;
  unsigned int		digits_per_limb;
  unsigned long		limb_base;
}		t_notation;

void		big_integer_notation_init(t_notation *notation,
					  const char *text,
					  const unsigned char *digit_of);

typedef t_bool	(*t_big_integer_op)(t_big_integer *result,
				    const t_big_integer *left,
				    const t_big_integer *right);

t_big_integer		*big_integer_new_empty(void);
t_big_integer		*big_integer_new_values(const char *text, size_t len,
						const t_notation *notation);
t_bool		big_integer_set_values(t_big_integer *number, const char *text,
				       size_t len,
				       const t_notation *notation);
void		big_integer_set_base(t_big_integer *number,
				     const t_notation *notation);
size_t		big_integer_link_offset(void);
void		big_integer_delete(t_big_integer *number);
t_bool		big_integer_is_zero(const t_big_integer *number);
t_bool		big_integer_read_small(const char *text, size_t len,
				  const t_notation *notation, t_limb *limb);
t_bool		big_integer_set_zero(t_big_integer *number);
t_bool		big_integer_get_small(const t_big_integer *number, t_sign *sign,
				      t_limb *limb);
void		big_integer_set_small(t_big_integer *number, t_sign sign,
				      t_limb limb);
void		big_integer_negate(t_big_integer *number);

/*
** Writing in a base (big_integer.c): big_integer_to_str returns an allocated
** string,
** preceded by the minus symbol if the number is negative.
*/
char		*big_integer_to_str(const t_big_integer *number,
				    const t_notation *notation,
				    char minus);

/*
** The operations. Both numbers must be in the same base.
*/
t_bool		big_integer_add(t_big_integer *sum,
				const t_big_integer *left,
				const t_big_integer *right);
t_bool		big_integer_subtract(t_big_integer *difference,
				     const t_big_integer *minuend,
				     const t_big_integer *subtrahend);
t_bool		big_integer_try_add_in_place(t_big_integer *left,
					     const t_big_integer *right,
					     t_bool subtract);
t_bool		big_integer_multiply(t_big_integer *product,
				     const t_big_integer *left,
				     const t_big_integer *right);

/*
** Integer division, truncated toward zero as in C: -7 / 2 = -3. The
** modulo has the sign of the dividend: -7 % 2 = -1. They return FALSE if
** right is zero.
*/
t_bool		big_integer_divide(t_big_integer *quotient,
				   const t_big_integer *dividend,
				   const t_big_integer *divisor);
t_bool		big_integer_modulo(t_big_integer *remainder,
				   const t_big_integer *dividend,
				   const t_big_integer *divisor);

#endif		/* !BISTRO_BIG_INTEGER_H_ */
