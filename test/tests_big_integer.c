/*
** tests_big_integer.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 03:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 18:00:00 2026 Nicolas Danino
*/

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "unit.h"
#include "big_integer_internal.h"
#include "test_big_integer.h"
#include "xlib.h"

#ifdef LIMB_NARROW
# define WIDE_MAX	4294967295UL
#else
# define WIDE_MAX	ULONG_MAX
#endif

/*
** Test helper: result = a <op> b, with a and b given as strings.
*/
static t_bool	op_str(t_big_integer_op op, t_big_integer *result,
		       const char *a,
		       const char *b)
{
  t_big_integer		*left;
  t_big_integer		*right;
  t_bool	ok;

  left = test_big_integer(a);
  right = test_big_integer(b);
  ok = (left != NULL && right != NULL) ? op(result, left, right) : FALSE;
  big_integer_delete(left);
  big_integer_delete(right);
  return (ok);
}

/*
** Compares the result (sign + digits) to the expected string.
*/
static int	check_op(t_big_integer_op op, const char *a, const char *b,
			 const char *expected)
{
  t_big_integer		*result;
  char		*buf;
  int		ok;

  buf = NULL;
  result = big_integer_new_empty();
  ok = (result != NULL && op_str(op, result, a, b) == TRUE);
  if (ok)
    {
      buf = big_integer_to_str(result, test_notation(TEST_DECIMAL), '-');
      ok = (strcmp(buf, expected) == 0);
      if (!ok)
	fprintf(stderr, "      %s, %s: got %s, expected %s\n",
		a, b, buf, expected);
    }
  free(buf);
  big_integer_delete(result);
  return (ok);
}

/* ---- the official tests of the moulinette (2010 archive) ---- */

static void	official_addition(void)
{
  CHECK(check_op(&big_integer_add, "13546546546", "4654654221", "18201200767"));
  CHECK(check_op(&big_integer_add, "-54654654", "546543", "-54108111"));
  CHECK(check_op(&big_integer_add, "-4569879897", "-4654897987",
		 "-9224777884"));
}

static void	official_multiplication(void)
{
  CHECK(check_op(&big_integer_multiply, "13546546546", "4654654221",
		 "63054490060311870666"));
  CHECK(check_op(&big_integer_multiply, "-54654654", "546543",
		 "-29871118561122"));
  CHECK(check_op(&big_integer_multiply, "-4569879897", "-4654897987",
		 "21272324733377067339"));
}

/* ---- edge cases ---- */

static void	subtraction_cases(void)
{
  CHECK(check_op(&big_integer_subtract, "5", "5", "0"));
  CHECK(check_op(&big_integer_subtract, "3", "10", "-7"));
  CHECK(check_op(&big_integer_subtract, "-3", "-10", "7"));
  CHECK(check_op(&big_integer_subtract, "1000", "1", "999"));
}

static void	zero_has_no_sign(void)
{
  CHECK(check_op(&big_integer_multiply, "-7", "0", "0"));
  CHECK(check_op(&big_integer_add, "-0", "0", "0"));
  CHECK(check_op(&big_integer_add, "5", "-5", "0"));
}

static void	carry_and_leading_zeros(void)
{
  CHECK(check_op(&big_integer_add, "999", "1", "1000"));
  CHECK(check_op(&big_integer_multiply, "99", "99", "9801"));
  CHECK(check_op(&big_integer_add, "007", "-0003", "4"));
  CHECK(check_op(&big_integer_add, "1000", "-999", "1"));
}

static void	invalid_inputs(void)
{
  CHECK(test_big_integer("--3") == NULL);
  CHECK(test_big_integer("+3") == NULL);
  CHECK(test_big_integer("") == NULL);
  CHECK(test_big_integer("-") == NULL);
  CHECK(test_big_integer("12a") == NULL);
  CHECK(test_is_decimal("-42") == TRUE);
}

/*
** A limb holds k digits, grouped from the units: "1" followed by k
** twos and k threes gives the limbs 333..3, 222..2 and 1. k depends on
** the machine (9 with a 64-bit unsigned long, 4 with 32 bits).
*/
static void	getter_counts_from_units(void)
{
  t_big_integer		*number;
  char		text[64];
  unsigned int	k;
  unsigned long	ones;
  unsigned int	i;

  big_integer_choose_limb_base(10, &k);
  ones = 0;
  text[0] = '1';
  for (i = 0; i < k; ++i)
    {
      text[1 + i] = '2';
      text[1 + k + i] = '3';
      ones = ones * 10 + 1;
    }
  text[1 + 2 * k] = '\0';
  number = test_big_integer(text);
  CHECK(number != NULL && number->abs.limb_count == 3);
  CHECK(big_integer_get_limb(number, 0) == 3 * ones);
  CHECK(big_integer_get_limb(number, 1) == 2 * ones);
  CHECK(big_integer_get_limb(number, 2) == 1);
  CHECK(big_integer_get_limb(number, 5) == 0);
  big_integer_delete(number);
}

/*
** For every base, the limb base B = b^k respects both limits (B fits
** in a t_limb, B * B in an unsigned long), and k is the largest such.
** On a 64-bit unsigned long: 9 digits per limb in base 10, 7 in base
** 16, 31 in base 2, 4 in base 200.
*/
static int	limb_bases_are_largest(void)
{
  unsigned int	b;
  unsigned int	k;
  unsigned long	limb;
  unsigned long	power;
  unsigned int	i;
  int		ok;

  ok = 1;
  for (b = 2; b <= 248; ++b)
    {
      limb = big_integer_choose_limb_base(b, &k);
      for (power = 1, i = 0; i < k; ++i)
	power = power * b;
      ok = ok && power == limb && limb <= UINT_MAX && limb <= WIDE_MAX / limb;
      ok = ok && (limb > UINT_MAX / b || limb * b > WIDE_MAX / (limb * b));
    }
  return (ok);
}

static void	limb_base_limits(void)
{
  unsigned int	k;

  CHECK(limb_bases_are_largest());
  if (WIDE_MAX < 4294967296UL)
    {
      CHECK(big_integer_choose_limb_base(10, &k) == 10000UL && k == 4);
      CHECK(big_integer_choose_limb_base(2, &k) == 32768UL && k == 15);
    }
  if (WIDE_MAX / 4294967295UL >= 4294967295UL)
    {
      CHECK(big_integer_choose_limb_base(10, &k) == 1000000000UL && k == 9);
      CHECK(big_integer_choose_limb_base(16, &k) == 268435456UL && k == 7);
      CHECK(big_integer_choose_limb_base(2, &k) == 2147483648UL && k == 31);
      CHECK(big_integer_choose_limb_base(200, &k) == 1600000000UL && k == 4);
    }
}

/* ---- the API: aliasing refused, reusable result ---- */

