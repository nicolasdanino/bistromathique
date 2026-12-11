/*
** tests_bases.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "unit.h"
#include "bistro.h"

/*
** Property tests in many bases, with no outside reference: the
** calculator has to agree with itself. For random numbers a, b, c
** written in a random base with random operator symbols:
**   a + b = b + a              a * b = b * a
**   (a + b) - b = a            a * (b + c) = a * b + a * c
**   (a / b) * b + a % b = a    a - a = 0
**   a result, read back as an expression, gives itself (a negative
**   result starts with the minus symbol of the operators)
** and across bases: a * b computed in base B, then converted to base
** 10, equals the product of a and b converted to base 10 first.
*/

#define MAX_EXPR	4096

static unsigned long	g_seed = 12345;

/*
** A small reproducible pseudo-random generator (a linear congruential
** generator): the same seed always gives the same tests.
*/
static unsigned long	rnd(unsigned long n)
{
  g_seed = g_seed * 6364136223846793005UL + 1442695040888963407UL;
  return ((g_seed >> 33) % n);
}

/*
** A random syntax: size distinct symbols for the base, then 7 distinct
** operator symbols, all bytes from 1 to 255. Tried again until
** syntax_init accepts it (a random base can look like UTF-8).
*/
static void	random_syntax(t_syntax *s, char *base, char *ops, size_t size)
{
  unsigned char	bytes[255];
  size_t	i;
  size_t	j;
  unsigned char	tmp;

  do
    {
      for (i = 0; i < 255; ++i)
	bytes[i] = (unsigned char)(i + 1);
      for (i = 0; i < size + 7; ++i)
	{
	  j = i + rnd(255 - i);
	  tmp = bytes[i];
	  bytes[i] = bytes[j];
	  bytes[j] = tmp;
	}
      memcpy(base, bytes, size);
      base[size] = '\0';
      memcpy(ops, bytes + size, 7);
      ops[7] = '\0';
    }
  while (syntax_init(s, base, ops) != STATUS_OK);
}

/*
** A random number of 1 to max_len digits, without leading zero.
*/
static void	random_number(const char *base, size_t size, size_t max_len,
			      char *out)
{
  size_t	len;
  size_t	i;

  len = 1 + rnd(max_len);
  out[0] = base[1 + rnd(size - 1)];
  for (i = 1; i < len; ++i)
    out[i] = base[rnd(size)];
  out[len] = '\0';
}

/*
** Evaluates expr with the syntax s: the result (to free), or NULL on
** an error.
*/
static char	*eval_with(const t_syntax *s, const char *expr)
{
  t_bistro	b;
  char		*result;

  bistro_init(&b);
  b.syntax = *s;
  b.expr.str = expr;
  b.expr.len = strlen(expr);
  result = NULL;
  if (bistro_eval(&b) == STATUS_OK)
    result = strdup(b.result);
  bistro_destroy(&b);
  return (result);
}

/*
** Builds an expression from a pattern where A, B, C stand for the
** numbers, and ( ) + - * / % for the operators of the syntax.
*/
static void	build(char *out, const char *pattern, const char *ops,
		      const char **numbers)
{
  const char	*std;
  const char	*found;

  std = "()+-*/%";
  out[0] = '\0';
  for (; *pattern != '\0'; ++pattern)
    {
      found = strchr(std, *pattern);
      if (*pattern >= 'A' && *pattern <= 'C')
	strcat(out, numbers[*pattern - 'A']);
      else if (found != NULL)
	strncat(out, ops + (found - std), 1);
    }
}

/*
** One run of properties: the random syntax, the decimal one, the
** operators and the three random numbers A, B and C.
*/
struct			s_run
{
  const t_syntax	*s;
  const t_syntax	*dec;
  const char		*ops;
  const char		**numbers;
};

/*
** Evaluates both patterns and checks that they give the same result.
*/
static int	same(const struct s_run *run, const char *left,
		     const char *right)
{
  char		e1[MAX_EXPR];
  char		e2[MAX_EXPR];
  char		*r1;
  char		*r2;
  int		ok;

  build(e1, left, run->ops, run->numbers);
  build(e2, right, run->ops, run->numbers);
  r1 = eval_with(run->s, e1);
  r2 = eval_with(run->s, e2);
  ok = (r1 != NULL && r2 != NULL && strcmp(r1, r2) == 0);
  if (!ok)
    fprintf(stderr, "      base of %zu symbols: %s != %s\n",
	    strlen(run->s->base), left, right);
  free(r1);
  free(r2);
  return (ok);
}

