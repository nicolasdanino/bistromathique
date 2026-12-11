/*
** bistro_eval.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "eval_stack.h"
#include "debug.h"
#include "big_integer.h"
#include "recycler.h"
#include "token.h"
#include "parser.h"

/*
** The mapping between an operator role and its computation.
*/
typedef struct		s_eval_op
{
  t_role	role;
  t_big_integer_op	op;
}			t_eval_op;

static const t_eval_op	g_eval_ops[] =
{
  {ROLE_ADDITION, &big_integer_add},
  {ROLE_SUBTRACTION, &big_integer_subtract},
  {ROLE_MULTIPLICATION, &big_integer_multiply},
  {ROLE_DIVISION, &big_integer_divide},
  {ROLE_MODULO, &big_integer_modulo},
  {ROLE_NONE, NULL}
};

/*
** Called by: bistro_eval_apply
*/
static t_big_integer_op	bistro_eval_find_op(t_role role)
{
  size_t	i;

  i = 0;
  while (g_eval_ops[i].role != role && g_eval_ops[i].op != NULL)
    ++i;
  return (g_eval_ops[i].op);
}

/*
** An empty big number in the bistro's base: taken from the recycler with
** its digit array (the default), or created (make RECYCLE=0).
**
** Called by: bistro_eval_apply, bistro_eval_number,
**            eval_stack_operand_new (eval_stack.c)
*/
t_big_integer		*bistro_big_integer_get(t_bistro *bistro)
{
  t_big_integer		*number;

  number = NULL;
  if (RECYCLER_ENABLED == 1)
    number = recycler_get(&bistro->memory.recycler);
  if (number != NULL)
    COUNTER_REUSE(&bistro->memory.big_integer_counter);
  else
    {
      number = big_integer_new_empty();
      COUNTER_CREATE(&bistro->memory.big_integer_counter, (number != NULL) ? 1
		     : 0);
    }
  if (number != NULL)
    big_integer_set_base(number, &bistro->notation);
  return (number);
}

/*
** A big number that is no longer needed: stored in the recycler to be
** used again (the default), or freed (make RECYCLE=0).
**
** Called by: bistro_eval_apply, bistro_eval_drop (bistro_tree.c),
**            bistro_eval_number, bistro_eval_unary (bistro_tree.c),
**            bistro_eval_write, eval_stack_destroy (eval_stack.c),
**            eval_stack_operand_new (eval_stack.c),
**            eval_stack_push (eval_stack.c), eval_stack_release (eval_stack.c),
**            eval_stack_value_of (eval_stack.c)
*/
void		bistro_big_integer_put(t_bistro *bistro, t_big_integer *number)
{
  COUNTER_RELEASE(&bistro->memory.big_integer_counter, (number != NULL) ? 1
		  : 0);
  if (RECYCLER_ENABLED == 1)
    recycler_put(&bistro->memory.recycler, number);
  else
    big_integer_delete(number);
}

/*
** The big number written by the first len characters of text.
**
** Called by: bistro_eval_node (bistro_tree.c),
**            bistro_eval_unary (bistro_tree.c),
**            eval_stack_push_big (eval_stack.c)
*/
t_big_integer		*bistro_eval_number(t_bistro *bistro, const char *text,
					    size_t len)
{
  t_big_integer		*number;

  number = bistro_big_integer_get(bistro);
  if (number != NULL
      && big_integer_set_values(number, text, len, &bistro->notation) == FALSE)
    {
      bistro_big_integer_put(bistro, number);
      number = NULL;
    }
  return (number);
}

/*
** Division and modulo refuse a zero divisor: the error is recorded at
** the operator's token.
**
** Called by: bistro_eval_apply
*/
static t_bool	bistro_eval_divisor_ok(t_bistro *bistro, const t_token *op,
				       const t_big_integer *divisor)
{
  t_bool	ok;

  ok = TRUE;
  if ((op->role == ROLE_DIVISION || op->role == ROLE_MODULO)
      && big_integer_is_zero(divisor) == TRUE)
    {
      error_set(&bistro->error, STATUS_ERR_DIVISION_BY_ZERO,
		lexer_token_pos(op, bistro->expr.str), op->lexeme[0]);
      ok = FALSE;
    }
  return (ok);
}

/*
** result = left <op> right, or NULL if the computation is impossible:
** a zero divisor, or a failed allocation.
**
** Called by: bistro_eval_node (bistro_tree.c),
**            bistro_eval_unary (bistro_tree.c),
**            eval_stack_apply_binary (eval_stack.c)
*/
t_big_integer		*bistro_eval_apply(t_bistro *bistro, const t_token *op,
					   const t_big_integer *left,
					   const t_big_integer *right)
{
  t_big_integer		*result;

  result = NULL;
  if (bistro_eval_divisor_ok(bistro, op, right) == TRUE)
    result = bistro_big_integer_get(bistro);
  if (result != NULL
      && bistro_eval_find_op(op->role)(result, left, right) == FALSE)
    {
      bistro_big_integer_put(bistro, result);
      result = NULL;
    }
  if (result == NULL)
    error_set(&bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  return (result);
}

/*
** Writes the number in the base, as the bistro's result, then gives
** the number back. A negative result starts with the minus symbol of
** the operators (ops[3], OP_NEG_IDX in the subject's header), not
** always '-': the result can then be read back as an expression of
** the same syntax.
**
** Called by: bistro_calc_write (bistro_modes.c),
**            bistro_eval_tree (bistro_tree.c)
*/
void		bistro_eval_write(t_bistro *bistro, t_big_integer *number)
{
  if (number != NULL)
    {
      bistro->result = big_integer_to_str(number, &bistro->notation,
					  bistro->syntax.ops[ROLE_SUBTRACTION]);
    }
  if (number == NULL || bistro->result == NULL)
    error_set(&bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  bistro_big_integer_put(bistro, number);
}

/*
** All the steps of the bistro's mode, from its text to its result. The
** base is described once for the numbers (bistro->notation). Every mode
** checks the syntax first (parser_check, which reads the text in order),
** so that all three report the same error at the same position: the
** first one in reading order. The first error is recorded in
** bistro->error, and returned.
**
** Called by: bistro_run (bistro_run.c), eval_expr (eval_expr.c)
*/
t_status	bistro_eval(t_bistro *bistro)
{
  BISTRO_ASSERT(bistro != NULL && bistro->expr.str != NULL);
  bistro_reset(bistro);
  big_integer_notation_init(&bistro->notation, bistro->syntax.base,
			    bistro->syntax.digit_of);
  if (bistro->eval_mode == BISTRO_MODE_STREAM)
    bistro_eval_stream(bistro);
  else if (parser_check(bistro) == STATUS_OK
	   && bistro_lex(bistro) == STATUS_OK
	   && bistro->eval_mode == BISTRO_MODE_RPN)
    bistro_eval_rpn(bistro);
  else if (bistro->error.status == STATUS_OK)
    bistro_eval_tree(bistro);
  return (bistro->error.status);
}