static void	aliasing_is_refused(void)
{
  t_big_integer		*a;
  t_big_integer		*b;

  a = test_big_integer("5");
  b = test_big_integer("3");
  CHECK(big_integer_add(a, a, b) == FALSE);
  CHECK(big_integer_multiply(b, a, b) == FALSE);
  CHECK(big_integer_subtract(b, a, b) == FALSE);
  CHECK(a->abs.limb_count == 1 && a->abs.limbs[0] == 5);
  big_integer_delete(a);
  big_integer_delete(b);
}

static void	result_is_reusable(void)
{
  t_big_integer		*result;

  result = big_integer_new_empty();
  CHECK(op_str(&big_integer_add, result, "40", "2") == TRUE);
  CHECK(result->abs.limb_count == 1 && result->abs.limbs[0] == 42);
  CHECK(op_str(&big_integer_multiply, result, "-6", "7") == TRUE);
  CHECK(result->sign == NEGATIVE && result->abs.limbs[0] == 42);
  big_integer_delete(result);
}

/* ---- 20 000 random computations compared with native C ---- */

/*
** One pair of the comparison with native C: x ? y by the five operations,
** the division and the modulo only when y is not zero.
*/
static void	native_case(long long x, long long y)
{
  char		a[32];
  char		b[32];
  char		expected[64];

  sprintf(a, "%lld", x);
  sprintf(b, "%lld", y);
  sprintf(expected, "%lld", x + y);
  CHECK(check_op(&big_integer_add, a, b, expected));
  sprintf(expected, "%lld", x - y);
  CHECK(check_op(&big_integer_subtract, a, b, expected));
  sprintf(expected, "%lld", x * y);
  CHECK(check_op(&big_integer_multiply, a, b, expected));
  if (y != 0)
    {
      sprintf(expected, "%lld", x / y);
      CHECK(check_op(&big_integer_divide, a, b, expected));
      sprintf(expected, "%lld", x % y);
      CHECK(check_op(&big_integer_modulo, a, b, expected));
    }
}

static void	random_vs_native(void)
{
  long long	x;
  long long	y;
  int		i;

  srand(2026);
  i = 0;
  while (i < 20000)
    {
      x = (long long)(rand() % 200000001) - 100000000;
      y = (long long)(rand() % 200000001) - 100000000;
      native_case(x, y);
      ++i;
    }
}

/* ---- division and modulo ---- */

static void	division_cases(void)
{
  CHECK(check_op(&big_integer_divide, "7", "2", "3"));
  CHECK(check_op(&big_integer_divide, "-7", "2", "-3"));
  CHECK(check_op(&big_integer_divide, "7", "-2", "-3"));
  CHECK(check_op(&big_integer_divide, "-7", "-2", "3"));
  CHECK(check_op(&big_integer_divide, "5", "7", "0"));
  CHECK(check_op(&big_integer_divide, "-5", "7", "0"));
  CHECK(check_op(&big_integer_divide, "100", "10", "10"));
  CHECK(check_op(&big_integer_divide, "1000000000000000000000", "7",
		 "142857142857142857142"));
  CHECK(check_op(&big_integer_divide, "3", "4", "0"));
}

static void	modulo_cases(void)
{
  CHECK(check_op(&big_integer_modulo, "7", "2", "1"));
  CHECK(check_op(&big_integer_modulo, "-7", "2", "-1"));
  CHECK(check_op(&big_integer_modulo, "7", "-2", "1"));
  CHECK(check_op(&big_integer_modulo, "-7", "-2", "-1"));
  CHECK(check_op(&big_integer_modulo, "5", "7", "5"));
  CHECK(check_op(&big_integer_modulo, "-10", "5", "0"));
  CHECK(check_op(&big_integer_modulo, "1000000000000000000000", "7", "6"));
}

static void	division_by_zero(void)
{
  t_big_integer		*result;

  result = big_integer_new_empty();
  CHECK(op_str(&big_integer_divide, result, "5", "0") == FALSE);
  CHECK(op_str(&big_integer_divide, result, "5", "-0") == FALSE);
  CHECK(op_str(&big_integer_modulo, result, "5", "000") == FALSE);
  CHECK(op_str(&big_integer_divide, result, "0", "5") == TRUE);
  big_integer_delete(result);
}

static void	random_number(char *buf, int max_digits)
{
  int		len;
  int		i;

  i = 0;
  len = 1 + rand() % max_digits;
  if (rand() % 2)
    buf[i++] = '-';
  buf[i++] = (char)('1' + rand() % 9);
  while (--len > 0)
    buf[i++] = (char)('0' + rand() % 10);
  buf[i] = '\0';
}

/*
** On 300 pairs of big numbers (up to 300 and 150 digits), checks the
** definition of division: a = q * b + r, with |r| < |b| and r of the
** sign of a.
*/
static void	division_identity_case(const char *sa, const char *sb)
{
  t_big_integer		*n[6];
  int		k;

  n[0] = test_big_integer(sa);
  n[1] = test_big_integer(sb);
  for (k = 2; k < 6; ++k)
    n[k] = big_integer_new_empty();
  CHECK(big_integer_divide(n[2], n[0], n[1])
	&& big_integer_modulo(n[3], n[0], n[1]));
  CHECK(big_integer_multiply(n[4], n[2], n[1])
	&& big_integer_add(n[5], n[4], n[3]));
  CHECK(big_integer_compare_abs(n[5], n[0]) == 0
	&& n[5]->sign == n[0]->sign);
  CHECK(big_integer_compare_abs(n[3], n[1]) < 0);
  CHECK(big_integer_is_zero(n[3]) || n[3]->sign == n[0]->sign);
  for (k = 0; k < 6; ++k)
    big_integer_delete(n[k]);
}

static void	big_division_identity(void)
{
  char		sa[400];
  char		sb[200];
  int		i;

  srand(7);
  for (i = 0; i < 300; ++i)
    {
      random_number(sa, 300);
      random_number(sb, 150);
      division_identity_case(sa, sb);
    }
}

typedef t_bool	(*t_division_fn)(const t_big_integer *left,
				 const t_big_integer *right,
			    t_big_integer *quotient, t_big_integer *remainder);

/*
** divide finds the quotient and the remainder Knuth finds, and the ones
** expected, for the numbers of a case: n[5] the dividend, n[0] the
** divisor, n[1] the quotient and n[2] the remainder (n[5] = n[0] * n[1] +
** n[2]). It must also accept to give only one of them.
*/
static int	division_matches(t_division_fn divide, t_big_integer *const *n)
{
  t_big_integer		*res[4];
  int		ok;
  int		k;

  for (k = 0; k < 4; ++k)
    {
      res[k] = big_integer_new_empty();
      big_integer_copy_base(res[k], n[5]);
      big_integer_init_zeros(res[k], (k % 2 == 0) ? n[5]->abs.limb_count
			     : n[0]->abs.limb_count, POSITIVE);
    }
  ok = divide(n[5], n[0], res[0], res[1])
    && algo_knuth_divide(n[5], n[0], res[2], res[3]);
  for (k = 0; k < 4; ++k)
    big_integer_trim_zeros(res[k]);
  ok = ok && big_integer_compare_abs(res[0], n[1]) == 0
    && big_integer_compare_abs(res[1], n[2]) == 0
    && big_integer_compare_abs(res[2], n[1]) == 0
    && big_integer_compare_abs(res[3], n[2]) == 0;
  ok = ok && divide(n[5], n[0], NULL, res[1])
    && divide(n[5], n[0], res[0], NULL);
  for (k = 0; k < 4; ++k)
    big_integer_delete(res[k]);
  return (ok);
}

