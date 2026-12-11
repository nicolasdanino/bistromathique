/*
** tests_parser.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include <stdlib.h>
#include <string.h>
#include "unit.h"
#include "bistro.h"
#include "token.h"
#include "parser.h"
#include "xlib.h"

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
** Writes the tree in prefix notation, like parser_print: (+ 2 (* 3 (-
** 4))).
*/
static void	dump(const t_binary_tree *t, char *buf)
{
  const t_token	*tok;

  tok = t->data;
  if (tok->type == TOKEN_NUMBER)
    {
      strncat(buf, tok->lexeme, tok->len);
      return ;
    }
  strcat(buf, "(");
  strncat(buf, tok->lexeme, tok->len);
  strcat(buf, " ");
  if (t->left != NULL)
    {
      dump(t->left, buf);
      strcat(buf, " ");
    }
  dump(t->right, buf);
  strcat(buf, ")");
}

/*
** expected: the expected tree, or NULL if the expression is invalid.
*/
static int	tree_is(const char *expr, const char *expected)
{
  t_list	tokens;
  t_binary_tree	*t;
  char		buf[4096];
  int		ok;

  buf[0] = '\0';
  t = NULL;
  if (lex(expr, std(), &tokens) == STATUS_OK)
    {
      g_bistro.tokens = tokens;
      bistro_parse(&g_bistro);
      t = g_bistro.ast;
    }
  if (t != NULL)
    dump(t, buf);
  ok = expected ? (t != NULL && strcmp(buf, expected) == 0) : (t == NULL);
  if (!ok)
    fprintf(stderr, "      \"%s\": got %s, expected %s\n", expr,
	    t ? buf : "error", expected ? expected : "error");
  parser_delete(t, NULL);
  list_destroy(&tokens, &lexer_token_delete);
  return (ok);
}

static void	precedence(void)
{
  CHECK(tree_is("2+3*4", "(+ 2 (* 3 4))"));
  CHECK(tree_is("2*3+4", "(+ (* 2 3) 4)"));
  CHECK(tree_is("1+2*3-4/5%6", "(- (+ 1 (* 2 3)) (% (/ 4 5) 6))"));
}

static void	left_associativity(void)
{
  CHECK(tree_is("8-3-2", "(- (- 8 3) 2)"));
  CHECK(tree_is("64/4/2", "(/ (/ 64 4) 2)"));
}

static void	parentheses(void)
{
  CHECK(tree_is("(2+3)*4", "(* (+ 2 3) 4)"));
  CHECK(tree_is("((((7))))", "7"));
  CHECK(tree_is("2*(3-(4+5))", "(* 2 (- 3 (+ 4 5)))"));
}

static void	unary_operators(void)
{
  CHECK(tree_is("-3", "(- 3)"));
  CHECK(tree_is("+3", "(+ 3)"));
  CHECK(tree_is("2*-3", "(* 2 (- 3))"));
  CHECK(tree_is("--++-6*12", "(* (- (- (+ (+ (- 6))))) 12)"));
  CHECK(tree_is("-(2+3)", "(- (+ 2 3))"));
}

static void	syntax_errors(void)
{
  CHECK(tree_is("", NULL));
  CHECK(tree_is("2+", NULL));
  CHECK(tree_is("(2", NULL));
  CHECK(tree_is("2)", NULL));
  CHECK(tree_is("()", NULL));
  CHECK(tree_is("2*/3", NULL));
  CHECK(tree_is("6(12)", NULL));
  CHECK(tree_is("(1)(2)", NULL));
  CHECK(tree_is("-(12-(4*32)", NULL));
}

/*
** EVAL=rpn: the tokens of expr, reordered in Reverse Polish Notation,
** written like "2 3 4 u- * +" (u for a unary operator).
*/
static int	rpn_is(const char *expr, const char *expected)
{
  t_bistro	b;
  t_list_node	*it;
  t_token	*t;
  char		buf[256];
  int		ok;

  bistro_init(&b);
  b.eval_mode = BISTRO_MODE_RPN;
  syntax_init(&b.syntax, "0123456789", "()+-*/%");
  b.expr.str = expr;
  b.expr.len = strlen(expr);
  buf[0] = '\0';
  ok = (bistro_lex(&b) == STATUS_OK && parser_build_rpn(&b) == STATUS_OK);
  for (it = b.rpn.first; ok && it != NULL; it = it->next)
    {
      t = it->data;
      sprintf(buf + strlen(buf), "%s%s%.*s", buf[0] ? " " : "",
	      t->type == TOKEN_UNARY ? "u" : "", (int)t->len, t->lexeme);
    }
  ok = ok && strcmp(buf, expected) == 0;
  if (!ok)
    fprintf(stderr, "      \"%s\": got \"%s\", expected \"%s\"\n",
	    expr, buf, expected);
  bistro_destroy(&b);
  return (ok);
}

