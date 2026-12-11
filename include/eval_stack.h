/*
** eval_stack.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_EVAL_STACK_H_
# define	BISTRO_EVAL_STACK_H_

# include	"bistro.h"
# include	"big_integer.h"

/*
** The computation shared by the three modes (bistro_eval.c): a number
** from its text, an operator applied to two numbers (a zero divisor is
** refused), and the result written in the base. The numbers come from
** the recycler (bistro_big_integer_get) and go back to it
** (bistro_big_integer_put).
*/
t_big_integer		*bistro_big_integer_get(t_bistro *bistro);
void		bistro_big_integer_put(t_bistro *bistro, t_big_integer *number);
t_big_integer		*bistro_eval_number(t_bistro *bistro, const char *text,
					    size_t len);
t_big_integer		*bistro_eval_apply(t_bistro *bistro, const t_token *op,
					   const t_big_integer *left,
					   const t_big_integer *right);
void		bistro_eval_write(t_bistro *bistro, t_big_integer *number);

/*
** The three modes, after bistro_reset (and bistro_lex for the first
** two): bistro_tree.c and bistro_modes.c.
*/
void		bistro_eval_tree(t_bistro *bistro);
void		bistro_eval_rpn(t_bistro *bistro);
void		bistro_eval_stream(t_bistro *bistro);

/*
** make COMPACT=1 (the default): a number that holds in one limb (less
** than a billion in base 10) is kept in the stack itself, as a small
** value, instead of a big number of its own.
*/
# ifdef		USE_COMPACT
#  define	BISTRO_COMPACT_ENABLED	1
# else
#  define	BISTRO_COMPACT_ENABLED	0
# endif

/*
** make INPLACE=1 (the default): for + and -, when the left operand is a
** big number of the stack itself (no one else uses it), the result is
** written into it (big_integer_try_add_in_place), when that is safe: "a
** million digits + 1" then costs one limb, instead of a new number and a
** copy of a million digits.
*/
# ifdef		USE_IN_PLACE
#  define	BISTRO_IN_PLACE_ENABLED	1
# else
#  define	BISTRO_IN_PLACE_ENABLED	0
# endif

/*
** A value of the stack, 16 bytes. kind tells which member of the union
** holds it, and only that one is ever read:
**   KIND_SMALL : sign and as.small, the value itself (one limb)
**   KIND_BIG   : as.big, a big number of the recycler (its own sign)
*/
typedef enum	e_kind
{
  KIND_SMALL,
  KIND_BIG
}		t_kind;

typedef struct	s_value
{
  t_kind	kind;
  t_sign	sign;
  union
  {
    t_limb	small;
    t_big_integer	*big;
  }		as;
}		t_value;

/*
** The stack evaluation of EVAL=rpn and EVAL=stream (eval_stack.c): a
** stack of values, and the actions of the parser. A number is pushed; an
** operator replaces its operands with its result, and a unary minus
** only flips the sign of the top. The stack grows as needed.
** operand : two big numbers of one limb, lent to the small operands of
**           an operation (the arithmetic works on big numbers)
*/
typedef struct	s_eval_stack
{
  t_bistro	*bistro;
  t_value	*items;
  size_t	count;
  size_t	capacity;
  t_big_integer		*operand[2];
}		t_eval_stack;

t_bool		eval_stack_init(t_eval_stack *stack, t_bistro *bistro,
				size_t capacity);
t_bool		eval_stack_push_number(void *stack, t_token *token, void *item);
t_bool		eval_stack_apply(void *stack, t_token *op, void *item);
t_big_integer		*eval_stack_take_result(t_eval_stack *stack);
void		eval_stack_destroy(t_eval_stack *stack);

#endif		/* !BISTRO_EVAL_STACK_H_ */