/*
** The largest number of digits division_equals_knuth writes into its
** buffers: its callers ask for divisors and quotients of up to 5 000.
*/
#define DIVISION_DIGITS_MAX	5000

/*
** len decimal digits: the first one given, the others random (or all
** nines).
*/
static void	bz_digits(char *buf, int len, char first, int nines)
{
  int		i;

  buf[0] = first;
  for (i = 1; i < len; ++i)
    buf[i] = nines ? '9' : (char)('0' + rand() % 10);
  buf[len] = '\0';
}

/*
** A division against Knuth, on dividends built from a known quotient and
** remainder: a = b * q + r, for 6 pairs of sizes (digits of the divisor
** and of the quotient), and three shapes, each with a divisor starting
** with 1 (a large normalization factor) or with 9:
**   random : q and r random (r shorter than b)
**   largest: q all nines and r = b - 1, the largest quotient and
**            remainder (Burnikel-Ziegler's estimates then hit the case
**            a1 = b1)
**   exact  : r = 0
*/
/*
** The dividend-side numbers of case i: n[0] the divisor, n[1] the
** quotient (all nines for the second shape), n[2] the remainder.
*/
static void	division_numbers(t_big_integer **n, const int size[2], int i)
{
  static char		sb[DIVISION_DIGITS_MAX + 1];
  static char		sq[DIVISION_DIGITS_MAX + 1];
  static char		sr[DIVISION_DIGITS_MAX + 1];

  bz_digits(sb, size[0], (i / 18) ? '9' : '1', 0);
  bz_digits(sq, size[1], '9', (i / 6) % 3 == 1);
  bz_digits(sr, size[0] - 1, '1', 0);
  n[0] = test_big_integer(sb);
  n[1] = test_big_integer(sq);
  n[2] = test_big_integer((i / 6) % 3 == 2 ? "0" : sr);
}

static void	division_case(t_division_fn div, const int size[2], int i)
{
  t_big_integer			*n[6];
  int			shape;

  shape = (i / 6) % 3;
  CHECK(size[0] <= DIVISION_DIGITS_MAX && size[1] <= DIVISION_DIGITS_MAX);
  if (size[0] > DIVISION_DIGITS_MAX || size[1] > DIVISION_DIGITS_MAX)
    return ;
  division_numbers(n, size, i);
  n[3] = test_big_integer("1");
  n[4] = big_integer_new_empty();
  n[5] = big_integer_new_empty();
  if (shape == 1)
    CHECK(big_integer_subtract(n[2], n[0], n[3]));
  CHECK(big_integer_multiply(n[4], n[0], n[1])
	&& big_integer_add(n[5], n[4], n[2]));
  CHECK(division_matches(div, n));
  for (shape = 0; shape < 6; ++shape)
    big_integer_delete(n[shape]);
}

static void	division_equals_knuth(t_division_fn div, const int sizes[6][2])
{
  int		i;

  srand(13);
  for (i = 0; i < 6 * 3 * 2; ++i)
    division_case(div, sizes[i % 6], i);
}

/*
** Burnikel-Ziegler against Knuth: divisors from 40 to 2000 digits,
** quotients from 90 to 3000, on both sides of its thresholds.
*/
static void	bz_equals_knuth(void)
{
  static const int	sizes[6][2] = {{600, 300}, {600, 1000}, {1000, 3000},
				       {2000, 1000}, {700, 90}, {40, 200}};

  division_equals_knuth(&algo_burnikel_ziegler_divide, sizes);
}

/*
** The division with a short quotient against Knuth: quotients of 290 to
** 2000 digits (33 limbs and more, the smallest it takes) and below half
** the divisor.
*/
static void	short_equals_knuth(void)
{
  static const int	sizes[6][2] = {{1000, 300}, {2000, 900}, {3000, 400},
				       {5000, 2000}, {1200, 290}, {700, 300}};

  division_equals_knuth(&algo_short_quotient_divide, sizes);
}

/*
** The division by repeated subtraction against Knuth: every quotient
** from 0 to 12, divisors of 1 to 2000 digits, a remainder random or 0.
*/
static void	subtraction_case(int size, int q)
{
  static char		sb[2001];
  static char		sr[2001];
  char			sq[12];
  t_big_integer		*n[6];

  bz_digits(sb, size, (q % 2) ? '9' : '1', 0);
  bz_digits(sr, (size > 1) ? size - 1 : 1, '1', 0);
  sprintf(sq, "%d", q);
  n[0] = test_big_integer(sb);
  n[1] = test_big_integer(sq);
  n[2] = test_big_integer((size > 1 && q % 3 != 0) ? sr : "0");
  n[3] = NULL;
  n[4] = big_integer_new_empty();
  n[5] = big_integer_new_empty();
  CHECK(big_integer_multiply(n[4], n[0], n[1])
	&& big_integer_add(n[5], n[4], n[2]));
  CHECK(division_matches(&algo_repeated_subtraction_divide, n));
  big_integer_delete(n[0]);
  big_integer_delete(n[1]);
  big_integer_delete(n[2]);
  big_integer_delete(n[4]);
  big_integer_delete(n[5]);
}

static void	subtraction_equals_knuth(void)
{
  static const int	sizes[5] = {1, 12, 40, 300, 2000};
  int			i;
  int			q;

  srand(17);
  for (i = 0; i < 5; ++i)
    for (q = 0; q <= 12; ++q)
      subtraction_case(sizes[i], q);
}

