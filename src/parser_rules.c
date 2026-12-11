/*
** parser_rules.c for bistro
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
** The operator table: for each operator role, its precedence level and
** whether it can be unary. Adding an operator, or changing a precedence,
** happens here and nowhere else. The last line is the sentinel and the
** default value for any role that is not an operator.
*/
static const t_role_info	g_roles[] =
{
  {ROLE_ADDITION, LEVEL_ADDITIVE, TRUE},
  {ROLE_SUBTRACTION, LEVEL_ADDITIVE, TRUE},
  {ROLE_MULTIPLICATION, LEVEL_MULTIPLICATIVE, FALSE},
  {ROLE_DIVISION, LEVEL_MULTIPLICATIVE, FALSE},
  {ROLE_MODULO, LEVEL_MULTIPLICATIVE, FALSE},
  {ROLE_NONE, LEVEL_NONE, FALSE}
};

/*
** Called by: role_is_unary, role_level
*/
static const t_role_info	*role_info(t_role role)
{
  size_t	i;

  i = 0;
  while (g_roles[i].role != role
	 && g_roles[i].role != ROLE_NONE)
    ++i;
  return (&g_roles[i]);
}

/*
** Called by: parser_priority, parser_take_operator
*/
t_level				role_level(t_role role)
{
  t_level	level;

  level = role_info(role)->level;
  return (level);
}

/*
** Called by: check_operand (parser_check.c), parser_take_operand
*/
t_bool				role_is_unary(t_role role)
{
  t_bool	unary;

  unary = role_info(role)->unary;
  return (unary);
}

/*
** The precedence of a waiting operator: its level, the tightest for a
** unary operator, and LEVEL_NONE for '(' (nothing is joined past it).
**
** Called by: parser_reduce_down_to
*/
static t_level	parser_priority(const t_stacked_operator *pending)
{
  t_level	level;

  level = (pending->token.type == TOKEN_UNARY) ? LEVEL_UNARY
    : role_level(pending->token.role);
  return (level);
}

/*
** Doubles the room of the operator stack (only the stream source,
** whose number of tokens is not known, ever needs it).
**
** Called by: parser_push
*/
static t_bool	parser_grow(t_parser *p)
{
  t_stacked_operator	*bigger;

  bigger = xgrow(p->ops, p->op_count, &p->capacity,
		 sizeof(*bigger));
  if (bigger != NULL)
    p->ops = bigger;
  return ((bigger != NULL) ? TRUE : FALSE);
}

/*
** The current token waits on the operator stack: a copy of it, and its
** list node.
**
** Called by: parser_take_operand, parser_take_operator
*/
static void	parser_push(t_parser *p)
{
  if (p->op_count < p->capacity || parser_grow(p) == TRUE)
    {
      p->ops[p->op_count].token = p->token;
      p->ops[p->op_count].item = p->item;
      ++p->op_count;
    }
  else
    parser_fail(p, STATUS_ERR_ALLOC);
}

/*
** Announces the operators waiting at precedence level or tighter, down
** to the nearest '(': they all bind tighter than what comes next. Each
** one leaves the stack and goes to on_operator.
**
** Called by: parser_close, parser_finish, parser_take_operator
*/
static void	parser_reduce_down_to(t_parser *p, t_level level)
{
  t_bool	ok;
  t_stacked_operator	*op;

  ok = TRUE;
  while (ok == TRUE && p->op_count > 0
	 && parser_priority(&p->ops[p->op_count - 1]) >= level)
    {
      --p->op_count;
      op = &p->ops[p->op_count];
      ok = p->actions->on_operator(p->actions->ctx, &op->token, op->item);
    }
}

/*
** A token where an operand is expected: a number goes to on_number; a
** '(' or a unary operator waits (marked TOKEN_UNARY, which only the
** parser can tell). Anything else, like ')' or '*', is a syntax error.
**
** Called by: parser_run (parser.c)
*/
void		parser_take_operand(t_parser *p)
{
  if (p->token.type == TOKEN_NUMBER)
    {
      p->expect_operand = FALSE;
      p->actions->on_number(p->actions->ctx, &p->token, p->item);
    }
  else if (p->token.type == TOKEN_OPEN_PAREN)
    parser_push(p);
  else if (role_is_unary(p->token.role) == TRUE)
    {
      p->token.type = TOKEN_UNARY;
      parser_push(p);
    }
  else
    parser_fail(p, STATUS_ERR_SYNTAX);
}

/*
** A run of ')': each one announces the operators waiting above its '('
** and takes one level off it (the '(' counts its levels in len). The
** levels of one '(' token are closed together, as many as the run still
** holds. A ')' with no '(' left is a syntax error, at its own place.
**
** Called by: parser_take_operator
*/
static void	parser_close(t_parser *p)
{
  t_stacked_operator	*open;
  size_t	closed;

  while (p->offset < p->token.len
	 && p->bistro->error.status == STATUS_OK)
    {
      parser_reduce_down_to(p, LEVEL_ADDITIVE);
      open = (p->op_count > 0) ? &p->ops[p->op_count - 1] : NULL;
      if (open == NULL)
	parser_fail(p, STATUS_ERR_SYNTAX);
      else
	{
	  closed = my_min_size(open->token.len, p->token.len - p->offset);
	  open->token.len = open->token.len - closed;
	  p->offset = p->offset + closed;
	  p->op_count = (open->token.len == 0) ? p->op_count - 1 : p->op_count;
	}
    }
}

/*
** A token where an operator is expected: a binary operator (after the
** waiting ones that bind as tightly or tighter: left associativity), or
** a ')'. A number or a '(' here would be an implicit multiplication: a
** syntax error.
**
** Called by: parser_run (parser.c)
*/
void		parser_take_operator(t_parser *p)
{
  if (p->token.type == TOKEN_OPERATOR)
    {
      parser_reduce_down_to(p, role_level(p->token.role));
      parser_push(p);
      p->expect_operand = TRUE;
    }
  else if (p->token.type == TOKEN_CLOSE_PAREN)
    parser_close(p);
  else
    parser_fail(p, STATUS_ERR_SYNTAX);
}

/*
** The end: an operand must not be missing ("3+"), every waiting
** operator is announced, and no '(' may be left open.
**
** Called by: parser_run (parser.c)
*/
void		parser_finish(t_parser *p)
{
  if (p->expect_operand == TRUE)
    parser_fail(p, STATUS_ERR_SYNTAX);
  else
    parser_reduce_down_to(p, LEVEL_ADDITIVE);
  if (p->op_count > 0)
    parser_fail(p, STATUS_ERR_SYNTAX);
}
