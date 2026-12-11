/*
** tests_eval.c for bistro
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
#include "status.h"
#include "bistromathique.h"

/*
** What calc would print: the result, or the error message.
*/
static int	calc_is(const char *expr, const char *base, const char *ops,
			const char *expected)
{
  t_bistro	b;
  t_status	status;
  const char	*shown;
  int		ok;

  bistro_init(&b);
  status = syntax_init(&b.syntax, base, ops);
  b.expr.str = expr;
  b.expr.len = strlen(expr);
  if (status == STATUS_OK)
    status = bistro_eval(&b);
  shown = (status == STATUS_OK) ? b.result : status_message(status);
  ok = (strcmp(shown, expected) == 0);
  if (!ok)
    fprintf(stderr, "      \"%.40s\": got %.40s, expected %.40s\n",
	    expr, shown, expected);
  bistro_destroy(&b);
  return (ok);
}

static void	subject_examples(void)
{
  const char	*d;
  const char	*o;

  d = "0123456789";
  o = "()+-*/%";
  CHECK(calc_is("3+6", d, o, "9"));
  CHECK(calc_is("3v6", d, "{}vwxyz", "9"));
  CHECK(calc_is("--++-6(12)", d, o, "syntax error"));
  CHECK(calc_is("--++-6*12", d, o, "-72"));
  CHECK(calc_is("-(12-(4*32))", d, o, "116"));
  CHECK(calc_is("-(12-(4*32)", d, o, "syntax error"));
  CHECK(calc_is("-(&!-(;*!@))", "~^@!;i &[]", o, "ii"));
  CHECK(calc_is("-(12*(13+15/5*(6/(12+14%(30%5+(10*25)-46)+16)-20)/43)"
		"*20)*(-(12-98*42)*(16+63-50/3))", d, o, "-744629760"));
  CHECK(calc_is("3/4*4", d, o, "0"));
}

static void	other_bases(void)
{
  CHECK(calc_is("101*11", "01", "()+-*/%", "1111"));
  CHECK(calc_is("ff+1", "0123456789abcdef", "()+-*/%", "100"));
  CHECK(calc_is("M[ff%10]", "0123456789abcdef", "[]PMx/%", "Mf"));
  CHECK(calc_is("CB-CA", "ABC", "()+-*/%", "B"));
}

static void	errors(void)
{
  const char	*d;
  const char	*o;

  d = "0123456789";
  o = "()+-*/%";
  CHECK(calc_is("10/0", d, o, "syntax error"));
  CHECK(calc_is("10%(5-5)", d, o, "syntax error"));
  CHECK(calc_is("1+a", d, o, "syntax error"));
  CHECK(calc_is("2 + 3", d, o, "syntax error"));
}

/*
** A null byte in the middle of the expression is an unknown character,
** not the end: the whole length is read.
*/
static void	nul_byte(void)
{
  t_bistro	b;

  bistro_init(&b);
  syntax_init(&b.syntax, "0123456789", "()+-*/%");
  b.expr.str = "3+6\0+100";
  b.expr.len = 8;
  CHECK(bistro_eval(&b) == STATUS_ERR_SYNTAX);
  CHECK(b.error.pos == 3 && b.error.found_char == '\0');
  b.expr.len = 3;
  CHECK(bistro_eval(&b) == STATUS_OK);
  CHECK(b.result != NULL && strcmp(b.result, "9") == 0);
  bistro_destroy(&b);
}

/*
** A symbol is a byte, as the shell gives it: any distinct bytes make a
** base, even when they would read as a UTF-8 character (c3 a9 is "é"). A
** byte used twice is still refused, in the base or among the operators.
*/
static void	non_ascii(void)
{
  t_syntax	s;

  CHECK(syntax_init(&s, "01\xe9", "()+-*/%") == STATUS_OK);
  CHECK(calc_is("\xe9+1", "01\xe9", "()+-*/%", "10"));
  CHECK(syntax_init(&s, "01\xc3\xa9", "()+-*/%") == STATUS_OK);
  CHECK(calc_is("\xa9+\xa9", "\xc3\xa9", "()+-*/%", "\xa9\xc3"));
  CHECK(syntax_init(&s, "\xc3\xa9\xc3\xa8", "()+-*/%") == STATUS_ERR_BASE);
  CHECK(syntax_init(&s, "0123456789", "()+-*/\xc3\xb7") == STATUS_ERR_OPS);
  CHECK(syntax_init(&s, "0123456789", "()+-*/\xf7") == STATUS_OK);
  CHECK(syntax_init(&s, "01\xd2\xb0", "()+-*/%") == STATUS_OK);
}

/*
** The error is recorded with its kind, its position and the character
** found ('\0': the end of the expression).
*/
static int	error_at(const char *expr, t_status status, size_t pos,
			 char found)
{
  t_bistro	b;
  int		ok;
  int		mode;

  ok = 1;
  for (mode = BISTRO_MODE_TREE; mode <= BISTRO_MODE_STREAM; ++mode)
    {
      bistro_init(&b);
      b.eval_mode = (t_eval_mode)mode;
      syntax_init(&b.syntax, "0123456789", "()+-*/%");
      b.expr.str = expr;
      b.expr.len = strlen(expr);
      bistro_eval(&b);
      if (b.error.status != status || b.error.pos != pos
	  || b.error.found_char != found)
	{
	  fprintf(stderr, "      \"%s\" (mode %d): %d at %zu, expected %d"
		  " at %zu\n", expr, mode, b.error.status, b.error.pos,
		  status, pos);
	  ok = 0;
	}
      bistro_destroy(&b);
    }
  return (ok);
}