static void	rpn_order(void)
{
  CHECK(rpn_is("2+3*-4", "2 3 4 u- * +"));
  CHECK(rpn_is("8-3-2", "8 3 - 2 -"));
  CHECK(rpn_is("--++-6*12", "6 u- u+ u+ u- u- 12 *"));
  CHECK(rpn_is("(1+2)*3", "1 2 + 3 *"));
  CHECK(rpn_is("((((7))))", "7"));
  CHECK(rpn_is("-(2+3)", "2 3 + u-"));
  CHECK(rpn_is("2*(3+4)%5", "2 3 4 + * 5 %"));
  CHECK(rpn_is("1+2*3-4/5%6", "1 2 3 * + 4 5 / 6 % -"));
}

/*
** EVAL=stream keeps no tokens, and checks the whole syntax before it
** computes anything: a syntax error at the very end means no number
** was ever made.
*/
static void	stream_mode(void)
{
  t_bistro	b;

  bistro_init(&b);
  b.eval_mode = BISTRO_MODE_STREAM;
  syntax_init(&b.syntax, "0123456789", "()+-*/%");
  b.expr.str = "123456789*987654321+(";
  b.expr.len = strlen(b.expr.str);
  CHECK(bistro_eval(&b) == STATUS_ERR_SYNTAX);
  CHECK(b.memory.big_integer_counter.created == 0 && b.tokens.count == 0);
  b.expr.str = "(1+2)*-3";
  b.expr.len = strlen(b.expr.str);
  CHECK(bistro_eval(&b) == STATUS_OK && strcmp(b.result, "-9") == 0);
  CHECK(b.memory.token_counter.created == 0 && b.tokens.count == 0);
  CHECK(b.rpn.count == 0 && b.ast == NULL);
  bistro_destroy(&b);
}

/*
** The first pass of EVAL=stream, parser_check: two variables, not a
** single allocation, and the same errors at the same places as the
** parser (the error tables of tests_eval.c and tests_edge.c run the
** three modes; here, the runs of parentheses and the end).
*/
static int	check_gives(const char *expr, t_status status, size_t pos)
{
  t_bistro	b;
  size_t	calls;
  int		ok;

  bistro_init(&b);
  syntax_init(&b.syntax, "0123456789", "()+-*/%");
  b.expr.str = expr;
  b.expr.len = strlen(expr);
  calls = xtest_calls();
  ok = parser_check(&b) == status && xtest_calls() == calls;
  ok = ok && (status == STATUS_OK || b.error.pos == pos);
  if (!ok)
    fprintf(stderr, "      \"%s\": %d at %zu\n", expr, b.error.status,
	    b.error.pos);
  bistro_destroy(&b);
  return (ok);
}

static void	stream_check(void)
{
  CHECK(check_gives("-(12*(13+15/5*(6/(12+14%(30%5+(10*25)-46)+16)-20)/43)"
		    "*20)*(-(12-98*42)*(16+63-50/3))", STATUS_OK, 0));
  CHECK(check_gives("((1)+2)))", STATUS_ERR_SYNTAX, 7));
  CHECK(check_gives("(3)))", STATUS_ERR_SYNTAX, 3));
  CHECK(check_gives("(((3))", STATUS_ERR_SYNTAX, 6));
  CHECK(check_gives("--++-6(12)", STATUS_ERR_SYNTAX, 6));
  CHECK(check_gives("3+", STATUS_ERR_SYNTAX, 2));
  CHECK(check_gives("", STATUS_ERR_SYNTAX, 0));
  CHECK(check_gives("()", STATUS_ERR_SYNTAX, 1));
  CHECK(check_gives("2*/3", STATUS_ERR_SYNTAX, 2));
  CHECK(check_gives("12a", STATUS_ERR_SYNTAX, 2));
  CHECK(check_gives("5/0", STATUS_OK, 0));
}

const t_test		g_parser_tests[] =
{
  {"precedence: * / % before + -", &precedence},
  {"left associativity", &left_associativity},
  {"parentheses", &parentheses},
  {"unary operators", &unary_operators},
  {"syntax errors", &syntax_errors},
  {"EVAL=rpn: the tokens in Reverse Polish Notation", &rpn_order},
  {"EVAL=stream: no tokens kept, the syntax checked first", &stream_mode},
  {"EVAL=stream: the syntax check allocates nothing", &stream_check},
  {NULL, NULL}
};
