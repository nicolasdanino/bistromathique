/*
** bistro.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include "bistro.h"
#include "debug.h"
#include "big_integer.h"
#include "token.h"
#include "xlib.h"

/*
** The state of one computation, empty: no tokens, syntax tree, result
** or error, empty memory reserves, and counters from zero. Everything
** here is freed by bistro_computation_destroy.
**
** Called by: bistro_init, bistro_reset
*/
static void	bistro_computation_init(t_bistro *bistro)
{
  pool_init(&bistro->memory.pool);
  recycler_init(&bistro->memory.recycler, big_integer_link_offset());
  bistro->ast = NULL;
  bistro->result = NULL;
  error_init(&bistro->error);
  COUNTER_INIT(&bistro->memory.token_counter, "tokens");
  COUNTER_INIT(&bistro->memory.node_counter, "nodes");
  COUNTER_INIT(&bistro->memory.big_integer_counter, "numbers");
  list_init_pool(&bistro->tokens, bistro_pool(bistro));
  list_init_pool(&bistro->rpn, bistro_pool(bistro));
}

/*
** big_integer_delete, with the signature the recycler expects of the function
** that frees its objects (a void pointer): an adapter, nothing more.
**
** Called by: bistro_computation_destroy (as a callback)
*/
static void	bistro_big_integer_delete(void *number)
{
  big_integer_delete(number);
}

/*
** Frees what a computation produced: the tokens (in the token list, or
** moved into the RPN list), the syntax tree, the result, the pool and
** the recycled numbers. In debug mode, a number still
** live here is a leak, and stops the program.
**
** Called by: bistro_destroy, bistro_reset
*/
static void	bistro_computation_destroy(t_bistro *bistro)
{
  BISTRO_ASSERT(bistro != NULL && bistro->memory.big_integer_counter.live == 0);
  binary_tree_delete(bistro->ast, NULL, bistro->tokens.pool);
  list_destroy(&bistro->tokens, &lexer_token_delete);
  list_destroy(&bistro->rpn, &lexer_token_delete);
  COUNTER_RELEASE(&bistro->memory.token_counter,
		  bistro->memory.token_counter.live);
  COUNTER_RELEASE(&bistro->memory.node_counter,
		  bistro->memory.node_counter.live);
  xfree(bistro->result);
  pool_destroy(&bistro->memory.pool);
  recycler_destroy(&bistro->memory.recycler, &bistro_big_integer_delete);
  bistro->ast = NULL;
  bistro->result = NULL;
}

/*
** An empty bistro: no input nor expression yet, the evaluation mode
** chosen by make EVAL (BISTRO_DEFAULT_EVAL_MODE), and an empty
** computation. The syntax is filled in afterwards by syntax_init.
**
** Called by: eval_expr (eval_expr.c), main (main.c)
*/
void		bistro_init(t_bistro *bistro)
{
  BISTRO_ASSERT(bistro != NULL);
  bistro->input = NULL;
  bistro->expr.str = NULL;
  bistro->expr.len = 0;
  bistro->eval_mode = BISTRO_DEFAULT_EVAL_MODE;
  bistro_computation_init(bistro);
}

/*
** Ready for another computation: keeps the syntax, the input and the
** expression.
**
** Called by: bistro_eval (bistro_eval.c)
*/
void		bistro_reset(t_bistro *bistro)
{
  bistro_computation_destroy(bistro);
  bistro_computation_init(bistro);
}

/*
** Called by: eval_expr (eval_expr.c), main (main.c)
*/
void		bistro_destroy(t_bistro *bistro)
{
  BISTRO_ASSERT(bistro != NULL);
  bistro_computation_destroy(bistro);
  xfree(bistro->input);
  bistro->input = NULL;
}

/*
** The pool to give to the libraries: the bistro's own pool by default,
** NULL with make POOL=0 (one malloc per object).
**
** Called by: bistro_computation_init
*/
t_pool		*bistro_pool(t_bistro *bistro)
{
  t_pool	*pool;

  pool = (POOL_ENABLED == 1) ? &bistro->memory.pool : NULL;
  return (pool);
}
