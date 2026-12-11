/*
** token.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include <unistd.h>
#include "token.h"
#include "xlib.h"
#include "error.h"
#include "debug.h"

/*
** The kind of token whose first character has this role.
**
** Called by: lexer_token_view
*/
static t_token_type	lexer_token_type(t_role role)
{
  t_token_type		type;

  type = TOKEN_OPERATOR;
  if (role == ROLE_DIGIT)
    type = TOKEN_NUMBER;
  else if (role == ROLE_OPEN_PAREN)
    type = TOKEN_OPEN_PAREN;
  else if (role == ROLE_CLOSE_PAREN)
    type = TOKEN_CLOSE_PAREN;
  return (type);
}

/*
** A token that reads its text inside the expression, filled in place:
** nothing is allocated. lexer_token_new builds on it; the stream lexer
** (EVAL=stream) only uses such views.
**
** Called by: lexer_next_token (lexer.c), lexer_token_new
*/
void		lexer_token_view(t_token *token, t_role role, const char *text,
				 size_t len)
{
  token->type = lexer_token_type(role);
  token->role = role;
  token->lexeme = text;
  token->len = len;
#ifdef	TOKEN_COPY
  token->copy = NULL;
#endif
}

#ifdef	TOKEN_COPY
/*
** make TOKEN=copy: the token copies its text and owns the copy.
**
** Called by: lexer_token_new
*/
static t_bool	lexer_token_own_text(t_pool *pool, t_token *token)
{
  size_t	i;

  i = 0;
  token->copy = pool_or_malloc(pool, token->len + 1);
  while (token->copy != NULL && i < token->len)
    {
      token->copy[i] = token->lexeme[i];
      ++i;
    }
  if (token->copy != NULL)
    {
      token->copy[token->len] = '\0';
      token->lexeme = token->copy;
    }
  return ((token->copy != NULL) ? TRUE : FALSE);
}
#else
/*
** Called by: lexer_token_new
*/
static t_bool	lexer_token_own_text(t_pool *pool, t_token *token)
{
  (void)pool;
  (void)token;
  return (TRUE);
}
#endif

/*
** A new token (from the pool, if there is one): a view of its text, or
** with make TOKEN=copy a copy of it.
**
** Called by: lexer_push_token (lexer.c)
*/
t_token		*lexer_token_new(t_pool *pool, t_role role, const char *text,
				 size_t len)
{
  t_token	*token;

  BISTRO_ASSERT(text != NULL && len > 0);
  token = pool_or_malloc(pool, sizeof(*token));
  if (token != NULL)
    {
      lexer_token_view(token, role, text, len);
      if (lexer_token_own_text(pool, token) == FALSE)
	{
	  pool_or_free(pool, token);
	  token = NULL;
	}
    }
  return (token);
}

/*
** Frees a token allocated without a pool. Its signature takes a void *:
** it is the function passed to list_destroy.
**
** Called by: bistro_computation_destroy (bistro.c, as a callback),
**            lexer_fail (lexer.c, as a callback), lexer_push_token (lexer.c)
*/
void		lexer_token_delete(void *ptr)
{
  t_token	*token;

  token = ptr;
  if (token != NULL)
    {
#ifdef	TOKEN_COPY
      xfree(token->copy);
#endif
      xfree(token);
    }
}

/*
** Writes the token's text: len characters, with no final '\0'.
**
** Called by: lexer_token_print, parser_print_node (parser_tree.c)
*/
void		lexer_token_write(const t_token *token, int fd)
{
  xwrite(fd, token->lexeme, token->len);
}

/*
** Prints the token's text followed by a space, on the file descriptor
** pointed to by fd: the callback of list_for_each, for the debug mode.
**
** Called by: bistro_print_token_stats (bistro_stat.c, as a callback),
**            parser_print_token (parser_rpn.c)
*/
void		lexer_token_print(const void *token, void *fd)
{
  lexer_token_write(token, *(int *)fd);
  my_putchar_fd(*(int *)fd, ' ');
}

/*
** The token's position in the expression expr. In the view version, its
** text points right into it; in the copy version, it is lost.
**
** Called by: bistro_eval_divisor_ok (bistro_eval.c), parser_fail (parser.c)
*/
size_t		lexer_token_pos(const t_token *token, const char *expr)
{
  size_t	pos;

#ifdef	TOKEN_COPY
  pos = (token->copy != NULL) ? BISTRO_NO_POS
    : (size_t)(token->lexeme - expr);
#else
  pos = (size_t)(token->lexeme - expr);
#endif
  return (pos);
}