/*
** The cases of subtraction_threshold_cases: dividend, divisor, quotient,
** remainder.
*/
static const char	*const g_threshold_cases[][4] =
{
  {"333333333333333333",
   "1000000000000000001",
   "0", "333333333333333333"},
  {"1333333333333333334",
   "1000000000000000001",
   "1", "333333333333333333"},
  {"3333333333333333336",
   "1000000000000000001",
   "3", "333333333333333333"},
  {"4333333333333333337",
   "1000000000000000001",
   "4", "333333333333333333"},
  {"5333333333333333338",
   "1000000000000000001",
   "5", "333333333333333333"},
  {"6333333333333333339",
   "1000000000000000001",
   "6", "333333333333333333"},
  {"1000333333333333334333",
   "1000000000000000001",
   "1000", "333333333333333333"},
  {"999999999333333334333333332",
   "1000000000000000001",
   "999999999", "333333333333333333"},
  {"1000000000333333334333333333",
   "1000000000000000001",
   "1000000000", "333333333333333333"},
  {"10000000000333333343333333333",
   "1000000000000000001",
   "10000000000", "333333333333333333"},
  {"41152263041152263041",
   "123456789123456789123",
   "0", "41152263041152263041"},
  {"164609052164609052164",
   "123456789123456789123",
   "1", "41152263041152263041"},
  {"411522630411522630410",
   "123456789123456789123",
   "3", "41152263041152263041"},
  {"534979419534979419533",
   "123456789123456789123",
   "4", "41152263041152263041"},
  {"658436208658436208656",
   "123456789123456789123",
   "5", "41152263041152263041"},
  {"781892997781892997779",
   "123456789123456789123",
   "6", "41152263041152263041"},
  {"123497941386497941386041",
   "123456789123456789123",
   "1000", "41152263041152263041"},
  {"123456789041152263040695473918",
   "123456789123456789123",
   "999999999", "41152263041152263041"},
  {"123456789164609052164152263041",
   "123456789123456789123",
   "1000000000", "41152263041152263041"},
  {"1234567891275720154271152263041",
   "123456789123456789123",
   "10000000000", "41152263041152263041"},
  {"333333333333333333333",
   "999999999999999999999",
   "0", "333333333333333333333"},
  {"1333333333333333333332",
   "999999999999999999999",
   "1", "333333333333333333333"},
  {"3333333333333333333330",
   "999999999999999999999",
   "3", "333333333333333333333"},
  {"4333333333333333333329",
   "999999999999999999999",
   "4", "333333333333333333333"},
  {"5333333333333333333328",
   "999999999999999999999",
   "5", "333333333333333333333"},
  {"6333333333333333333327",
   "999999999999999999999",
   "6", "333333333333333333333"},
  {"1000333333333333333332333",
   "999999999999999999999",
   "1000", "333333333333333333333"},
  {"999999999333333333332333333334",
   "999999999999999999999",
   "999999999", "333333333333333333333"},
  {"1000000000333333333332333333333",
   "999999999999999999999",
   "1000000000", "333333333333333333333"},
  {"10000000000333333333323333333333",
   "999999999999999999999",
   "10000000000", "333333333333333333333"},
  {"123456789012345678",
   "98765432109876543210987",
   "0", "123456789012345678"},
};

/*
** The division of the operators on both sides of each condition of
** division_is_repeated_subtraction: a shorter dividend, the same length,
** one limb more, two limbs more, with quotients just below and above its
** limit. Whatever algorithm it picks, the result must be right.
*/
static void	subtraction_threshold_cases(void)
{
  size_t	i;

  i = 0;
  while (i < sizeof(g_threshold_cases) / sizeof(g_threshold_cases[0]))
    {
      CHECK(check_op(&big_integer_divide, g_threshold_cases[i][0],
		     g_threshold_cases[i][1], g_threshold_cases[i][2]));
      CHECK(check_op(&big_integer_modulo, g_threshold_cases[i][0],
		     g_threshold_cases[i][1], g_threshold_cases[i][3]));
      ++i;
    }
}

/* ---- any base ---- */

/*
** One computation in a base: operation, operands, base, expected result.
*/
struct			s_base_case
{
  t_big_integer_op	op;
  const char		*a;
  const char		*b;
  const char		*base;
  const char		*expected;
};

static const struct s_base_case	g_base_cases[] =
{
  {&big_integer_add, "1", "1", "01", "10"},
  {&big_integer_multiply, "11", "11", "01", "1001"},
  {&big_integer_add, "ff", "1", "0123456789abcdef", "100"},
  {&big_integer_divide, "100", "10", "0123456789abcdef", "10"},
  {&big_integer_subtract, "i", "&", "~^@!;i &[]", "-@"},
  {&big_integer_modulo, "&!", ";", "~^@!;i &[]", "^"}
};

static int	base_op_is(const struct s_base_case *c)
{
  t_big_integer		*n1;
  t_big_integer		*n2;
  t_big_integer		*r;
  char		*str;
  int		ok;

  n1 = test_big_integer_base(c->a, strlen(c->a), c->base);
  n2 = test_big_integer_base(c->b, strlen(c->b), c->base);
  r = big_integer_new_empty();
  ok = (n1 && n2 && r && c->op(r, n1, n2) == TRUE);
  str = ok ? big_integer_to_str(r, test_notation(c->base), '-') : NULL;
  ok = ok && strcmp(str, c->expected) == 0;
  if (!ok)
    fprintf(stderr, "      %s ? %s in base \"%s\": got %s, expected %s\n",
	    c->a, c->b, c->base, str ? str : "error", c->expected);
  free(str);
  big_integer_delete(n1);
  big_integer_delete(n2);
  big_integer_delete(r);
  return (ok);
}

static void	any_base(void)
{
  size_t	i;

  i = 0;
  while (i < sizeof(g_base_cases) / sizeof(g_base_cases[0]))
    {
      CHECK(base_op_is(&g_base_cases[i]));
      ++i;
    }
  CHECK(test_big_integer_base("12", 2, "01") == NULL);
  CHECK(test_big_integer_base("", 0, "01") == NULL);
}

static void	mixed_bases_refused(void)
{
  t_big_integer		*n1;
  t_big_integer		*n2;
  t_big_integer		*r;

  n1 = test_big_integer_base("1", 1, "01");
  n2 = test_big_integer("1");
  r = big_integer_new_empty();
  CHECK(big_integer_add(r, n1, n2) == FALSE);
  big_integer_delete(n1);
  big_integer_delete(n2);
  big_integer_delete(r);
}

/*
** A number of limbs limbs of k decimal digits: random digits, or all
** nines (the worst case for the carries of Karatsuba's middle term).
*/
static t_big_integer	*limbs_number(size_t limbs, unsigned int k, int nines)
{
  char		*text;
  size_t	i;
  t_big_integer		*number;

  text = malloc(limbs * k + 1);
  for (i = 0; i < limbs * k; ++i)
    {
      if (nines)
	text[i] = '9';
      else
	text[i] = (char)('0' + ((i == 0) ? 1 + rand() % 9 : rand() % 10));
    }
  text[limbs * k] = '\0';
  number = test_big_integer(text);
  free(text);
  return (number);
}

/*
** The schoolbook product of a and b, computed directly by
** algo_schoolbook_multiply, has the same value as the number n: the same limbs
** once its leading zero limbs are skipped (n is trimmed).
*/
static int	school_gives(const t_big_integer *a, const t_big_integer *b,
			     const t_big_integer *n)
{
  t_big_natural	r;
  t_big_natural_view_only	sa;
  t_big_natural_view_only	sb;
  size_t	zeros;
  int		same;

  sa.limbs = a->abs.limbs;
  sa.limb_count = a->abs.limb_count;
  sb.limbs = b->abs.limbs;
  sb.limb_count = b->abs.limb_count;
  r.limb_count = a->abs.limb_count + b->abs.limb_count;
  r.limbs = big_integer_limbs_new(r.limb_count);
  algo_schoolbook_multiply(a->limb_base, r, sa, sb);
  zeros = r.limb_count - n->abs.limb_count;
  same = (n->abs.limb_count <= r.limb_count);
  while (same && zeros > 0 && r.limbs[zeros - 1] == 0)
    --zeros;
  same = same && zeros == 0
      && memcmp(r.limbs + (r.limb_count - n->abs.limb_count), n->abs.limbs,
				      n->abs.limb_count * sizeof(t_limb)) == 0;
  free(r.limbs);
  return (same);
}

