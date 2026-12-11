/*
** parser_rpn.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "parser.h"
#include "debug.h"

/*
** EVAL=rpn: the sink that reorders the tokens in Reverse Polish
** Notation without allocating anything. Each announced token (a number,
** or an operator whose operands are already there) has its list node
** moved from the bistro's token list to the end of its rpn list; the
** token gets the role the parser found (TOKEN_UNARY). The parentheses
** are never announced: they stay behind, alone, in the token list.
**
** Called by: parser_build_rpn (as a callback)
*/
static t_bool	rpn_move(void *ctx, t_token *token, void *item)
{
  t_bistro	*bistro;
  t_list_node	*node;

  bistro = ctx;
  node = item;
  ((t_token *)node->data)->type = token->type;
  list_move_back(&bistro->tokens, node, &bistro->rpn);
  return (TRUE);
}

/*
** Reorders the bistro's tokens into its rpn list: 2+3*4 gives
** 2 3 4 * +. On a syntax error, the tokens moved so far stay in the rpn
** list; both lists are freed with the computation.
**
** Called by: bistro_eval_rpn (bistro_modes.c)
*/
t_status	parser_build_rpn(t_bistro *bistro)
{
  t_parser_actions	actions;
  t_status	status;

  BISTRO_ASSERT(bistro != NULL && bistro->rpn.count == 0);
  actions.on_number = &rpn_move;
  actions.on_operator = &rpn_move;
  actions.ctx = bistro;
  status = parser_parse(bistro, &actions, SOURCE_LIST);
  return (status);
}

/*
** One token of the RPN print, followed by a space; a unary operator is
** written with a "u" in front, to tell 3 u- (-3) from 5 3 - (5-3).
**
** Called by: parser_print_rpn (as a callback)
*/
static void	parser_print_token(const void *token, void *fd)
{
  if (((const t_token *)token)->type == TOKEN_UNARY)
    my_putchar_fd(*(int *)fd, 'u');
  lexer_token_print(token, fd);
}

/*
** Prints the rpn list on fd: 2+3*-4 gives 2 3 4 u- * +.
**
** Called by: bistro_print_rpn_stats (bistro_stat.c)
*/
void		parser_print_rpn(const t_list *rpn, int fd)
{
  int		out;

  out = fd;
  list_for_each(rpn, &parser_print_token, &out);
}
