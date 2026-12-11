/*
** tests_lexer.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 14:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 15:00:00 2026 Nicolas Danino
*/

#include <stdlib.h>
#include <string.h>
#include "unit.h"
#include "bistro.h"
#include "token.h"

/*
** The default syntax, prepared on the first call.
*/
static const t_syntax	*std(void)
{
  static t_syntax	s;
  static int		ready;

  if (!ready)
    syntax_init(&s, SYNTAX_DEFAULT_BASE, SYNTAX_DEFAULT_OPS);
  ready = 1;
  return (&s);
}

static t_bistro	g_bistro;

static t_status	lex(const char *expr, const t_syntax *s, t_list *tokens)
{
  t_status	status;

  bistro_init(&g_bistro);
  list_init(&g_bistro.tokens);
  g_bistro.syntax = *s;
  g_bistro.expr.str = expr;
  g_bistro.expr.len = strlen(expr);
  status = bistro_lex(&g_bistro);
  *tokens = g_bistro.tokens;
  list_init(&g_bistro.tokens);
  return (status);
}

/*
** Splits expr and sums the tokens up in a string: N or O followed by the
** text for a number or an operator, ( or ) for a parenthesis (whatever
** its character). "12+3" gives "N12 O+ N3".
*/
static int	tokens_are(const char *expr, const t_syntax *s,
			   const char *expected)
{
  static const char	letters[] = "NOU()";
  t_list	tokens;
  t_list_node	*it;
  char		buf[4096];
  char		one[256];
  int		ok;

  buf[0] = '\0';
  ok = (lex(expr, s, &tokens) == STATUS_OK);
  for (it = tokens.first; ok && it != NULL; it = it->next)
    {
      sprintf(one, "%s%c%.*s", buf[0] ? " " : "",
	      letters[((t_token *)it->data)->type],
	      ((t_token *)it->data)->type >= TOKEN_OPEN_PAREN
	      ? 0 : (int)((t_token *)it->data)->len,
	      ((t_token *)it->data)->lexeme);
      strcat(buf, one);
    }
  if (ok)
    ok = (strcmp(buf, expected) == 0);
  if (!ok)
    fprintf(stderr, "      \"%s\": got \"%s\", expected \"%s\"\n",
	    expr, buf, expected);
  list_destroy(&tokens, &lexer_token_delete);
  return (ok);
}

static void	simple_expressions(void)
{
  CHECK(tokens_are("12+3", std(), "N12 O+ N3"));
  CHECK(tokens_are("7", std(), "N7"));
  CHECK(tokens_are("1234567890", std(), "N1234567890"));
}

static void	parentheses(void)
{
  CHECK(tokens_are("(1+23)*456", std(), "( N1 O+ N23 ) O* N456"));
  CHECK(tokens_are("((7))", std(), "( N7 )"));
  CHECK(tokens_are("(()", std(), "( )"));
  CHECK(tokens_are(")()(", std(), ") ( ) ("));
}

static void	no_priorities_in_the_lexer(void)
{
  CHECK(tokens_are("--++-6*12", std(), "O- O- O+ O+ O- N6 O* N12"));
  CHECK(tokens_are("2+*3", std(), "N2 O+ O* N3"));
  CHECK(tokens_are(")(", std(), ") ("));
}

static void	custom_syntax(void)
{
  t_syntax	letters;
  t_syntax	spaced;
  t_list	tokens;

  syntax_init(&letters, SYNTAX_DEFAULT_BASE, "{}vwxyz");
  syntax_init(&spaced, "~^@!;i &[]", SYNTAX_DEFAULT_OPS);
  CHECK(tokens_are("3v6", &letters, "N3 Ov N6"));
  CHECK(tokens_are("{1}", &letters, "( N1 )"));
  CHECK(tokens_are("i &-;", &spaced, "Ni & O- N;"));
  CHECK(lex("3v6", &letters, &tokens) == STATUS_OK);
  CHECK(((t_token *)tokens.first->next->data)->role == ROLE_ADDITION);
  list_destroy(&tokens, &lexer_token_delete);
}

static void	unknown_characters(void)
{
  t_list	tokens;

  CHECK(lex("12a", std(), &tokens) == STATUS_ERR_SYNTAX && tokens.count == 0);
  CHECK(lex("2 + 3", std(), &tokens) == STATUS_ERR_SYNTAX
	&& tokens.first == NULL);
  CHECK(lex("", std(), &tokens) == STATUS_OK && tokens.count == 0);
}

static void	doubly_linked(void)
{
  t_list	tokens;
  t_list_node	*n;

  CHECK(lex("1+2", std(), &tokens) == STATUS_OK);
  n = tokens.first;
  CHECK(tokens.count == 3);
  CHECK(n->prev == NULL);
  CHECK(n->next->prev == n);
  CHECK(n->next->next == tokens.last);
  CHECK(tokens.last->prev == n->next);
  CHECK(tokens.last->next == NULL);
  list_destroy(&tokens, &lexer_token_delete);
  CHECK(tokens.first == NULL && tokens.last == NULL && tokens.count == 0);
}

static void	long_expression(void)
{
  char		*expr;
  t_list	tokens;
  int		i;

  expr = malloc(2000002);
  expr[0] = '1';
  for (i = 1; i < 2000001; i += 2)
    {
      expr[i] = '+';
      expr[i + 1] = '1';
    }
  expr[2000001] = '\0';
  CHECK(lex(expr, std(), &tokens) == STATUS_OK);
  CHECK(tokens.count == 2000001);
  list_destroy(&tokens, &lexer_token_delete);
  free(expr);
}

/*
** A run of identical parentheses is one token, whose length is the
** number of parentheses: "((((" costs one token instead of four.
*/
static void	parenthesis_runs(void)
{
  t_list	tokens;
  t_token	*t;

  CHECK(lex("((((12))", std(), &tokens) == STATUS_OK && tokens.count == 3);
  t = tokens.first->data;
  CHECK(t->type == TOKEN_OPEN_PAREN && t->len == 4);
  t = tokens.last->data;
  CHECK(t->type == TOKEN_CLOSE_PAREN && t->len == 2);
  list_destroy(&tokens, &lexer_token_delete);
  CHECK(lex("(+(", std(), &tokens) == STATUS_OK && tokens.count == 3);
  list_destroy(&tokens, &lexer_token_delete);
}

const t_test		g_lexer_tests[] =
{
  {"simple expressions", &simple_expressions},
  {"parentheses", &parentheses},
  {"the lexer ignores precedence and syntax", &no_priorities_in_the_lexer},
  {"custom base and operators", &custom_syntax},
  {"unknown characters refused", &unknown_characters},
  {"doubly linked list", &doubly_linked},
  {"2 000 001 tokens", &long_expression},
  {"a run of parentheses is one token", &parenthesis_runs},
  {NULL, NULL}
};
