/*
** tests_death.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <string.h>
#include "unit.h"
#include "bistro.h"
#include "big_integer_internal.h"
#include "token.h"
#include "xlib.h"
#include "test_big_integer.h"

/*
** Death tests: a contract broken by the caller (a programming error,
** not a runtime error) must stop the program in debug mode, where
** BISTRO_ASSERT is assert. In a normal build, the assertions do not
** exist, and there is nothing to check.
*/
#ifdef	BISTRO_DEBUG

/*
** The sequences the bistro's contracts refuse, each one named: a reset
** while a number is still live, a second lexing, a second parsing.
*/
static void	reset_with_a_live_number(t_bistro *b)
{
  counter_create(&b->memory.big_integer_counter, 1);
  bistro_reset(b);
}

static void	lex_twice(t_bistro *b)
{
  bistro_lex(b);
  bistro_lex(b);
}

static void	parse_twice(t_bistro *b)
{
  bistro_lex(b);
  bistro_parse(b);
  bistro_parse(b);
}

static void	libraries(void)
{
  t_pool	pool;
  t_recycler	r;
  t_counter	c;
  t_error	e;

  pool_init(&pool);
  counter_init(&c, "c");
  error_init(&e);
  EXPECT_ABORT(list_push_back(NULL, NULL));
  EXPECT_ABORT(list_destroy(NULL, NULL));
  EXPECT_ABORT(pool_alloc(NULL, 8));
  EXPECT_ABORT(pool_alloc(&pool, 0));
  EXPECT_ABORT(recycler_init(&r, 3));
  EXPECT_ABORT(counter_release(&c, 1));
  EXPECT_ABORT(binary_tree_join(NULL, NULL, NULL, NULL));
  EXPECT_ABORT(binary_tree_fold(NULL, NULL, NULL, NULL));
  EXPECT_ABORT(error_set(&e, STATUS_OK, 0, 'x'));
  EXPECT_ABORT(xwrite(1, NULL, 3));
}

static void	expression_modules(void)
{
  t_syntax	s;

  syntax_init(&s, "01", "()+-*/%");
  EXPECT_ABORT(syntax_init(NULL, "01", "()+-*/%"));
  EXPECT_ABORT(syntax_classify(NULL, '0'));
  EXPECT_ABORT(lexer_token_new(NULL, ROLE_DIGIT, NULL, 1));
  EXPECT_ABORT(lexer_token_new(NULL, ROLE_DIGIT, "1", 0));
  EXPECT_ABORT(big_integer_init_zeros(NULL, 1, POSITIVE));
  EXPECT_ABORT(big_integer_set_values(NULL, "1", 1, test_notation("01")));
  EXPECT_ABORT(big_integer_to_str(NULL, test_notation("01"), '-'));
}

static void	bistro_contracts(void)
{
  t_bistro	b;

  bistro_init(&b);
  syntax_init(&b.syntax, "0123456789", "()+-*/%");
  EXPECT_ABORT(bistro_eval(&b));
  b.expr.str = "1+2";
  b.expr.len = 3;
  EXPECT_ABORT(reset_with_a_live_number(&b));
  EXPECT_ABORT(lex_twice(&b));
  EXPECT_ABORT(parse_twice(&b));
  EXPECT_ABORT(bistro_destroy(NULL));
  CHECK(bistro_eval(&b) == STATUS_OK && strcmp(b.result, "3") == 0);
  bistro_destroy(&b);
}

const t_test		g_death_tests[] =
{
  {"contracts of the libraries abort", &libraries},
  {"contracts of syntax, tokens and numbers abort", &expression_modules},
  {"contracts of the bistro abort (a leaked number too)",
   &bistro_contracts},
  {NULL, NULL}
};

#else

static void	skipped(void)
{
  fprintf(stderr, "      (assertions only exist with make DEBUG=1)\n");
}

const t_test		g_death_tests[] =
{
  {"skipped: not a debug build", &skipped},
  {NULL, NULL}
};

#endif