/*
** Converts a number written in the syntax s to base 10, by evaluating
** the Horner expression ((d0)*B+d1)*B+d2... in base 10 (dec).
*/
static char	*to_decimal(const t_syntax *s, const char *number,
			    const t_syntax *dec)
{
  char		*expr;
  char		*result;
  size_t	len;
  size_t	pos;
  size_t	i;
  int		minus;

  minus = ((unsigned char)number[0] == (unsigned char)s->ops[ROLE_SUBTRACTION]);
  len = strlen(number);
  expr = malloc(len * 24 + 16);
  pos = (size_t)sprintf(expr, "%s", minus ? "-(" : "");
  for (i = (size_t)minus + 1; i < len; ++i)
    expr[pos++] = '(';
  pos += (size_t)sprintf(expr + pos, "%u",
			 s->digit_of[(unsigned char)number[minus]]);
  for (i = (size_t)minus + 1; i < len; ++i)
    pos += (size_t)sprintf(expr + pos, ")*%zu+%u", s->base_len,
			   s->digit_of[(unsigned char)number[i]]);
  sprintf(expr + pos, "%s", minus ? ")" : "");
  result = eval_with(dec, expr);
  free(expr);
  return (result);
}

/*
** A result read back as an expression of the same syntax gives itself.
*/
static int	reads_back(const t_syntax *s, const char *ops,
			   const char **numbers, const char *pattern)
{
  char		expr[MAX_EXPR];
  char		*r1;
  char		*r2;
  int		ok;

  build(expr, pattern, ops, numbers);
  r1 = eval_with(s, expr);
  r2 = (r1 != NULL) ? eval_with(s, r1) : NULL;
  ok = (r1 != NULL && r2 != NULL && strcmp(r1, r2) == 0);
  free(r1);
  free(r2);
  return (ok);
}

/*
** Computing in base B, then converting to base 10, gives the same as
** converting to base 10 first, then computing.
*/
static int	agrees_with_base_10(const struct s_run *run,
				    const char *pattern)
{
  char		expr[MAX_EXPR];
  char		*da;
  char		*db;
  char		*in_base;
  char		*in_dec;
  int		ok;

  build(expr, pattern, run->ops, run->numbers);
  in_base = eval_with(run->s, expr);
  da = to_decimal(run->s, run->numbers[0], run->dec);
  db = to_decimal(run->s, run->numbers[1], run->dec);
  sprintf(expr, "(%s)%c(%s)", da, pattern[1], db);
  in_dec = to_decimal(run->s, in_base, run->dec);
  free(in_base);
  in_base = eval_with(run->dec, expr);
  ok = (in_dec != NULL && in_base != NULL && strcmp(in_dec, in_base) == 0);
  if (!ok)
    fprintf(stderr, "      base of %zu symbols: %s gives %s, expected %s\n",
	    strlen(run->s->base), pattern, in_dec, in_base);
  free(da);
  free(db);
  free(in_base);
  free(in_dec);
  return (ok);
}

/*
** rounds random triples a, b, c in a random syntax with size digits.
*/
/*
** The laws of arithmetic in the run's base: commutativity, a + b - b,
** distributivity, the division identity, the signs, a - a = 0.
*/
static void	properties_laws(const struct s_run *run, const char *base)
{
  char		expr[MAX_EXPR];
  char		*zero;

  CHECK(same(run, "A+B", "B+A"));
  CHECK(same(run, "A*B", "B*A"));
  CHECK(same(run, "(A+B)-B", "A"));
  CHECK(same(run, "A*(B+C)", "A*B+A*C"));
  CHECK(same(run, "(A/B)*B+A%B", "A"));
  CHECK(same(run, "-(A-B)", "B-A"));
  CHECK(same(run, "--A", "+A"));
  build(expr, "A-A", run->ops, run->numbers);
  zero = eval_with(run->s, expr);
  CHECK(zero != NULL && zero[0] == base[0] && zero[1] == '\0');
  free(zero);
}

/*
** The results read back, and the same computations in base 10.
*/
static void	properties_bases(const struct s_run *run)
{
  CHECK(reads_back(run->s, run->ops, run->numbers, "B-A"));
  CHECK(reads_back(run->s, run->ops, run->numbers, "A-B"));
  CHECK(agrees_with_base_10(run, "A*B"));
  CHECK(agrees_with_base_10(run, "A-B"));
  CHECK(agrees_with_base_10(run, "A/B"));
  CHECK(agrees_with_base_10(run, "A%B"));
}

static void	properties(size_t size, int rounds)
{
  t_syntax	s;
  t_syntax	dec;
  char		base[256];
  char		ops[8];
  char		n[3][64];
  const char	*numbers[3];
  struct s_run	run;
  int		r;

  syntax_init(&dec, "0123456789", "()+-*/%");
  random_syntax(&s, base, ops, size);
  for (r = 0; r < 3; ++r)
    numbers[r] = n[r];
  run.s = &s;
  run.dec = &dec;
  run.ops = ops;
  run.numbers = numbers;
  for (r = 0; r < rounds; ++r)
    {
      random_number(base, size, 40, n[0]);
      random_number(base, size, 30, n[1]);
      random_number(base, size, 20, n[2]);
      properties_laws(&run, base);
      properties_bases(&run);
    }
}

