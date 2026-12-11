/*
** syntax.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 11:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_SYNTAX_H_
# define	BISTRO_SYNTAX_H_

# include	"lib.h"
# include	"status.h"

/*
** The syntax of an expression, as in the Bistromathique:
** base : the digits, from zero to the largest ("0123456789")
** ops  : the symbols, in the order of t_role ("()+-*\/%")
*/
# define	SYNTAX_DEFAULT_BASE	"0123456789"
# define	SYNTAX_DEFAULT_OPS	"()+-*/%"

/*
** The role of a character in the calculation. The user chooses the
** characters (the symbols of the base and of the operators, any bytes);
** the role is what one of them means here: with the operators
** "{}xyzvw", the character 'x' has the role ROLE_ADDITION. The first seven
** follow the order of the ops string: their value is their position in
** ops, like the subject's OP_*_IDX. ROLE_NONE: the character means
** nothing here, an error in an expression.
*/
typedef enum	e_role
{
  ROLE_OPEN_PAREN,	/* ops[0] : opening parenthesis   '(' */
  ROLE_CLOSE_PAREN,	/* ops[1] : closing parenthesis   ')' */
  ROLE_ADDITION,		/* ops[2] : addition, unary plus  '+' */
  ROLE_SUBTRACTION,		/* ops[3] : subtraction, unary minus '-' */
  ROLE_MULTIPLICATION,		/* ops[4] : multiplication        '*' */
  ROLE_DIVISION,		/* ops[5] : integer division      '/' */
  ROLE_MODULO,		/* ops[6] : modulo                '%' */
  ROLE_DIGIT,		/* a digit of the base */
  ROLE_NONE		/* any other character: an error */
}		t_role;

/*
** The sizes of the syntax:
** SYNTAX_OPS_LEN    : the seven operators of the subject
** SYNTAX_NO_DIGIT   : in values, the mark of a byte that is not a digit
**                     (a base has at most 248 digits: it is never one)
** SYNTAX_TABLE_SIZE : one slot per possible byte, from 0 to 255: the
**                     size of both tables
*/
typedef enum	e_syntax_size
{
  SYNTAX_OPS_LEN = ROLE_MODULO + 1,
  SYNTAX_NO_DIGIT = 255,
  SYNTAX_TABLE_SIZE = 256
}		t_syntax_size;

/*
** The two lookup tables, one slot per possible byte, filled once by
** syntax_init:
** role_of  : the role of each byte (ROLE_DIGIT, ROLE_ADDITION,
** ROLE_OPEN_PAREN...,
**            or ROLE_NONE, including for the null byte);
** digit_of : the value of each digit of the base, or SYNTAX_NO_DIGIT.
** Classifying a character or reading a digit is then a single read in a
** slot, whatever the size of the base.
** A symbol of the base or of the operators is a byte, as in the
** subject's main.c: nothing is decoded, so a multibyte UTF-8 character
** counts as several symbols (and two sharing a byte, as duplicates).
*/
typedef struct	s_syntax
{
  const char	*base;
  const char	*ops;
  size_t	base_len;
  t_role	role_of[SYNTAX_TABLE_SIZE];
  unsigned char	digit_of[SYNTAX_TABLE_SIZE];
}		t_syntax;

t_status	syntax_init(t_syntax *syntax, const char *base,
			    const char *ops);
t_role	syntax_classify(const t_syntax *syntax, char c);


#endif		/* !BISTRO_SYNTAX_H_ */