/*
** An array of limbs too large to count in bytes is refused, instead of
** getting a wrapped-around size (audit B08).
*/
static void	limbs_new_never_wraps(void)
{
  CHECK(big_integer_limbs_new(MY_LARGEST_SIZE / sizeof(t_limb) + 1) == NULL);
  CHECK(big_integer_limbs_new(MY_LARGEST_SIZE) == NULL);
}

/*
** Toom-3 really runs on a large product when make TOOM=1, whatever
** Karatsuba's option: the operator goes through the dispatcher, never
** around it (audit B03). 2 700 digits make at least 300 limbs.
*/
static void	toom3_runs_when_enabled(void)
{
  static char	text[2701];
  t_big_integer	*a;
  t_big_integer	*product;
  int		i;

  for (i = 0; i < 2700; ++i)
    text[i] = (char)('1' + i % 9);
  text[2700] = '\0';
  a = test_big_integer(text);
  product = big_integer_new_empty();
  g_toom3_runs = 0;
  CHECK(a != NULL && product != NULL && big_integer_multiply(product, a, a));
  CHECK((g_toom3_runs > 0) == (ALGO_TOOM3_ENABLED == 1));
  big_integer_delete(a);
  big_integer_delete(product);
}

/*
** Deferred carries (algo_schoolbook.c). How many products a sum of limbs
** takes before being cut, on known cases: 18 in base 10, 256 in base 16,
** a single one in base 3, whose B^2 is already close to 2^64.
*/
static void	products_per_division(void)
{
  unsigned int	k;

  CHECK(algo_schoolbook_products_per_division(2) >= 1);
#if !defined(LIMB_NARROW) && ULONG_MAX > 4294967295UL
  CHECK(algo_schoolbook_products_per_division(
	  big_integer_choose_limb_base(10, &k)) == 18);
  CHECK(algo_schoolbook_products_per_division(
	  big_integer_choose_limb_base(16, &k)) == 256);
  CHECK(algo_schoolbook_products_per_division(
	  big_integer_choose_limb_base(3, &k)) == 1);
#else
  (void)k;
#endif
}

static void	fill_limbs(t_limb *limbs, size_t count, unsigned long base,
			   int worst)
{
  size_t	i;

  i = 0;
  while (i < count)
    {
      limbs[i] = (t_limb)(worst ? base - 1 : (unsigned long)rand() % base);
      ++i;
    }
}

/*
** The columns give exactly the limbs of the rows, in every base from 2 to
** 248 whose B leaves room for them, on the worst case (every limb B - 1:
** the largest sums) and on random limbs, for lengths from 1 to 40 limbs.
*/
static void	columns_case(unsigned long base, const size_t len[2], int worst)
{
  t_limb	a[40];
  t_limb	b[40];
  t_limb	rows[80];
  t_limb	columns[80];
  t_big_natural_view_only	va;
  t_big_natural_view_only	vb;
  t_big_natural		r;

  fill_limbs(a, len[0], base, worst);
  fill_limbs(b, len[1], base, worst);
  va.limbs = a;
  va.limb_count = len[0];
  vb.limbs = b;
  vb.limb_count = len[1];
  r.limb_count = len[0] + len[1];
  memset(rows, 0, sizeof(rows));
  memset(columns, 0, sizeof(columns));
  r.limbs = rows;
  algo_schoolbook_multiply_rows(base, r, va, vb);
  r.limbs = columns;
  algo_schoolbook_multiply_columns(base, r, va, vb);
  CHECK(memcmp(rows, columns, r.limb_count * sizeof(t_limb)) == 0);
}

static void	columns_equal_rows(void)
{
  static const size_t	lens[][2] = {{1, 1}, {1, 40}, {40, 1}, {3, 31},
				       {17, 19}, {31, 31}, {40, 40}};
  unsigned int	symbols;
  unsigned int	k;
  unsigned long	base;
  size_t	i;
  int		worst;

  symbols = 2;
  while (symbols <= 248)
    {
      base = big_integer_choose_limb_base(symbols, &k);
      i = 0;
      while (algo_schoolbook_products_per_division(base) >= 2
	     && i < sizeof(lens) / sizeof(lens[0]))
	{
	  for (worst = 0; worst <= 1; ++worst)
	    columns_case(base, lens[i], worst);
	  ++i;
	}
      ++symbols;
    }
}

/*
** The point of it: 31 x 31 limbs in base 10 (the largest base case under
** Karatsuba). By rows, one division per product: 961. By columns: two per
** column (61 columns) and one more in each of the 27 columns that take at
** least 18 products: 149, 6.4 times fewer.
*/
/*
** The divisions by B of a 31 x 31 limbs product in base 10, all limbs
** B - 1, by rows (columns == 0) or by columns.
*/
static size_t	schoolbook_divisions(int columns)
{
  t_limb	a[31];
  t_limb	product[62];
  t_big_natural_view_only	va;
  t_big_natural		r;
  unsigned long	base;
  unsigned int	k;

  base = big_integer_choose_limb_base(10, &k);
  fill_limbs(a, 31, base, 1);
  va.limbs = a;
  va.limb_count = 31;
  r.limbs = product;
  r.limb_count = 62;
  memset(product, 0, sizeof(product));
  g_limb_divisions = 0;
  if (columns)
    algo_schoolbook_multiply_columns(base, r, va, va);
  else
    algo_schoolbook_multiply_rows(base, r, va, va);
  return (g_limb_divisions);
}

static void	deferred_carries_divide_less(void)
{
  size_t	by_rows;
  size_t	by_columns;

  by_rows = schoolbook_divisions(0);
  by_columns = schoolbook_divisions(1);
  CHECK(by_rows == 961);
  CHECK(by_columns * 5 <= by_rows);
#if !defined(LIMB_NARROW) && ULONG_MAX > 4294967295UL
  CHECK(by_columns == 149);
#endif
}

/*
** The in-place addition refuses numbers of different limb bases, as the
** ordinary addition does, and leaves left unchanged (audit 2, B02: a
** decimal number and a hexadecimal one).
*/
static void	in_place_refuses_mixed_bases(void)
{
  t_big_integer	*left;
  t_big_integer	*right;
  char		*text;

  left = test_big_integer("1000000000000000000");
  right = test_big_integer_base("10000000", 8, "0123456789abcdef");
  CHECK(left != NULL && right != NULL);
  CHECK(big_integer_try_add_in_place(left, right, FALSE) == FALSE);
  CHECK(big_integer_try_add_in_place(left, right, TRUE) == FALSE);
  text = big_integer_to_str(left, test_notation(TEST_DECIMAL), '-');
  CHECK(text != NULL && strcmp(text, "1000000000000000000") == 0);
  free(text);
  big_integer_delete(left);
  big_integer_delete(right);
}

