/*
** tests_edge.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <string.h>
#include "unit.h"
#include "bistro.h"
#include "test_edge.h"

/*
** Edge cases, each checked against the independent Python reference
** of test/fuzz.py before being written here: zeros, -1 and the signs
** of / and %, double operators, parentheses left open or closed too
** often, implicit multiplication (refused, like the subject's example
** "--++-6(12)"), digits used as operators and operator characters used
** as digits.
*/

static const t_edge	g_zeros[] =
{
  {"0", "0123456789", "()+-*/%", "0"},
  {"000", "0123456789", "()+-*/%", "0"},
  {"-0", "0123456789", "()+-*/%", "0"},
  {"--0", "0123456789", "()+-*/%", "0"},
  {"0-0", "0123456789", "()+-*/%", "0"},
  {"0*5", "0123456789", "()+-*/%", "0"},
  {"5*0", "0123456789", "()+-*/%", "0"},
  {"0/5", "0123456789", "()+-*/%", "0"},
  {"0%5", "0123456789", "()+-*/%", "0"},
  {"0/-5", "0123456789", "()+-*/%", "0"},
  {"-0%5", "0123456789", "()+-*/%", "0"},
  {"00012-0012", "0123456789", "()+-*/%", "0"},
  {"5/0", "0123456789", "()+-*/%", "syntax error"},
  {"5%0", "0123456789", "()+-*/%", "syntax error"},
  {"0/0", "0123456789", "()+-*/%", "syntax error"},
  {"5/(3-3)", "0123456789", "()+-*/%", "syntax error"},
  {"5%-0", "0123456789", "()+-*/%", "syntax error"},
  {NULL, NULL, NULL, NULL}
};

static const t_edge	g_minus_one[] =
{
  {"-1", "0123456789", "()+-*/%", "-1"},
  {"-1*-1", "0123456789", "()+-*/%", "1"},
  {"-1-1", "0123456789", "()+-*/%", "-2"},
  {"1/-1", "0123456789", "()+-*/%", "-1"},
  {"-1/1", "0123456789", "()+-*/%", "-1"},
  {"-1/2", "0123456789", "()+-*/%", "0"},
  {"-1%2", "0123456789", "()+-*/%", "-1"},
  {"1%-2", "0123456789", "()+-*/%", "1"},
  {"-1%-2", "0123456789", "()+-*/%", "-1"},
  {"-1/-1", "0123456789", "()+-*/%", "1"},
  {"-7/2", "0123456789", "()+-*/%", "-3"},
  {"7/-2", "0123456789", "()+-*/%", "-3"},
  {"-7%2", "0123456789", "()+-*/%", "-1"},
  {"7%-2", "0123456789", "()+-*/%", "1"},
  {"(-1)*(-1)*(-1)", "0123456789", "()+-*/%", "-1"},
  {"-(-1)", "0123456789", "()+-*/%", "1"},
  {NULL, NULL, NULL, NULL}
};

static const t_edge	g_double_operators[] =
{
  {"3++4", "0123456789", "()+-*/%", "7"},
  {"3+-4", "0123456789", "()+-*/%", "-1"},
  {"3--4", "0123456789", "()+-*/%", "7"},
  {"3-+4", "0123456789", "()+-*/%", "-1"},
  {"3**4", "0123456789", "()+-*/%", "syntax error"},
  {"3*-4", "0123456789", "()+-*/%", "-12"},
  {"3/-4", "0123456789", "()+-*/%", "0"},
  {"3%-4", "0123456789", "()+-*/%", "3"},
  {"3*+4", "0123456789", "()+-*/%", "12"},
  {"3//4", "0123456789", "()+-*/%", "syntax error"},
  {"3%%4", "0123456789", "()+-*/%", "syntax error"},
  {"3*/4", "0123456789", "()+-*/%", "syntax error"},
  {"3+*4", "0123456789", "()+-*/%", "syntax error"},
  {"3+", "0123456789", "()+-*/%", "syntax error"},
  {"*3", "0123456789", "()+-*/%", "syntax error"},
  {"/3", "0123456789", "()+-*/%", "syntax error"},
  {"+3", "0123456789", "()+-*/%", "3"},
  {"---3", "0123456789", "()+-*/%", "-3"},
  {"3-", "0123456789", "()+-*/%", "syntax error"},
  {"3++", "0123456789", "()+-*/%", "syntax error"},
  {NULL, NULL, NULL, NULL}
};

static const t_edge	g_parentheses[] =
{
  {"(3", "0123456789", "()+-*/%", "syntax error"},
  {"3)", "0123456789", "()+-*/%", "syntax error"},
  {"((3)", "0123456789", "()+-*/%", "syntax error"},
  {"(3))", "0123456789", "()+-*/%", "syntax error"},
  {"(", "0123456789", "()+-*/%", "syntax error"},
  {")", "0123456789", "()+-*/%", "syntax error"},
  {"()", "0123456789", "()+-*/%", "syntax error"},
  {"(()", "0123456789", "()+-*/%", "syntax error"},
  {")(", "0123456789", "()+-*/%", "syntax error"},
  {"(((((3)))))", "0123456789", "()+-*/%", "3"},
  {"((3+4)", "0123456789", "()+-*/%", "syntax error"},
  {"-(3", "0123456789", "()+-*/%", "syntax error"},
  {"(3+)", "0123456789", "()+-*/%", "syntax error"},
  {"(+3)", "0123456789", "()+-*/%", "3"},
  {"(-)", "0123456789", "()+-*/%", "syntax error"},
  {NULL, NULL, NULL, NULL}
};

