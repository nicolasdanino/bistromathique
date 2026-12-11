/*
** syntax.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "syntax.h"
#include "debug.h"

/*
** Checks one string of symbols, marking its bytes in seen (one slot per
** byte): false for a byte already seen (a duplicate, or a byte of the
** base again among the operators). A symbol is a byte, as the shell gives
** it: any distinct bytes make a base, whatever they would mean as text.
**
** Called by: syntax_verify
*/
static t_bool	syntax_mark_unique(const char *str, unsigned char *seen)
{
  size_t	i;
  unsigned char	c;
  t_bool	ok;

  ok = TRUE;
  i = 0;
  while (ok == TRUE && str[i] != '\0')
    {
      c = (unsigned char)str[i];
      if (seen[c] != 0)
	ok = FALSE;
      else
	seen[c] = 1;
      ++i;
    }
  return (ok);
}

/*
** Verifies the base and the operators, before anything is stored: the
** base has from 2 to SYNTAX_NO_DIGIT - 1 digits, there are exactly
** SYNTAX_OPS_LEN operators, and no byte appears twice, in either or in
** both. A faulty base is reported first.
**
** Called by: syntax_init
*/
static t_status	syntax_verify(const char *base, const char *ops)
{
  unsigned char	seen[SYNTAX_TABLE_SIZE];
  t_status	status;

  my_memset(seen, 0, SYNTAX_TABLE_SIZE);
  status = STATUS_OK;
  if (my_strlen(base) < 2 || my_strlen(base) >= SYNTAX_NO_DIGIT
      || syntax_mark_unique(base, seen) == FALSE)
    status = STATUS_ERR_BASE;
  else if (my_strlen(ops) != SYNTAX_OPS_LEN
	   || syntax_mark_unique(ops, seen) == FALSE)
    status = STATUS_ERR_OPS;
  return (status);
}

/*
** Stores the digits of the verified base: each is a ROLE_DIGIT, and its
** value is its position in the base.
**
** Called by: syntax_init
*/
static void	syntax_fill_base(t_syntax *syntax)
{
  size_t	i;
  unsigned char	c;

  i = 0;
  while (i < syntax->base_len)
    {
      c = (unsigned char)syntax->base[i];
      syntax->role_of[c] = ROLE_DIGIT;
      syntax->digit_of[c] = (unsigned char)i;
      ++i;
    }
}

/*
** Stores the seven verified operators: the role of ops[i] is i.
**
** Called by: syntax_init
*/
static void	syntax_fill_ops(t_syntax *syntax)
{
  size_t	i;

  i = 0;
  while (i < SYNTAX_OPS_LEN)
    {
      syntax->role_of[(unsigned char)syntax->ops[i]] = (t_role)i;
      ++i;
    }
}

/*
** Verifies the base and the operators, then fills both tables: every
** byte first stands for nothing, then the digits and the operators take
** their slots.
**
** Called by: bistro_run (bistro_run.c), eval_expr (eval_expr.c)
*/
t_status	syntax_init(t_syntax *syntax, const char *base,
			    const char *ops)
{
  size_t	i;
  t_status	status;

  BISTRO_ASSERT(syntax != NULL && base != NULL && ops != NULL);
  i = 0;
  syntax->base = base;
  syntax->ops = ops;
  syntax->base_len = my_strlen(base);
  my_memset(syntax->digit_of, SYNTAX_NO_DIGIT, SYNTAX_TABLE_SIZE);
  while (i < SYNTAX_TABLE_SIZE)
    {
      syntax->role_of[i] = ROLE_NONE;
      ++i;
    }
  status = syntax_verify(base, ops);
  if (status == STATUS_OK)
    {
      syntax_fill_base(syntax);
      syntax_fill_ops(syntax);
    }
  return (status);
}

/*
** What c stands for: a single read in the table.
**
** Called by: lexer_next_token (lexer.c), lexer_pool_size (lexer.c),
**            lexer_push_token (lexer.c), lexer_token_len (lexer.c)
*/
t_role	syntax_classify(const t_syntax *syntax, char c)
{
  t_role	role;

  BISTRO_ASSERT(syntax != NULL);
  role = syntax->role_of[(unsigned char)c];
  return (role);
}