/*
** The columns keep their carry within LIMB_MAX_WIDE: they take a product
** only while the shorter operand has at most LIMB_MAX_WIDE / (B - 1)
** limbs, and leave the rest to the rows (audit 2, B08).
*/
static void	columns_bound_their_carry(void)
{
  unsigned long	base;
  unsigned int	k;
  size_t	limit;

  base = big_integer_choose_limb_base(2, &k);
  limit = LIMB_MAX_WIDE / (base - 1);
  CHECK(algo_schoolbook_columns_fit(base, limit, limit) == TRUE);
  CHECK(algo_schoolbook_columns_fit(base, limit + 1, limit + 1) == FALSE);
  CHECK(algo_schoolbook_columns_fit(base, limit + 1, 5) == TRUE);
}

/*
** The algorithms of division, in the order of preference of
** big_integer_divide_choose.
*/
static const t_division_algorithm	*const g_division_order[] =
{
  &g_algo_repeated_subtraction,
  &g_algo_short_quotient,
  &g_algo_burnikel_ziegler,
  &g_algo_knuth
};

/*
** Whether the division algorithm chosen for task is the first one, in the
** order of preference, that is enabled and fits: whatever the options and
** the way of choosing (make DISPATCH=if or table).
*/
static int	division_choice_is_first(const t_division_task *task)
{
  const t_division_algorithm	*chosen;
  size_t			i;
  int				ok;

  chosen = big_integer_divide_choose(task);
  ok = (chosen->enabled == TRUE && chosen->fits(task) == TRUE);
  i = 0;
  while (g_division_order[i] != chosen)
    {
      ok = ok && (g_division_order[i]->enabled == FALSE
		  || g_division_order[i]->fits(task) == FALSE);
      ++i;
    }
  return (ok);
}

/*
** A number of digits decimal digits: first, then zeros.
*/
static t_big_integer	*leading_digit_number(char first, size_t digits)
{
  static char	text[10001];

  text[0] = first;
  memset(text + 1, '0', digits - 1);
  text[digits] = '\0';
  return (test_big_integer(text));
}

/*
** Four typical divisions (digits of the dividend, of the divisor): a
** quotient of 2, small numbers, a quotient of about 50 limbs by a divisor
** of 1 000, a quotient of about 700 limbs by a divisor of 200. With every
** option on and 9-digit limbs, each one lands on its own algorithm.
*/
#if ALGO_REPEATED_SUBTRACTION_ENABLED == 1		\
  && ALGO_SHORT_QUOTIENT_ENABLED == 1			\
  && ALGO_BURNIKEL_ZIEGLER_ENABLED == 1 && !defined(LIMB_NARROW)
# define DIVISION_NAMES_KNOWN	1
#else
# define DIVISION_NAMES_KNOWN	0
#endif

static void	division_choice(void)
{
  static const char	*const expected[4] = {"repeated_subtraction", "knuth",
					    "short_quotient",
					    "burnikel_ziegler"};
  static const size_t	digits[4][2] = {{9000, 9000}, {45, 27}, {9441, 9000},
				       {8100, 1800}};
  t_big_integer		*operands[2];
  t_division_task	task;
  size_t		i;

  for (i = 0; i < 4; ++i)
    {
      operands[0] = leading_digit_number((i == 0) ? '2' : '9',
					 digits[i][0]);
      operands[1] = leading_digit_number('1', digits[i][1]);
      task.dividend = operands[0];
      task.divisor = operands[1];
      task.quotient = NULL;
      task.remainder = NULL;
      CHECK(division_choice_is_first(&task));
      CHECK(DIVISION_NAMES_KNOWN == 0
	    || strcmp(big_integer_divide_choose(&task)->name,
		      expected[i]) == 0);
      big_integer_delete(operands[0]);
      big_integer_delete(operands[1]);
    }
}

/*
** The algorithm of multiplication chosen for typical lengths, whatever the
** options (make KARATSUBA=0, TOOM=0) and the way of choosing (make
** DISPATCH=if or table): both ways must pick the same one. The scratch
** announced is the one the chosen algorithm needs.
*/
static const char	*expected_multiplication(size_t la, size_t lb)
{
  const char	*name;

  name = "schoolbook";
  if (ALGO_TOOM3_ENABLED == 1 && lb >= ALGO_TOOM3_LIMBS
      && lb > 2 * ((la + 2) / 3))
    name = "toom3";
  else if (ALGO_KARATSUBA_ENABLED == 1 && lb >= ALGO_KARATSUBA_LIMBS
	   && lb > la / 2)
    name = "karatsuba";
  else if (ALGO_KARATSUBA_ENABLED == 1 && lb >= ALGO_KARATSUBA_LIMBS)
    name = "blocks";
  return (name);
}

static void	multiplication_choice(void)
{
  static const size_t	sizes[][2] = {{1, 1}, {10, 10}, {31, 31}, {32, 32},
					 {40, 40}, {64, 33}, {64, 32},
					 {191, 191}, {192, 192}, {300, 300},
					 {1000, 40}, {1000, 600}, {5000, 31}};
  const t_algorithm	*chosen;
  size_t		i;

  i = 0;
  while (i < sizeof(sizes) / sizeof(sizes[0]))
    {
      chosen = big_integer_multiply_choose(sizes[i][0], sizes[i][1]);
      CHECK(my_strcmp(chosen->name,
		      expected_multiplication(sizes[i][0], sizes[i][1])) == 0);
      CHECK(chosen->enabled == TRUE);
      CHECK(big_integer_multiply_need(sizes[i][1], sizes[i][0])
	    == chosen->need(sizes[i][0], sizes[i][1]));
      ++i;
    }
}

/*
** Karatsuba (through big_integer_multiply, in a KARATSUBA=1 build) and the
** schoolbook give the same product, on operands around the threshold, balanced
** or not, random or all nines. In a KARATSUBA=0 build, both sides are the
** schoolbook.
*/
static void	karatsuba_equals_school(void)
{
  static const size_t	sizes[][2] = {{32, 32}, {33, 32}, {64, 33},
					      {65, 32}, {100, 7}, {300, 150},
					      {301, 299}, {500, 40},
					      {777, 257}, {1000, 1000}};
  t_big_integer			*n[3];
  unsigned int		k;
  size_t		i;
  int			ok;

  big_integer_choose_limb_base(10, &k);
  ok = 1;
  for (i = 0; i < 20; ++i)
    {
      n[0] = limbs_number(sizes[i % 10][0], k, i >= 10);
      n[1] = limbs_number(sizes[i % 10][1], k, i >= 15);
      n[2] = big_integer_new_empty();
      ok = ok && big_integer_multiply(n[2], n[0], n[1]) == TRUE
	&& school_gives(n[0], n[1], n[2]);
      big_integer_delete(n[0]);
      big_integer_delete(n[1]);
      big_integer_delete(n[2]);
    }
  CHECK(ok);
}

