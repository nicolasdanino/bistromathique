/*
** parser.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "parser.h"
#include "debug.h"
#include "xlib.h"

/*
** Records an error at the current token: its position and its
** character (offset inside a run of parentheses), or at the end of the
** expression when there is no token left.
**
** Called by: parser_close (parser_rules.c), parser_finish (parser_rules.c),
**            parser_push (parser_rules.c),
**            parser_take_operand (parser_rules.c),
**            parser_take_operator (parser_rules.c)
*/
void		parser_fail(t_parser *p, t_status status)
{
  size_t	pos;
  char		found;

  pos = (p->ended == TRUE) ? p->bistro->expr.len
    : lexer_token_pos(&p->token, p->bistro->expr.str);
  pos = (p->ended == FALSE && pos != BISTRO_NO_POS) ? pos + p->offset : pos;
  found = (p->ended == TRUE) ? '\0' : p->token.lexeme[p->offset];
  error_set(&p->bistro->error, status, pos, found);
}

/*
** The next token, from the source: a copy of the next list node's
** token, or a view made by the lexer on demand. FALSE at the end, or
** on a character the lexer refuses (its error is then recorded).
**
** Called by: parser_run
*/
static t_bool	parser_fetch(t_parser *p)
{
  t_bool	found;

  p->item = NULL;
  if (p->source == SOURCE_STREAM)
    {
      found = (p->pos < p->bistro->expr.len)
	? lexer_next_token(p->bistro, &p->pos, &p->token) : FALSE;
    }
  else
    {
      found = (p->next != NULL) ? TRUE : FALSE;
      p->item = p->next;
      if (found == TRUE)
	{
	  p->token = *(t_token *)p->next->data;
	  p->next = p->next->next;
	}
    }
  p->ended = (found == TRUE) ? FALSE : TRUE;
  return (found);
}

/*
** A parser at the start of its source. Its operator stack has room for
** every token of a list; with the stream source, whose length is not
** known, it starts small and grows (parser_rules.c).
**
** Called by: parser_parse
*/
static t_bool	parser_init(t_parser *p, t_bistro *bistro,
			    const t_parser_actions *actions, t_source source)
{
  p->bistro = bistro;
  p->actions = actions;
  p->source = source;
  p->next = bistro->tokens.first;
  p->pos = 0;
  p->item = NULL;
  p->ended = FALSE;
  p->op_count = 0;
  p->expect_operand = TRUE;
  p->offset = 0;
  p->capacity = (source == SOURCE_STREAM) ? 16 : bistro->tokens.count + 1;
  p->ops = xmalloc_array(p->capacity, sizeof(*p->ops));
  return ((p->ops != NULL) ? TRUE : FALSE);
}

/*
** The loop over the tokens: each one is an operand or an operator,
** depending on what is expected. Stops at the first error, with the
** current token on the one at fault.
**
** Called by: parser_parse
*/
static void	parser_run(t_parser *p)
{
  const t_status	*status;

  status = &p->bistro->error.status;
  while (*status == STATUS_OK && parser_fetch(p) == TRUE)
    {
      p->offset = 0;
      if (p->expect_operand == TRUE)
	parser_take_operand(p);
      else
	parser_take_operator(p);
    }
  if (*status == STATUS_OK)
    {
      p->offset = 0;
      parser_finish(p);
    }
}

/*
** Reads the whole expression from the source and announces each action
** to the actions. The status says whether the expression is correct (and
** whether the actions succeeded); the first error is in the bistro.
**
** Called by: bistro_eval_stream (bistro_modes.c), bistro_parse (parser_tree.c),
**            parser_build_rpn (parser_rpn.c)
*/
t_status	parser_parse(t_bistro *bistro, const t_parser_actions *actions,
			     t_source source)
{
  t_parser	p;

  BISTRO_ASSERT(bistro != NULL && actions != NULL);
  if (parser_init(&p, bistro, actions, source) == FALSE)
    error_set(&bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  else
    parser_run(&p);
  xfree(p.ops);
  return (bistro->error.status);
}
