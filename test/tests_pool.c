/*
** tests_pool.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "unit.h"
#include "list.h"
#include "pool.h"
#include "bistro.h"
#include "eval_stack.h"
#include "recycler.h"
#include "xlib.h"

/*
** 100 000 small objects: all aligned, distinct and usable.
*/
static void	many_small_objects(void)
{
  t_pool	pool;
  char		*prev;
  char		*obj;
  int		i;

  pool_init(&pool);
  prev = NULL;
  for (i = 0; i < 100000; ++i)
    {
      obj = pool_alloc(&pool, 24);
      CHECK(obj != NULL && (uintptr_t)obj % sizeof(void *) == 0);
      CHECK(obj != prev);
      memset(obj, 'x', 24);
      prev = obj;
    }
  pool_destroy(&pool);
  CHECK(pool.block == NULL);
}

/*
** An object larger than a block gets a block of its own size.
*/
static void	object_bigger_than_a_block(void)
{
  t_pool	pool;
  char		*big;

  pool_init(&pool);
  big = pool_alloc(&pool, 3 * POOL_BLOCK_SIZE);
  CHECK(big != NULL);
  memset(big, 'y', 3 * POOL_BLOCK_SIZE);
  CHECK(pool_alloc(&pool, 8) != NULL);
  pool_destroy(&pool);
}

/*
** A list whose nodes come from the pool.
*/
static void	pooled_list(void)
{
  t_pool	pool;
  t_list	list;
  long		i;

  pool_init(&pool);
  list_init_pool(&list, &pool);
  for (i = 0; i < 10000; ++i)
    CHECK(list_push_back(&list, (void *)i) == TRUE);
  CHECK(list.count == 10000 && (long)list_back(&list) == 9999);
  CHECK((long)list_pop_back(&list) == 9999 && list.count == 9999);
  list_destroy(&list, NULL);
  CHECK(list.first == NULL && list.count == 0);
  pool_destroy(&pool);
}

/*
** With the pool (the default), the reservation is exact: a single block,
** filled up to the last byte. Without a pool, there is nothing to check.
*/
static int	exact_in_mode(const char *expr, t_eval_mode mode)
{
  t_bistro	b;
  int		ok;

  bistro_init(&b);
  b.eval_mode = mode;
  syntax_init(&b.syntax, "0123456789", "()+-*/%");
  b.expr.str = expr;
  b.expr.len = strlen(expr);
  ok = (bistro_eval(&b) == STATUS_OK);
  if (ok && bistro_pool(&b) != NULL)
    ok = (pool_blocks(&b.memory.pool) == 1
	  && b.memory.pool.used == b.memory.pool.size);
  if (!ok)
    fprintf(stderr, "      \"%.30s\" : %zu block(s), %zu / %zu bytes\n",
	    expr, pool_blocks(&b.memory.pool), b.memory.pool.used,
	    b.memory.pool.size);
  bistro_destroy(&b);
  return (ok);
}

/*
** The lexer reserves exactly the room of a computation, in both modes
** that keep the tokens: with the tree nodes (EVAL=tree), without them
** (EVAL=rpn). EVAL=stream keeps no tokens at all.
*/
static int	exact_reservation(const char *expr)
{
  return (exact_in_mode(expr, BISTRO_MODE_TREE)
	  && exact_in_mode(expr, BISTRO_MODE_RPN));
}

static void	pool_is_exact(void)
{
  CHECK(exact_reservation("3+6"));
  CHECK(exact_reservation("-(12*(13+15/5*(6/(12+14%(30%5+(10*25)-46)"
			  "+16)-20)/43)*20)"));
  CHECK(exact_reservation("--++-6*12"));
  CHECK(exact_reservation("((((((7))))))"));
  CHECK(exact_reservation("123456789012345678901234567890*98765"));
}

/*
** A test object: the recycler's link is in the middle, the other fields
** must not move.
*/
typedef struct	s_thing
{
  int		before;
  void		*link;
  int		after;
}		t_thing;

static int	g_freed;

static void	free_thing(void *thing)
{
  (void)thing;
  ++g_freed;
}

static void	recycler_basics(void)
{
  t_recycler	r;
  t_thing	a;
  t_thing	b;

  a.before = 1;
  a.after = 2;
  b.before = 3;
  b.after = 4;
  recycler_init(&r, offsetof(t_thing, link));
  CHECK(recycler_get(&r) == NULL);
  recycler_put(&r, &a);
  recycler_put(&r, &b);
  CHECK(recycler_get(&r) == &b && r.reused == 1);
  CHECK(b.before == 3 && b.after == 4);
  recycler_put(&r, &b);
  g_freed = 0;
  recycler_destroy(&r, &free_thing);
  CHECK(g_freed == 2 && recycler_get(&r) == NULL);
  CHECK(a.before == 1 && a.after == 2);
}

/*
** With recycling (the default), the big numbers of a computation are
** taken back from the reserve instead of being created again.
*/
static void	numbers_are_recycled(void)
{
  t_bistro	b;

  bistro_init(&b);
  syntax_init(&b.syntax, "0123456789", "()+-*/%");
  b.expr.str = "1+2+3+4+5+6+7+8+9-(10*11)/12%7";
  b.expr.len = strlen(b.expr.str);
  CHECK(bistro_eval(&b) == STATUS_OK && strcmp(b.result, "43") == 0);
  CHECK(RECYCLER_ENABLED == 0 || b.memory.big_integer_counter.reused > 0);
  CHECK(b.memory.big_integer_counter.live == 0);
  bistro_destroy(&b);
}

