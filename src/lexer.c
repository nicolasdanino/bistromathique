/*
** lexer.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 14:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "bistro.h"
#include "debug.h"
#include "token.h"
#include "pool.h"

/*
** The length of the token that starts expr (its first character has the
** given role), without going past the left characters that remain:
** all the consecutive digits for a number; all the consecutive
** identical parentheses for a parenthesis ("((((" is one token worth
** four: nothing can stand between them, so the parser handles them at
** once); one character otherwise.
**
** Called by: lexer_next_token, lexer_pool_size, lexer_push_token
*/
static size_t		lexer_token_len(const char *expr, size_t left,
					const t_syntax *syntax, t_role role)
{
  size_t	len;

  len = 1;
  if (role == ROLE_DIGIT)
    {
      while (len < left && syntax_classify(syntax, expr[len]) == ROLE_DIGIT)
	++len;
    }
  else if (role == ROLE_OPEN_PAREN || role == ROLE_CLOSE_PAREN)
    {
      while (len < left && expr[len] == expr[0])
	++len;
    }
  return (len);
}

/*
** Reads the token that starts at the beginning of expr (all the
** consecutive digits for a number, all the consecutive identical
** parentheses for a run of them, a single character otherwise) and
** appends it to tokens. Returns STATUS_ERR_SYNTAX if the character belongs
** neither to the base nor to the operators, STATUS_ERR_ALLOC if an
** allocation fails.
**
** Called by: bistro_lex
*/
static t_status	lexer_push_token(t_list *tokens, const char *expr,
				 size_t left, const t_syntax *syntax)
{
  t_role	role;
  t_token	*token;
  size_t	len;
  t_status	status;

  token = NULL;
  status = STATUS_ERR_SYNTAX;
  role = syntax_classify(syntax, expr[0]);
  len = lexer_token_len(expr, left, syntax, role);
  if (role != ROLE_NONE)
    {
      token = lexer_token_new(tokens->pool, role, expr, len);
      status = (token == NULL) ? STATUS_ERR_ALLOC : STATUS_OK;
    }
  if (status == STATUS_OK && list_push_back(tokens, token) == FALSE)
    {
      if (tokens->pool == NULL)
	lexer_token_delete(token);
      status = STATUS_ERR_ALLOC;
    }
  return (status);
}

/*
** The room a token of len characters will take in the pool: the token,
** its list node, in EVAL=tree its tree node (except for a parenthesis)
** and, in the copy version, its text.
**
** Called by: lexer_pool_size
*/
static size_t	lexer_token_size(t_role role, size_t len, t_eval_mode mode)
{
  size_t	size;

  size = pool_size(sizeof(t_token)) + pool_size(sizeof(t_list_node));
  if (mode == BISTRO_MODE_TREE
      && role != ROLE_OPEN_PAREN && role != ROLE_CLOSE_PAREN)
    size = size + pool_size(sizeof(t_binary_tree));
#ifdef	TOKEN_COPY
  size = size + pool_size(len + 1);
#else
  (void)len;
#endif
  return (size);
}

/*
** A first pass that allocates nothing: the exact room needed for all the
** tokens, their list nodes and the tree nodes. It splits the text
** exactly like the lexer, with the 256-entry table.
**
** Called by: lexer_reserve
*/
static size_t	lexer_pool_size(const t_bistro *bistro)
{
  const t_text	*text;
  t_role	role;
  size_t	pos;
  size_t	len;
  size_t	size;

  text = &bistro->expr;
  pos = 0;
  size = 0;
  while (pos < text->len)
    {
      role = syntax_classify(&bistro->syntax, text->str[pos]);
      len = lexer_token_len(text->str + pos, text->len - pos,
			    &bistro->syntax, role);
      my_add_size(size, lexer_token_size(role, len, bistro->eval_mode), &size);
      pos = pos + len;
    }
  return (size);
}

/*
** With a pool, reserves in one go the exact room for the tokens, their
** list nodes and the tree nodes.
**
** Called by: bistro_lex
*/
static t_status	lexer_reserve(t_bistro *bistro)
{
  t_pool	*pool;
  t_status	status;

  status = STATUS_OK;
  pool = bistro->tokens.pool;
  if (pool != NULL && bistro->expr.len > 0
      && pool_reserve(pool, lexer_pool_size(bistro)) == FALSE)
    status = STATUS_ERR_ALLOC;
  return (status);
}

/*
** On the first error: records it with its position, and gives back
** every token read so far.
**
** Called by: bistro_lex
*/
static void	lexer_fail(t_bistro *bistro, t_status status, size_t pos)
{
  error_set(&bistro->error, status, pos, bistro->expr.str[pos]);
  COUNTER_RELEASE(&bistro->memory.token_counter, bistro->tokens.count);
  list_destroy(&bistro->tokens, &lexer_token_delete);
}

/*
** Splits the bistro's expression into tokens, stored in bistro->tokens (empty
** at first). The lexer knows nothing about precedence: it only
** recognizes a number (consecutive digits), an operator or a
** parenthesis. A null byte is an unknown character, not the end. On the
** first error, it records it, empties the list and stops.
**
** Called by: bistro_eval (bistro_eval.c)
*/
t_status	bistro_lex(t_bistro *bistro)
{
  const t_token	*token;
  const t_text	*text;
  size_t	pos;
  t_status	status;

  BISTRO_ASSERT(bistro != NULL && bistro->tokens.count == 0);
  text = &bistro->expr;
  pos = 0;
  status = lexer_reserve(bistro);
  while (pos < text->len && status == STATUS_OK)
    {
      status = lexer_push_token(&bistro->tokens, text->str + pos,
				text->len - pos, &bistro->syntax);
      token = list_back(&bistro->tokens);
      pos = (status == STATUS_OK) ? pos + token->len : pos;
    }
  COUNTER_CREATE(&bistro->memory.token_counter, bistro->tokens.count);
  if (status != STATUS_OK)
    lexer_fail(bistro, status, pos);
  return (status);
}

/*
** The lexer on demand (EVAL=stream): the token that starts at *pos, as
** a view into the text (nothing is allocated), and *pos moves past it.
** Returns FALSE on a character outside the base and the operators,
** after recording the error at its position.
**
** Called by: parser_check (parser_check.c), parser_fetch (parser.c)
*/
t_bool		lexer_next_token(t_bistro *bistro, size_t *pos, t_token *token)
{
  const char	*at;
  t_role	role;

  at = bistro->expr.str + *pos;
  role = syntax_classify(&bistro->syntax, *at);
  if (role == ROLE_NONE)
    error_set(&bistro->error, STATUS_ERR_SYNTAX, *pos, *at);
  else
    {
      lexer_token_view(token, role, at, lexer_token_len(at, bistro->expr.len
						    - *pos, &bistro->syntax,
							role));
      *pos = *pos + token->len;
    }
  return ((role != ROLE_NONE) ? TRUE : FALSE);
}
