/*
** parser_check.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "parser.h"
#include "debug.h"

/*
** The first pass of EVAL=stream: is the expression well formed? The
** priorities play no part in that question, so no stack is needed, only
** two variables: what is expected next (an operand, or an operator), and
** how many parentheses are open. Nothing is allocated. Each error is
** reported exactly where the parser would report it, so that the three
** modes agree.
**
** start: where the current token starts in the text.
*/
typedef struct	s_check
{
  t_bistro	*bistro;
  size_t	pos;
  size_t	start;
  size_t	depth;
  t_bool	expect_operand;
  t_token	token;
}		t_check;

/*
** A syntax error at the character offset of the current token.
**
** Called by: check_operand, check_operator
*/
static void	check_fail(t_check *c, size_t offset)
{
  error_set(&c->bistro->error, STATUS_ERR_SYNTAX, c->start + offset,
	    c->token.lexeme[offset]);
}

/*
** Where an operand is expected: a number (an operator comes next), a run
** of '(' (as many levels open), or a unary operator. Anything else is an
** error.
**
** Called by: check_token
*/
static void	check_operand(t_check *c)
{
  if (c->token.type == TOKEN_NUMBER)
    c->expect_operand = FALSE;
  else if (c->token.type == TOKEN_OPEN_PAREN)
    c->depth = c->depth + c->token.len;
  else if (role_is_unary(c->token.role) == FALSE)
    check_fail(c, 0);
}

/*
** Where an operator is expected: a binary operator (an operand comes
** next), or a run of ')' that closes as many levels. The first ')' with
** no '(' left is the error, at its own place in the run; a number or a
** '(' here would be an implicit multiplication.
**
** Called by: check_token
*/
static void	check_operator(t_check *c)
{
  if (c->token.type == TOKEN_OPERATOR)
    c->expect_operand = TRUE;
  else if (c->token.type == TOKEN_CLOSE_PAREN && c->token.len <= c->depth)
    c->depth = c->depth - c->token.len;
  else if (c->token.type == TOKEN_CLOSE_PAREN)
    check_fail(c, c->depth);
  else
    check_fail(c, 0);
}

/*
** One token, depending on what is expected.
**
** Called by: parser_check
*/
static void	check_token(t_check *c)
{
  if (c->expect_operand == TRUE)
    check_operand(c);
  else
    check_operator(c);
}

/*
** Checks the whole text: at the end, an operand must not be missing
** ("3+"), and no '(' may be left open. Returns the status; the first
** error is in the bistro.
**
** Called by: bistro_eval (bistro_eval.c), bistro_eval_stream (bistro_modes.c)
*/
t_status	parser_check(t_bistro *bistro)
{
  t_check	c;

  BISTRO_ASSERT(bistro != NULL && bistro->expr.str != NULL);
  c.bistro = bistro;
  c.pos = 0;
  c.depth = 0;
  c.expect_operand = TRUE;
  while (bistro->error.status == STATUS_OK && c.pos < bistro->expr.len)
    {
      c.start = c.pos;
      if (lexer_next_token(bistro, &c.pos, &c.token) == TRUE)
	check_token(&c);
    }
  if (bistro->error.status == STATUS_OK
      && (c.expect_operand == TRUE || c.depth > 0))
    error_set(&bistro->error, STATUS_ERR_SYNTAX, bistro->expr.len, '\0');
  return (bistro->error.status);
}
