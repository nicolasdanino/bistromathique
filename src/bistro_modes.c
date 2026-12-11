/*
** bistro_modes.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "eval_stack.h"
#include "parser.h"
#include "debug.h"

/*
** The end of a stack evaluation: the result written, if all went well,
** and the stack given back.
**
** Called by: bistro_eval_rpn, bistro_eval_stream
*/
static void	bistro_calc_write(t_bistro *bistro, t_eval_stack *stack)
{
  if (bistro->error.status == STATUS_OK)
    bistro_eval_write(bistro, eval_stack_take_result(stack));
  eval_stack_destroy(stack);
}

/*
** EVAL=rpn, after bistro_lex: the tokens reordered in Reverse Polish
** Notation, then one loop over them with the stack of numbers: a number
** is pushed, an operator replaces its operands with its result.
**
** Called by: bistro_eval (bistro_eval.c)
*/
void		bistro_eval_rpn(t_bistro *bistro)
{
  t_eval_stack	stack;
  t_list_node	*node;
  t_token	*token;

  if (parser_build_rpn(bistro) == STATUS_OK
      && eval_stack_init(&stack, bistro, bistro->rpn.count) == TRUE)
    {
      node = bistro->rpn.first;
      while (node != NULL && bistro->error.status == STATUS_OK)
	{
	  token = node->data;
	  if (token->type == TOKEN_NUMBER)
	    eval_stack_push_number(&stack, token, node);
	  else
	    eval_stack_apply(&stack, token, node);
	  node = node->next;
	}
      bistro_calc_write(bistro, &stack);
    }
}

/*
** EVAL=stream: no tokens kept. A first pass over the text checks the
** syntax with two variables, without computing or allocating anything
** (parser_check: a syntax error is found before a long multiplication);
** the second one computes, token by token, with the parser and the
** stack of numbers. Only the numbers still waiting for their
** operator stay in memory.
**
** Called by: bistro_eval (bistro_eval.c)
*/
void		bistro_eval_stream(t_bistro *bistro)
{
  t_parser_actions	actions;
  t_eval_stack	stack;

  if (parser_check(bistro) == STATUS_OK
      && eval_stack_init(&stack, bistro, 16) == TRUE)
    {
      actions.on_number = &eval_stack_push_number;
      actions.on_operator = &eval_stack_apply;
      actions.ctx = &stack;
      parser_parse(bistro, &actions, SOURCE_STREAM);
      bistro_calc_write(bistro, &stack);
    }
}