static void	small_bases(void)
{
  properties(2, 30);
  properties(3, 30);
  properties(5, 30);
  properties(8, 30);
}

static void	usual_bases(void)
{
  properties(10, 30);
  properties(16, 30);
  properties(36, 30);
  properties(64, 30);
}

/*
** Up to 248 symbols: with the 7 operators, every byte from 1 to 255.
*/
static void	large_bases(void)
{
  properties(100, 20);
  properties(160, 20);
  properties(200, 20);
  properties(248, 20);
}

/*
** Hand-picked syntaxes: the subject's base with a space, the digits
** reversed, letters, Latin-1 bytes, operators that are digits.
*/
/*
** The subject's unusual syntaxes: base, operators, expression, result.
*/
static const char	*const g_special[][4] =
{
  {"~^@!;i &[]", "()+-*/%", "-(&!-(;*!@))", "ii"},
  {"9876543210", "()+-*/%", "8+8", "7"},
  {"abcdefghij", "0123456", "b2c4d", "h"},
  {"abcdefghij", "0123456", "0b3d1", "3c"},
  {"\xe0\xe1\xe2", "()+-*/%", "\xe2\xe2+\xe1", "\xe1\xe0\xe0"},
  {"0123456789", "{}vwxyz", "3w6", "w3"}
};

static void	special_syntaxes(void)
{
  t_syntax	s;
  char		*r;
  size_t	i;

  i = 0;
  while (i < sizeof(g_special) / sizeof(g_special[0]))
    {
      syntax_init(&s, g_special[i][0], g_special[i][1]);
      r = eval_with(&s, g_special[i][2]);
      CHECK(r != NULL && strcmp(r, g_special[i][3]) == 0);
      free(r);
      ++i;
    }
}

/*
** The limits of a syntax: 2 to 248 symbols, 7 operators, no overlap.
*/
static void	syntax_limits(void)
{
  t_syntax	s;
  char		all[256];
  int		i;

  for (i = 0; i < 255; ++i)
    all[i] = (char)(i + 1);
  all[255] = '\0';
  CHECK(syntax_init(&s, "0", "()+-*/%") == STATUS_ERR_BASE);
  CHECK(syntax_init(&s, "01", "()+-*/%") == STATUS_OK);
  CHECK(syntax_init(&s, "0120", "()+-*/%") == STATUS_ERR_BASE);
  CHECK(syntax_init(&s, "01", "()+-*/") == STATUS_ERR_OPS);
  CHECK(syntax_init(&s, "01", "()+-*/%%") == STATUS_ERR_OPS);
  CHECK(syntax_init(&s, "01", "()+-*//") == STATUS_ERR_OPS);
  CHECK(syntax_init(&s, "01+", "()+-*/%") == STATUS_ERR_OPS);
  all[248] = '\0';
  CHECK(syntax_init(&s, all, "\xf9\xfa\xfb\xfc\xfd\xfe\xff") == STATUS_OK);
  all[248] = (char)249;
  all[255] = '\0';
  CHECK(syntax_init(&s, all, "()+-*/%") == STATUS_ERR_BASE);
}

/*
** Leading zeros, zero and its sign, in a few bases.
*/
static void	zeros(void)
{
  t_syntax	s;
  char		*r;

  syntax_init(&s, "0123456789", "()+-*/%");
  r = eval_with(&s, "0003+0");
  CHECK(r != NULL && strcmp(r, "3") == 0);
  free(r);
  r = eval_with(&s, "-0");
  CHECK(r != NULL && strcmp(r, "0") == 0);
  free(r);
  r = eval_with(&s, "0*-5");
  CHECK(r != NULL && strcmp(r, "0") == 0);
  free(r);
  syntax_init(&s, "xy", "()+-*/%");
  r = eval_with(&s, "xxxy-y");
  CHECK(r != NULL && strcmp(r, "x") == 0);
  free(r);
  r = eval_with(&s, "x-y");
  CHECK(r != NULL && strcmp(r, "-y") == 0);
  free(r);
}

const t_test		g_base_tests[] =
{
  {"properties in bases 2, 3, 5, 8", &small_bases},
  {"properties in bases 10, 16, 36, 64", &usual_bases},
  {"properties in bases 100, 160, 200, 248", &large_bases},
  {"special syntaxes", &special_syntaxes},
  {"syntax limits (2 to 248 symbols)", &syntax_limits},
  {"zeros and leading zeros", &zeros},
  {NULL, NULL}
};