static const t_edge	g_implicit_multiplication[] =
{
  {"3(4*5)", "0123456789", "()+-*/%", "syntax error"},
  {"(3)(4)", "0123456789", "()+-*/%", "syntax error"},
  {"(3)4", "0123456789", "()+-*/%", "syntax error"},
  {"3(4)", "0123456789", "()+-*/%", "syntax error"},
  {"2(3)", "0123456789", "()+-*/%", "syntax error"},
  {"-(2)(3)", "0123456789", "()+-*/%", "syntax error"},
  {NULL, NULL, NULL, NULL}
};

static const t_edge	g_digits_as_operators[] =
{
  {"b2c", "abcdefghij", "0123456", "d"},
  {"b4c", "abcdefghij", "0123456", "c"},
  {"0b2c1", "abcdefghij", "0123456", "d"},
  {"b3b", "abcdefghij", "0123456", "a"},
  {"3b", "abcdefghij", "0123456", "3b"},
  {"b22c", "abcdefghij", "0123456", "d"},
  {"b5a", "abcdefghij", "0123456", "syntax error"},
  {"b6a", "abcdefghij", "0123456", "syntax error"},
  {"0b", "abcdefghij", "0123456", "syntax error"},
  {"b0c1", "abcdefghij", "0123456", "syntax error"},
  {NULL, NULL, NULL, NULL}
};

static const t_edge	g_operators_as_digits[] =
{
  {"-+*", "+-*/", "0123456", "-+*"},
  {"-*2+", "+-*/", "0123456", "-*"},
  {"3-", "+-*/", "0123456", "3-"},
  {"/4/", "+-*/", "0123456", "*-"},
  {"-3-", "+-*/", "0123456", "+"},
  {"0-1", "+-*/", "0123456", "-"},
  {"()", "()+-*/%", "abcdefg", ")"},
  {")c(", "()+-*/%", "abcdefg", ")"},
  {"+d*", "()+-*/%", "abcdefg", "d+"},
  {NULL, NULL, NULL, NULL}
};

/*
** Each expression must print exactly what is expected: the result, or
** the message of its error.
*/
static const char	*g_modes[] = {"tree", "rpn", "stream"};

/*
** Each expression must print exactly what is expected, in each of the
** three evaluation modes (EVAL=tree, rpn, stream): they must agree.
*/
/*
** One edge case in one mode: its result, or the message of its error, is
** the expected one.
*/
static int	edge_ok(const t_edge *edge, int mode)
{
  t_bistro	b;
  t_status	status;
  const char	*shown;
  int		ok;

  bistro_init(&b);
  b.eval_mode = (t_eval_mode)mode;
  status = syntax_init(&b.syntax, edge->base, edge->ops);
  b.expr.str = edge->expr;
  b.expr.len = strlen(edge->expr);
  status = (status == STATUS_OK) ? bistro_eval(&b) : status;
  shown = (status == STATUS_OK) ? b.result : status_message(status);
  ok = (strcmp(shown, edge->expected) == 0);
  if (!ok)
    fprintf(stderr, "      \"%s\" (base \"%s\", ops \"%s\", %s): got"
	    " \"%s\", expected \"%s\"\n", edge->expr, edge->base,
	    edge->ops, g_modes[mode], shown, edge->expected);
  bistro_destroy(&b);
  return (ok);
}

int		edges_ok(const t_edge *edges)
{
  int		ok;
  int		i;
  int		mode;

  ok = 1;
  for (i = 0, mode = 0; edges[i].expr != NULL; mode = (mode + 1) % 3,
	 i += (mode == 0))
    ok = edge_ok(&edges[i], mode) && ok;
  return (ok);
}

static void	zeros(void)
{
  CHECK(edges_ok(g_zeros));
}

static void	minus_one(void)
{
  CHECK(edges_ok(g_minus_one));
}

static void	double_operators(void)
{
  CHECK(edges_ok(g_double_operators));
}

static void	parentheses(void)
{
  CHECK(edges_ok(g_parentheses));
}

static void	implicit_multiplication(void)
{
  CHECK(edges_ok(g_implicit_multiplication));
}

static void	digits_as_operators(void)
{
  CHECK(edges_ok(g_digits_as_operators));
}

static void	operators_as_digits(void)
{
  CHECK(edges_ok(g_operators_as_digits));
}

const t_test		g_edge_tests[] =
{
  {"zeros: 0, 000, -0, 0/x, x%0, 5/(3-3)", &zeros},
  {"-1 and the signs of / and %", &minus_one},
  {"double operators: 3++4, 3--4, 3*-4, 3**4, 3//4", &double_operators},
  {"parentheses: (3, 3), ((3), (), )(", &parentheses},
  {"implicit multiplication refused: 3(4*5), (3)(4)", &implicit_multiplication},
  {"digits as operators (ops \"0123456\")", &digits_as_operators},
  {"operator characters as digits (base \"+-*/\")", &operators_as_digits},
  {NULL, NULL}
};