static void	error_positions(void)
{
  CHECK(error_at("3+a", STATUS_ERR_SYNTAX, 2, 'a'));
  CHECK(error_at("2 + 3", STATUS_ERR_SYNTAX, 1, ' '));
  CHECK(error_at("(1+2", STATUS_ERR_SYNTAX, 4, '\0'));
  CHECK(error_at("(((3))", STATUS_ERR_SYNTAX, 6, '\0'));
  CHECK(error_at("3+", STATUS_ERR_SYNTAX, 2, '\0'));
  CHECK(error_at("", STATUS_ERR_SYNTAX, 0, '\0'));
  CHECK(error_at("12", STATUS_OK, BISTRO_NO_POS, '\0'));
  CHECK(error_at("1+*a", STATUS_ERR_SYNTAX, 2, '*'));
  CHECK(error_at("1+2)", STATUS_ERR_SYNTAX, 3, ')'));
  CHECK(error_at("2*/3", STATUS_ERR_SYNTAX, 2, '/'));
  CHECK(error_at("(3)))", STATUS_ERR_SYNTAX, 3, ')'));
  CHECK(error_at("((1)+2)))", STATUS_ERR_SYNTAX, 7, ')'));
  CHECK(error_at("6((12))", STATUS_ERR_SYNTAX, 1, '('));
  CHECK(error_at("())", STATUS_ERR_SYNTAX, 1, ')'));
#ifndef TOKEN_COPY
  CHECK(error_at("7/(2-2)", STATUS_ERR_DIVISION_BY_ZERO, 1, '/'));
  CHECK(error_at("5+4%0", STATUS_ERR_DIVISION_BY_ZERO, 3, '%'));
#endif
}

/*
** One million additions: the tree is one million levels deep, and the
** computation must not overflow the stack.
*/
static void	long_expression(void)
{
  char		*expr;
  int		i;

  expr = malloc(2000002);
  expr[0] = '1';
  for (i = 1; i < 2000001; i += 2)
    {
      expr[i] = '+';
      expr[i + 1] = '1';
    }
  expr[2000001] = '\0';
  CHECK(calc_is(expr, "0123456789", "()+-*/%", "1000001"));
  free(expr);
}

/*
** No recursion anywhere: one million nested parentheses, one million
** unary minus signs, and a right-deep tree of 300 000 levels.
*/
static char	*repeat(const char *text, size_t n)
{
  size_t	len;
  char		*out;
  size_t	i;

  len = strlen(text);
  out = malloc(n * len + 1);
  for (i = 0; i < n; ++i)
    memcpy(out + i * len, text, len);
  out[n * len] = '\0';
  return (out);
}

/*
** a, then middle, then c, in a new string; a and c are freed.
*/
static char	*join3(char *a, const char *middle, char *c)
{
  char		*out;

  out = malloc(strlen(a) + strlen(middle) + strlen(c) + 1);
  strcpy(out, a);
  strcat(out, middle);
  strcat(out, c);
  free(a);
  free(c);
  return (out);
}

static void	deep_expressions(void)
{
  char		*expr;

  expr = join3(repeat("(", 1000000), "7", repeat(")", 1000000));
  CHECK(calc_is(expr, "0123456789", "()+-*/%", "7"));
  free(expr);
  expr = join3(repeat("(", 1000000), "7", repeat(")", 999999));
  CHECK(calc_is(expr, "0123456789", "()+-*/%", "syntax error"));
  free(expr);
  expr = join3(repeat("-", 1000001), "7", repeat("", 0));
  CHECK(calc_is(expr, "0123456789", "()+-*/%", "-7"));
  free(expr);
  expr = join3(repeat("1+(", 300000), "1", repeat(")", 300000));
  CHECK(calc_is(expr, "0123456789", "()+-*/%", "300001"));
  free(expr);
}

/*
** eval_expr, the subject's function, gives what the calculator prints:
** the result, or the message of the error (read from the table of the
** compiled subject, so that the test holds for all three).
*/
static int	eval_expr_is(const char *base, const char *expr,
			     unsigned int size, const char *expected)
{
  char		*got;
  int		ok;

  got = eval_expr((char *)base, "()+-*/%", (char *)expr, size);
  ok = (got != NULL && strcmp(got, expected) == 0);
  if (!ok)
    fprintf(stderr, "      eval_expr(\"%s\"): got \"%s\", expected \"%s\"\n",
	    expr, got ? got : "(null)", expected);
  free(got);
  return (ok);
}

static void	eval_expr_subject(void)
{
  CHECK(eval_expr_is("0123456789", "3+6*(2-1)", 9, "9"));
  CHECK(eval_expr_is("01", "101*11", 6, "1111"));
  CHECK(eval_expr_is("~^@!;i &[]", "-(&!-(;*!@))", 12, "ii"));
  CHECK(eval_expr_is("0123456789", "3+6xyz", 3, "9"));
  CHECK(eval_expr_is("0123456789", "3+", 2,
		     status_message(STATUS_ERR_SYNTAX)));
  CHECK(eval_expr_is("0123456789", "1/0", 3,
		     status_message(STATUS_ERR_DIVISION_BY_ZERO)));
  CHECK(eval_expr_is("0", "1", 1, status_message(STATUS_ERR_BASE)));
}

const t_test		g_eval_tests[] =
{
  {"the 9 examples of the subject", &subject_examples},
  {"bases 2, 3 and 16, custom operators", &other_bases},
  {"division by zero and unknown characters", &errors},
  {"null byte in the expression", &nul_byte},
  {"any distinct bytes make a base, UTF-8 included", &non_ascii},
  {"error positions", &error_positions},
  {"eval_expr, the subject's function", &eval_expr_subject},
  {"one million additions", &long_expression},
  {"no recursion: 1 000 000 nested parentheses and unary minus",
   &deep_expressions},
  {NULL, NULL}
};
