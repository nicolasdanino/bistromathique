/*
** token.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 14:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 14:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_TOKEN_H_
# define	BISTRO_TOKEN_H_

# include	"syntax.h"
# include	"pool.h"

/*
** A token: a piece of the expression that has a meaning.
*/
typedef enum	e_token_type
{
  TOKEN_NUMBER,		/* a number: "12" */
  TOKEN_OPERATOR,	/* an operator: "+", "-", "*", "/", "%" */
  TOKEN_UNARY,		/* an operator in front of its only operand: -x, +x
			   (set by the parser, which alone can tell) */
  TOKEN_OPEN_PAREN,	/* "(" */
  TOKEN_CLOSE_PAREN	/* ")" */
}		t_token_type;

/*
** Two versions of a token's text, chosen at compile time:
** - by default, a view: text points right into the expression, which
**   must therefore live as long as the tokens;
** - with make TOKEN=copy (-DTOKEN_COPY), an allocated copy (in the
**   pool if there is one).
** In both cases, text is not terminated by '\0': len characters are
** read.
*/
typedef struct	s_token
{
  t_token_type	type;	/* its kind */
  t_role	role;	/* for an operator: which one (ROLE_ADDITION...) */
  const char	*lexeme;	/* where to read its text */
  size_t	len;	/* the length of the text */
# ifdef	TOKEN_COPY
  char		*copy;	/* the copy of its text it owns (text points to it);
			   NULL for a view, like the tokens of EVAL=stream */
# endif
}		t_token;

t_token		*lexer_token_new(t_pool *pool, t_role role, const char *text,
				 size_t len);
void		lexer_token_view(t_token *token, t_role role, const char *text,
				 size_t len);
void		lexer_token_delete(void *ptr);
size_t		lexer_token_pos(const t_token *token, const char *expr);
void		lexer_token_print(const void *token, void *fd);
void		lexer_token_write(const t_token *token, int fd);

#endif		/* !BISTRO_TOKEN_H_ */
