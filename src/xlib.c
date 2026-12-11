/*
** xlib.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:00:00 2026 Nicolas Danino
*/

#include <unistd.h>
#include <stdlib.h>
#include "lib.h"
#include "xlib.h"
#include "debug.h"

/*
** Writes the count bytes of buf. write may write only part of them (to a
** pipe, for example): the rest is written again. Returns -1 if write
** fails.
**
** Called by: lexer_token_write (token.c), my_putchar_fd (lib_output.c),
**            my_putsize_fd (lib_output.c), my_putstr_fd (lib_output.c)
*/
ssize_t		xwrite(int fd, const void *buf, size_t count)
{
  const char	*str;
  size_t	done;
  ssize_t	r;

  BISTRO_ASSERT(buf != NULL || count == 0);
  str = buf;
  done = 0;
  r = 1;
  while (done < count && r > 0)
    {
      r = write(fd, str + done, count - done);
      done = (r > 0) ? done + (size_t)r : done;
    }
  return ((done == count) ? (ssize_t)done : -1);
}

/*
** Reads up to count bytes, in several calls if the input arrives in
** pieces (a pipe), and stops at the end of the input. Returns the number
** of bytes read, or -1 if read fails.
**
** Called by: bistro_read (bistro_run.c)
*/
ssize_t		xread(int fd, void *buf, size_t count)
{
  char		*str;
  size_t	done;
  ssize_t	r;

  BISTRO_ASSERT(buf != NULL || count == 0);
  str = buf;
  done = 0;
  r = 1;
  while (done < count && r > 0)
    {
      r = read(fd, str + done, count - done);
      done = (r > 0) ? done + (size_t)r : done;
    }
  return ((r == -1) ? -1 : (ssize_t)done);
}

/*
** The single entry point for allocations. Unlike the xmalloc of Zappy,
** it never exits the program: it returns NULL, and the error goes up to
** main, which stays the only exit point. One single place where
** allocations could be counted later.
*/
#ifdef	BISTRO_TEST
/*
** TEST BUILDS ONLY (the unit tests are compiled with -DBISTRO_TEST).
** Every allocation goes through xmalloc and every free through xfree:
** the tests can count them, and make the n-th allocation fail.
*/
static size_t	g_xtest_calls = 0;
static size_t	g_xtest_fail_at = 0;
static size_t	g_xtest_live = 0;

/*
** From now on, the n-th call to xmalloc fails (0: none fails).
**
** Called by: the tests only
*/
void		xtest_fail_at(size_t n)
{
  g_xtest_calls = 0;
  g_xtest_fail_at = n;
}

/*
** Called by: the tests only
*/
size_t		xtest_calls(void)
{
  return (g_xtest_calls);
}

/*
** Called by: the tests only
*/
size_t		xtest_live(void)
{
  return (g_xtest_live);
}

/*
** Called by: xmalloc
*/
static t_bool	xtest_malloc_allowed(void)
{
  ++g_xtest_calls;
  return ((g_xtest_calls == g_xtest_fail_at) ? FALSE : TRUE);
}

/*
** Called by: xfree, xmalloc
*/
static void	xtest_track(const void *ptr, int delta)
{
  if (ptr != NULL)
    g_xtest_live = (delta > 0) ? g_xtest_live + 1 : g_xtest_live - 1;
}
#else
/*
** Called by: xmalloc
*/
static t_bool	xtest_malloc_allowed(void)
{
  return (TRUE);
}

/*
** Called by: xfree, xmalloc
*/
static void	xtest_track(const void *ptr, int delta)
{
  (void)ptr;
  (void)delta;
}
#endif

/*
** Called by: big_integer_new_empty (big_integer.c),
**            big_integer_to_str (big_integer.c),
**            bistro_reserve_input_buf (bistro_run.c),
**            eval_expr_copy (eval_expr.c), pool_new_block (pool.c),
**            pool_or_malloc (pool.c), xmalloc_array
*/
void		*xmalloc(size_t size)
{
  void		*ptr;

  ptr = (xtest_malloc_allowed() == TRUE) ? malloc(size) : NULL;
  xtest_track(ptr, 1);
  return (ptr);
}

/*
** An array of count elements of size bytes: NULL when count * size does
** not fit in a size_t (my_mul_size), like any failed allocation.
**
** Called by: big_integer_limbs_new (big_integer_limbs.c),
**            eval_stack_init (eval_stack.c), parser_init (parser.c),
**            tree_builder_init (parser_tree.c), xgrow
*/
void		*xmalloc_array(size_t count, size_t size)
{
  size_t	total;
  void		*ptr;

  ptr = NULL;
  if (my_mul_size(count, size, &total) == TRUE)
    ptr = xmalloc(total);
  return (ptr);
}

/*
** Doubles the capacity of an array of *capacity elements of size bytes,
** count of them in use: a new array, the count elements copied into it
** byte by byte (memcpy is not allowed), the old one freed. NULL if the
** allocation fails: the old array is then kept, unchanged.
**
** Called by: eval_stack_grow (eval_stack.c), parser_grow (parser_rules.c)
*/
void		*xgrow(void *items, size_t count, size_t *capacity, size_t size)
{
  unsigned char	*bigger;
  size_t	doubled;
  size_t	i;

  my_mul_size(*capacity, 2, &doubled);
  bigger = xmalloc_array(doubled, size);
  i = 0;
  while (bigger != NULL && i < count * size)
    {
      bigger[i] = ((const unsigned char *)items)[i];
      ++i;
    }
  if (bigger != NULL)
    {
      xfree(items);
      *capacity = doubled;
    }
  return (bigger);
}

/*
** Frees ptr if it is not NULL. free(NULL) already does nothing since
** C89, but the test makes the intent visible and keeps it in one place:
** callers no longer repeat it before each free.
**
** Called by: algo_burnikel_ziegler_3by2 (algo_burnikel_ziegler.c),
**            algo_burnikel_ziegler_divide (algo_burnikel_ziegler.c),
**            algo_knuth_divide (algo_knuth.c),
**            algo_repeated_subtraction_divide (algo_repeated_subtraction.c),
**            big_integer_delete (big_integer.c),
**            big_integer_limbs_free (big_integer_limbs.c),
**            bistro_computation_destroy (bistro.c), bistro_destroy (bistro.c),
**            bistro_parse (parser_tree.c),
**            burnikel_ziegler_halves (algo_burnikel_ziegler.c),
**            eval_expr (eval_expr.c), eval_stack_destroy (eval_stack.c),
**            lexer_token_delete (token.c), list_destroy (list.c),
**            operator_multiplication_write_limbs (operator_multiplication.c),
**            parser_parse (parser.c), pool_destroy (pool.c),
**            pool_or_free (pool.c), xgrow
*/
void		xfree(void *ptr)
{
  xtest_track(ptr, -1);
  if (ptr != NULL)
    free(ptr);
}
