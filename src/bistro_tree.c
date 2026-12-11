/*
** bistro_tree.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "eval_stack.h"
#include "debug.h"
#include "token.h"

/*
** EVAL=tree: the tree built by the parser is computed from the leaves
** up, by binary_tree_fold (without recursion). A unary operator is a
** node with no left child: 0 - x, or 0 + x.
*/

/*
** A unary operator op x is computed as 0 op x, with the zero of the base
** (its first digit).
**
** Called by: bistro_eval_node
*/
static t_big_integer	*bistro_eval_unary(t_bistro *bistro, const t_token *op,
					   const t_big_integer *right)
{
  t_big_integer		*zero;
  t_big_integer		*result;

  result = NULL;
  zero = bistro_eval_number(bistro, bistro->syntax.base, 1);
  if (zero == NULL)
    error_set(&bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  else
    result = bistro_eval_apply(bistro, op, zero, right);
  bistro_big_integer_put(bistro, zero);
  return (result);
}

/*
** Computes one node, called by binary_tree_fold: a leaf becomes a big
** number, an operator is applied to the results of its children (left is
** NULL for a unary operator). ctx is the bistro.
**
** Called by: bistro_tree_fold (as a callback)
*/
static void	*bistro_eval_node(void *data, void *left, void *right,
				  void *ctx)
{
  const t_token	*token;
  t_bistro	*bistro;
  t_big_integer		*result;

  token = data;
  bistro = ctx;
  if (token->type == TOKEN_NUMBER)
    result = bistro_eval_number(bistro, token->lexeme, token->len);
  else if (left == NULL)
    result = bistro_eval_unary(bistro, token, right);
  else
    result = bistro_eval_apply(bistro, token, left, right);
  if (result == NULL)
    error_set(&bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  return (result);
}

/*
** The result of a child, once its parent has used it.
**
** Called by: bistro_tree_fold (as a callback)
*/
static void	bistro_eval_drop(void *number, void *ctx)
{
  bistro_big_integer_put(ctx, number);
}

/*
** Computes the bistro's tree: the big number it stands for, or NULL.
**
** Called by: bistro_eval_tree
*/
static t_big_integer	*bistro_tree_fold(t_bistro *bistro)
{
  t_big_integer		*number;

  number = binary_tree_fold(bistro->ast, &bistro_eval_node,
			    &bistro_eval_drop, bistro);
  return (number);
}

/*
** EVAL=tree, after bistro_lex: the tree, then its computation, then the
** result written in the base.
**
** Called by: bistro_eval (bistro_eval.c)
*/
void		bistro_eval_tree(t_bistro *bistro)
{
  if (bistro_parse(bistro) == STATUS_OK)
    bistro_eval_write(bistro, bistro_tree_fold(bistro));
}