/*
** make NATIVE=1: one-limb operands are computed at once. Every pair of
** values at the edges of a limb (0, 1, 2, B / 2, B - 2, B - 1), with
** every sign, through the five operations, checked against C's own
** long long arithmetic (C99 truncates toward zero, like the subject).
** In a NATIVE=0 build, the same cases check the general algorithms.
*/
/*
** The five operations of native_matches_c, in the order of i / 144, and
** what C finds for them.
*/
static const t_big_integer_op	g_native_ops[5] =
{
  &big_integer_add,
  &big_integer_subtract,
  &big_integer_multiply,
  &big_integer_divide,
  &big_integer_modulo
};

static long long	native_result(int op, long long x, long long y)
{
  long long	r;

  if (op == 0)
    r = x + y;
  else if (op == 1)
    r = x - y;
  else if (op == 2)
    r = x * y;
  else if (op == 3)
    r = x / y;
  else
    r = x % y;
  return (r);
}

/*
** Case i: x and y among the values v (and their opposites), the
** operation i / 144. A division by zero is skipped.
*/
static int	native_c_case(int i, const long long v[6])
{
  long long	x;
  long long	y;
  char		a[32];
  char		b[32];
  char		expected[48];

  x = v[i % 6] * ((i / 36) % 2 ? -1 : 1);
  y = v[(i / 6) % 6] * ((i / 72) % 2 ? -1 : 1);
  if (y == 0 && (i / 144) >= 3)
    return (1);
  sprintf(a, "%lld", x);
  sprintf(b, "%lld", y);
  sprintf(expected, "%lld", native_result(i / 144, x, y));
  return (check_op(g_native_ops[i / 144], a, b, expected));
}

static void	native_matches_c(void)
{
  long long	v[6];
  unsigned int	k;
  int		i;
  int		ok;

  v[3] = (long long)big_integer_choose_limb_base(10, &k);
  v[0] = 0;
  v[1] = 1;
  v[2] = 2;
  v[4] = v[3] - 2;
  v[5] = v[3] - 1;
  v[3] = v[3] / 2;
  ok = 1;
  for (i = 0; i < 6 * 6 * 4 * 5; ++i)
    ok = ok && native_c_case(i, v);
  CHECK(ok);
}

/*
** make INLINE=1: a new number keeps its only limb in its struct, so a
** small number costs one allocation (the struct) instead of two (the
** struct and its array); it gets a real array when it grows, and gives
** it back when deleted.
*/
static void	inline_limb(void)
{
  t_big_integer		*n;
  char		*str;
  size_t	calls;

  calls = xtest_calls();
  n = test_big_integer("42");
  CHECK(n != NULL && xtest_calls() - calls == ((BIG_INTEGER_INLINE_ENABLED == 1)
					       ? 1 : 2));
  CHECK(BIG_INTEGER_INLINE_ENABLED == 0 || (n->abs.limbs == &n->own_limb
				    && n->limb_capacity == 1));
  str = big_integer_to_str(n, test_notation(TEST_DECIMAL), '-');
  CHECK(str != NULL && strcmp(str, "42") == 0);
  xfree(str);
  big_integer_delete(n);
  n = test_big_integer("123456789012345678901234567890");
  CHECK(n != NULL && n->abs.limbs != &n->own_limb && n->abs.limb_count >= 4);
  big_integer_delete(n);
}

/*
** big_integer_read_small reads a text of at most k significant digits straight
** into one limb; a longer, empty or invalid text is refused.
*/
static void	read_small(void)
{
  const t_notation	*notation;
  char		text[40];
  t_limb	limb;
  unsigned int	k;

  notation = test_notation(TEST_DECIMAL);
  k = notation->digits_per_limb;
  memset(text, '9', k);
  CHECK(big_integer_read_small(text, k, notation, &limb) == TRUE
	&& limb == notation->limb_base - 1);
  memset(text, '0', 20);
  text[20] = '4';
  text[21] = '2';
  CHECK(big_integer_read_small(text, 22, notation, &limb) == TRUE
	&& limb == 42);
  CHECK(big_integer_read_small("0", 1, notation, &limb) == TRUE && limb == 0);
  text[0] = '1';
  memset(text + 1, '0', k);
  CHECK(big_integer_read_small(text, k + 1, notation, &limb) == FALSE);
  CHECK(big_integer_read_small("12a", 3, notation, &limb) == FALSE);
  CHECK(big_integer_read_small("", 0, notation, &limb) == FALSE);
}

/*
** A number of limbs limbs in the base of the given symbols: every digit
** the largest, or random ones (the first one never zero).
*/
static t_big_integer	*toom_number(const char *base, size_t limbs,
				     int largest)
{
  static char	text[40001];
  size_t	len;
  size_t	b;
  unsigned int	k;
  size_t	i;

  b = strlen(base);
  big_integer_choose_limb_base((unsigned int)b, &k);
  len = limbs * k;
  for (i = 0; i < len; ++i)
    text[i] = largest ? base[b - 1] : base[(i == 0) + rand() % (b - (i == 0))];
  return (test_big_integer_base(text, len, base));
}

/*
** Toom-3 (through big_integer_multiply, in a TOOM=1 build) and the schoolbook
** give the same product: around its threshold (192 limbs) and the limit of two
** thirds (a 193-limb operand has thirds of 65: 131 limbs take Toom-3, 129 stay
** with Karatsuba), several levels deep (2000 limbs), with every digit the
** largest (the extremes of the negative values of the evaluation), in base 10
** and in base 3, where 3 divides the limb base (the exact divisions by 3 of the
** interpolation).
*/
static void	toom_equals_school(void)
{
  static const size_t	sizes[8][2] = {{192, 192}, {193, 131}, {193, 129},
				       {600, 401}, {600, 400}, {1000, 700},
				       {2000, 2000}, {450, 449}};
  static const char	*bases[2] = {"0123456789", "012"};
  t_big_integer			*n[3];
  size_t		i;
  int			ok;

  srand(17);
  ok = 1;
  for (i = 0; i < 32; ++i)
    {
      n[0] = toom_number(bases[i / 16], sizes[i % 8][0], (i / 8) % 2);
      n[1] = toom_number(bases[i / 16], sizes[i % 8][1], (i / 8) % 2);
      n[2] = big_integer_new_empty();
      ok = ok && big_integer_multiply(n[2], n[0], n[1]) == TRUE
	&& school_gives(n[0], n[1], n[2]);
      big_integer_delete(n[0]);
      big_integer_delete(n[1]);
      big_integer_delete(n[2]);
    }
  CHECK(ok);
}

/* ---- the addition in place (big_integer_try_add_in_place) ---- */

