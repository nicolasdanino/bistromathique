/*
** tests_faults.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <string.h>
#include "unit.h"
#include "bistro.h"
#include "xlib.h"

/*
** The evaluation mode of the current run (survives_every_failure goes
** through the three).
*/
static t_eval_mode	g_mode = BISTRO_MODE_TREE;

/*
** Fault injection, with no outside tool: xmalloc (test build) makes the
** n-th allocation fail. For an expression that needs N allocations,
** every n from 1 to N is tried, and each time:
**   - the status is STATUS_ERR_ALLOC (or the expression's own error, if
**     it was found before the failing allocation);
**   - no big number is still live (the bistro's counter);
**   - once the bistro is destroyed, every allocation has been freed
**     (xtest_live, the count of allocations not yet freed).
** In each of the three modes. An expression must need at least one
** allocation, except a syntax error: every mode checks the syntax first
** (parser_check), which refuses it without allocating anything.
*/
static t_status	eval_once(const char *expr, const char *base, const char *ops,
			  size_t fail_at)
{
  t_bistro	b;
  t_status	status;
  size_t	live;

  live = xtest_live();
  bistro_init(&b);
  b.eval_mode = g_mode;
  syntax_init(&b.syntax, base, ops);
  b.expr.str = expr;
  b.expr.len = strlen(expr);
  xtest_fail_at(fail_at);
  status = bistro_eval(&b);
  CHECK(b.memory.big_integer_counter.live == 0);
  bistro_destroy(&b);
  CHECK(xtest_live() == live);
  return (status);
}

static int	survives_in_mode(const char *expr, const char *base,
				 const char *ops)
{
  t_status	normal;
  t_status	status;
  size_t	total;
  size_t	n;
  int		ok;

  normal = eval_once(expr, base, ops, 0);
  total = xtest_calls();
  ok = (total > 0 || normal == STATUS_ERR_SYNTAX);
  for (n = 1; n <= total; ++n)
    {
      status = eval_once(expr, base, ops, n);
      if (status != STATUS_ERR_ALLOC && status != normal)
	{
	  fprintf(stderr, "      \"%.30s\" (mode %d): allocation %zu of"
		  " %zu failed, status %d\n", expr, g_mode, n, total, status);
	  ok = 0;
	}
    }
  return (ok);
}

static int	survives_every_failure(const char *expr, const char *base,
				       const char *ops)
{
  int		ok;

  ok = 1;
  for (g_mode = BISTRO_MODE_TREE; g_mode <= BISTRO_MODE_STREAM; ++g_mode)
    ok = survives_in_mode(expr, base, ops) && ok;
  g_mode = BISTRO_MODE_TREE;
  xtest_fail_at(0);
  return (ok);
}

static void	valid_expressions(void)
{
  const char	*d;
  const char	*o;

  d = "0123456789";
  o = "()+-*/%";
  CHECK(survives_every_failure("3+6", d, o));
  CHECK(survives_every_failure("--++-6*12", d, o));
  CHECK(survives_every_failure("-(12*(13+15/5*(6/(12+14%(30%5+(10*25)-46)"
			       "+16)-20)/43)*20)*(-(12-98*42)*(16+63-50/3))",
			       d, o));
  CHECK(survives_every_failure("-(&!-(;*!@))", "~^@!;i &[]", o));
  CHECK(survives_every_failure("3w6", d, "{}vwxyz"));
  CHECK(survives_every_failure("ff%7*-a", "0123456789abcdef", o));
}

/*
** A product of two numbers of 600 digits: large enough for Karatsuba,
** whose scratch memory is one more allocation that may fail.
*/
static const char	*karatsuba_expression(void)
{
  static char		expr[1202];
  size_t		i;

  for (i = 0; i < 1201; ++i)
    expr[i] = (char)('1' + i % 9);
  expr[600] = '*';
  expr[1201] = '\0';
  return (expr);
}

/*
** "1+(" twenty times: forty operators waiting and twenty numbers on the
** stack, more than the 16 places the stacks of EVAL=stream start with:
** their growth is one more allocation that may fail.
*/
static const char	*deep_expression(void)
{
  static char		expr[82];
  size_t		i;

  for (i = 0; i < 20; ++i)
    {
      memcpy(expr + 3 * i, "1+(", 3);
      expr[61 + i] = ')';
    }
  expr[60] = '1';
  expr[81] = '\0';
  return (expr);
}

/*
** A division of la digits by lb, into buf: 1300 by 700 is long enough
** for Burnikel-Ziegler (make BZ=1), 1400 by 1000 has a short quotient
** (make SHORTDIV=1); both allocate at each step. op is '/' or '%'. The
** quotients of a few units (below) go to the repeated subtraction (make
** SUBDIV=1), which allocates its work area.
*/
static const char	*division_expression(char *buf, int la, int lb, char op)
{
  int		i;

  for (i = 0; i < la; ++i)
    buf[i] = (char)('0' + (i * 7 + 3) % 10);
  buf[0] = '8';
  buf[la] = op;
  for (i = 0; i < lb; ++i)
    buf[la + 1 + i] = (char)('0' + (i * 3 + 1) % 10);
  buf[la + 1 + lb] = '\0';
  return (buf);
}

static void	big_numbers(void)
{
  static char	buf[2402];
  const char	*d;
  const char	*o;

  d = "0123456789";
  o = "()+-*/%";
  CHECK(survives_every_failure("123456789123456789*987654321987654321",
			       d, o));
  CHECK(survives_every_failure("98765432109876543210987654321/1234567891",
			       d, o));
  CHECK(survives_every_failure("-98765432109876543210987654321%123456789",
			       d, o));
  CHECK(survives_every_failure(karatsuba_expression(), d, o));
  CHECK(survives_every_failure(division_expression(buf, 1300, 700, '/'), d, o));
  CHECK(survives_every_failure(division_expression(buf, 1300, 700, '%'), d, o));
  CHECK(survives_every_failure(division_expression(buf, 1400, 1000, '/'), d,
			       o));
  CHECK(survives_every_failure(division_expression(buf, 1400, 1000, '%'), d,
			       o));
  CHECK(survives_every_failure("300000000000000000000000"
			       "/100000000000000000000001", d, o));
  CHECK(survives_every_failure("300000000000000000000000"
			       "%100000000000000000000001", d, o));
  CHECK(survives_every_failure(deep_expression(), d, o));
  CHECK(eval_once(deep_expression(), d, o, 0) == STATUS_OK);
}

static void	invalid_expressions(void)
{
  const char	*d;
  const char	*o;

  d = "0123456789";
  o = "()+-*/%";
  CHECK(survives_every_failure("1/0", d, o));
  CHECK(survives_every_failure("5+7%(3-3)*2", d, o));
  CHECK(survives_every_failure("3+(4", d, o));
  CHECK(survives_every_failure("2*/3", d, o));
  CHECK(survives_every_failure("12a", d, o));
}

const t_test		g_fault_tests[] =
{
  {"every allocation fails once: valid expressions", &valid_expressions},
  {"every allocation fails once: big numbers", &big_numbers},
  {"every allocation fails once: invalid expressions",
   &invalid_expressions},
  {NULL, NULL}
};