/*
** make COMPACT=1: in EVAL=stream and EVAL=rpn, numbers of one limb stay
** small values of the stack, so however long the expression, no more
** than three big numbers are ever alive (the two lent operands and the
** result of the current operation). Here "1+(1+(1+(...1)))", a thousand
** levels deep, whose pending ones fill the stack.
*/
static void	compact_values(void)
{
  static char	expr[4001];
  t_bistro	b;
  int		mode;
  int		i;

  for (i = 0; i < 1000; ++i)
    {
      memcpy(expr + 3 * i, "1+(", 3);
      expr[3001 + i] = ')';
    }
  expr[3000] = '1';
  for (mode = BISTRO_MODE_RPN; mode <= BISTRO_MODE_STREAM; ++mode)
    {
      bistro_init(&b);
      syntax_init(&b.syntax, "0123456789", "()+-*/%");
      b.eval_mode = (t_eval_mode)mode;
      b.expr.str = expr;
      b.expr.len = 4001;
      CHECK(bistro_eval(&b) == STATUS_OK && strcmp(b.result, "1001") == 0);
      CHECK(BISTRO_COMPACT_ENABLED == 0
	    || b.memory.big_integer_counter.peak <= 3);
      CHECK(b.memory.big_integer_counter.live == 0);
      bistro_destroy(&b);
    }
}

/*
** Every function of the pool: rounding, exact reservation, the safety
** net, the NULL pool of pool_or_malloc / pool_or_free, a double destroy.
*/
static void	pool_or_malloc_functions(void);

static void	pool_functions(void)
{
  t_pool	pool;

  CHECK(pool_size(1) == sizeof(void *)
	&& pool_size(sizeof(void *)) == sizeof(void *));
  CHECK(pool_size(sizeof(void *) + 1) == 2 * sizeof(void *));
  pool_init(&pool);
  CHECK(pool_blocks(&pool) == 0 && pool.block == NULL);
  CHECK(pool_reserve(&pool, 3 * pool_size(24)) == TRUE
	&& pool_blocks(&pool) == 1);
  CHECK(pool_alloc(&pool, 24) && pool_alloc(&pool, 24) && pool_alloc(&pool,
								     24));
  CHECK(pool.used == pool.size && pool_blocks(&pool) == 1);
  CHECK(pool_alloc(&pool, 24) != NULL && pool_blocks(&pool) == 2);
  pool_destroy(&pool);
  pool_destroy(&pool);
  CHECK(pool_blocks(&pool) == 0);
  pool_or_malloc_functions();
}

/*
** pool_or_malloc and pool_or_free, with and without a pool: every
** allocation is freed in the end.
*/
static void	pool_or_malloc_functions(void)
{
  t_pool	pool;
  size_t	live;
  void		*p;

  pool_init(&pool);
  live = xtest_live();
  p = pool_or_malloc(NULL, 16);
  CHECK(p != NULL && xtest_live() == live + 1);
  pool_or_free(NULL, p);
  CHECK(xtest_live() == live);
  p = pool_or_malloc(&pool, 16);
  pool_or_free(&pool, p);
  CHECK(xtest_live() == live + 1);
  pool_destroy(&pool);
  CHECK(xtest_live() == live);
}

static void	pool_failure(void)
{
  t_pool	pool;

  pool_init(&pool);
  xtest_fail_at(1);
  CHECK(pool_reserve(&pool, 100) == FALSE && pool_blocks(&pool) == 0);
  xtest_fail_at(1);
  CHECK(pool_alloc(&pool, 8) == NULL);
  xtest_fail_at(0);
  pool_destroy(&pool);
}

/*
** The recycler: empty, a NULL put ignored, reused counted.
*/
static void	recycler_limits(void)
{
  t_recycler	r;
  t_thing	a;

  recycler_init(&r, offsetof(t_thing, link));
  CHECK(recycler_get(&r) == NULL && r.reused == 0);
  recycler_put(&r, NULL);
  CHECK(recycler_get(&r) == NULL);
  recycler_put(&r, &a);
  CHECK(recycler_get(&r) == &a && recycler_get(&r) == NULL && r.reused == 1);
  g_freed = 0;
  recycler_destroy(&r, &free_thing);
  CHECK(g_freed == 0);
}

/*
** An object larger than half the address space is refused: none of the
** pool's sums may wrap around to a small allocation (audit B07).
*/
static void	pool_refuses_huge_objects(void)
{
  t_pool	pool;

  pool_init(&pool);
  CHECK(pool_alloc(&pool, MY_LARGEST_SIZE) == NULL);
  CHECK(pool_alloc(&pool, POOL_LARGEST_OBJECT + 1) == NULL);
  CHECK(pool_reserve(&pool, MY_LARGEST_SIZE) == FALSE);
  CHECK(pool_alloc(&pool, 16) != NULL);
  pool_destroy(&pool);
}

const t_test		g_pool_tests[] =
{
  {"100 000 aligned objects", &many_small_objects},
  {"object larger than a block", &object_bigger_than_a_block},
  {"list whose nodes come from the pool", &pooled_list},
  {"exact reservation (pool)", &pool_is_exact},
  {"recycler: store, take back, free", &recycler_basics},
  {"recycled numbers", &numbers_are_recycled},
  {"compact values: at most three big numbers alive", &compact_values},
  {"pool: every function, NULL pool, double destroy", &pool_functions},
  {"pool: failed allocation", &pool_failure},
  {"pool: huge objects refused, no wrap-around", &pool_refuses_huge_objects},
  {"recycler: empty, NULL put", &recycler_limits},
  {NULL, NULL}
};