/*
** Tries left + right (or left - right) in place: left afterwards, in
** decimal (to free), and whether it was done.
*/
static char	*in_place_try(const char *a, const char *b, t_bool subtract,
			      t_bool *done)
{
  t_big_integer	*left;
  t_big_integer	*right;
  char		*buf;

  left = test_big_integer(a);
  right = test_big_integer(b);
  *done = big_integer_try_add_in_place(left, right, subtract);
  buf = big_integer_to_str(left, test_notation(TEST_DECIMAL), '-');
  big_integer_delete(left);
  big_integer_delete(right);
  return (buf);
}

/*
** Expected NULL means refused, and left must then be unchanged.
*/
static int	in_place(const char *a, const char *b, t_bool subtract,
			 const char *expected)
{
  char		*buf;
  t_bool	done;
  int		ok;

  buf = in_place_try(a, b, subtract, &done);
  ok = (expected == NULL) ? (done == FALSE && strcmp(buf, a) == 0)
    : (done == TRUE && strcmp(buf, expected) == 0);
  if (!ok)
    fprintf(stderr, "      %s %c %s: done %d, got %s\n", a,
	    subtract ? '-' : '+', b, done, buf);
  free(buf);
  return (ok);
}

static void	in_place_cases(void)
{
  CHECK(in_place("1000000000000000000000", "1", FALSE,
		 "1000000000000000000001"));
  CHECK(in_place("1000000000999999999", "1", FALSE,
		 "1000000001000000000"));
  CHECK(in_place("-1000000000000000000000", "1", TRUE,
		 "-1000000000000000000001"));
  CHECK(in_place("999999999999999999999999999999999999", "1", FALSE, NULL));
  CHECK(in_place("123456789", "987654321", FALSE, NULL));
  CHECK(in_place("0", "5", FALSE, NULL));
  CHECK(in_place("1000000000000000000", "1", TRUE, "999999999999999999"));
  CHECK(in_place("1000000000000000000", "-1", FALSE, "999999999999999999"));
  CHECK(in_place("-5", "-5", TRUE, "0"));
  CHECK(in_place("5", "7", TRUE, NULL));
  CHECK(in_place("7", "0", TRUE, "7"));
}

static void	random_digits_to(char *s, int len)
{
  int		i;

  s[0] = (char)('1' + rand() % 9);
  for (i = 1; i < len; ++i)
    s[i] = (rand() % 3 == 0) ? '9' : (char)('0' + rand() % 10);
  s[len] = '\0';
}

/*
** Wherever it applies, the addition in place gives what the usual way
** gives, and wherever it refuses, it leaves left as it was.
*/
/*
** The text of a signed number as the operations take it: "+" dropped.
*/
static const char	*signed_text(const char *s)
{
  return ((s[0] == '-') ? s : s + 1);
}

/*
** What a + b or a - b should give, computed the usual way.
*/
static char	*expected_text(t_bool subtract, const char *a, const char *b)
{
  t_big_integer	*result;
  char		*text;

  result = big_integer_new_empty();
  op_str(subtract ? &big_integer_subtract : &big_integer_add, result, a, b);
  text = big_integer_to_str(result, test_notation(TEST_DECIMAL), '-');
  big_integer_delete(result);
  return (text);
}

/*
** One random case: written in place, the result is right; refused, left
** is unchanged.
*/
static int	in_place_case(void)
{
  char		a[80];
  char		b[80];
  char		*want;
  char		*got;
  int		ok;
  t_bool	subtract;
  t_bool	done;

  a[0] = (rand() % 2) ? '-' : '+';
  b[0] = (rand() % 2) ? '-' : '+';
  random_digits_to(a + 1, 1 + rand() % 60);
  random_digits_to(b + 1, 1 + rand() % 40);
  subtract = (rand() % 2) ? TRUE : FALSE;
  want = expected_text(subtract, signed_text(a), signed_text(b));
  got = in_place_try(signed_text(a), signed_text(b), subtract, &done);
  ok = strcmp(got, (done == TRUE) ? want : signed_text(a)) == 0;
  if (!ok)
    fprintf(stderr, "      %s %c %s: done %d, got %s, expected %s\n", a,
	    subtract ? '-' : '+', b, done, got, want);
  free(want);
  free(got);
  return (ok);
}

static void	in_place_random(void)
{
  int		i;
  int		ok;

  srand(2026);
  ok = 1;
  for (i = 0; i < 2000 && ok; ++i)
    ok = in_place_case();
  CHECK(ok);
}

const t_test		g_big_integer_tests[] =
{
  {"official tests: infin_add", &official_addition},
  {"official tests: infin_mult", &official_multiplication},
  {"subtraction", &subtraction_cases},
  {"division by repeated subtraction: against Knuth",
   &subtraction_equals_knuth},
  {"division by repeated subtraction: on both sides of its limit",
   &subtraction_threshold_cases},
  {"in place: + and - written into left, or refused", &in_place_cases},
  {"in place: 2000 random cases, against the usual way", &in_place_random},
  {"zero never has a sign", &zero_has_no_sign},
  {"carries and leading zeros", &carry_and_leading_zeros},
  {"invalid inputs refused", &invalid_inputs},
  {"getter: position from the units", &getter_counts_from_units},
  {"limb base: both limits, in every base from 2 to 248", &limb_base_limits},
  {"multiplication: the algorithm chosen for typical lengths",
   &multiplication_choice},
  {"division: the algorithm chosen for typical cases", &division_choice},
  {"in place: numbers of different bases refused",
   &in_place_refuses_mixed_bases},
  {"deferred carries: the carry stays within its width",
   &columns_bound_their_carry},
  {"deferred carries: products per division, known bases",
   &products_per_division},
  {"limbs: an array too large to count is refused", &limbs_new_never_wraps},
  {"Toom-3 runs when enabled, whatever Karatsuba", &toom3_runs_when_enabled},
  {"deferred carries: columns equal rows, bases 2 to 248", &columns_equal_rows},
  {"deferred carries: 149 divisions instead of 961",
   &deferred_carries_divide_less},
  {"Karatsuba and the schoolbook give the same limbs",
   &karatsuba_equals_school},
  {"Toom-3 and the schoolbook give the same limbs", &toom_equals_school},
  {"native one-limb computation, checked against C", &native_matches_c},
  {"inline limb: one allocation for a small number", &inline_limb},
  {"Burnikel-Ziegler and Knuth find the same q and r", &bz_equals_knuth},
  {"the division with a short quotient and Knuth agree", &short_equals_knuth},
  {"a small number read straight into one limb", &read_small},
  {"aliasing refused", &aliasing_is_refused},
  {"reusable result", &result_is_reusable},
  {"division: truncated toward zero", &division_cases},
  {"modulo: sign of the dividend", &modulo_cases},
  {"division by zero refused", &division_by_zero},
  {"a = q * b + r on 300 big numbers", &big_division_identity},
  {"20 000 random computations x5 operations", &random_vs_native},
  {"any base (2, 16, the subject's symbols)", &any_base},
  {"two different bases refused", &mixed_bases_refused},
  {NULL, NULL}
};
