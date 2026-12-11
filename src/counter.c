/*
** counter.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sun Sep 27 19:00:00 2026 Nicolas Danino
** Last update Sun Sep 27 19:00:00 2026 Nicolas Danino
*/

#include "counter.h"
#include "debug.h"
#include "lib.h"

#if BISTRO_COUNTERS_ENABLED == 1

/*
** Called by: bistro_computation_init (bistro.c)
*/
void		counter_init(t_counter *counter, const char *name)
{
  BISTRO_ASSERT(counter != NULL && name != NULL);
  counter->name = name;
  counter->created = 0;
  counter->reused = 0;
  counter->released = 0;
  counter->live = 0;
  counter->peak = 0;
}

/*
** Called by: bistro_big_integer_get (bistro_eval.c), bistro_lex (lexer.c),
**            tree_on_number (parser_tree.c), tree_on_operator (parser_tree.c)
*/
void		counter_create(t_counter *counter, size_t count)
{
  BISTRO_ASSERT(counter != NULL);
  counter->created = counter->created + count;
  counter->live = counter->live + count;
  counter->peak = my_max_size(counter->peak, counter->live);
}

/*
** Called by: bistro_big_integer_get (bistro_eval.c)
*/
void		counter_reuse(t_counter *counter)
{
  BISTRO_ASSERT(counter != NULL);
  ++counter->reused;
  ++counter->live;
  counter->peak = my_max_size(counter->peak, counter->live);
}

/*
** Giving back more objects than are in use is a bug in the caller.
**
** Called by: bistro_big_integer_put (bistro_eval.c),
**            bistro_computation_destroy (bistro.c), lexer_fail (lexer.c)
*/
void		counter_release(t_counter *counter, size_t count)
{
  BISTRO_ASSERT(counter != NULL && count <= counter->live);
  counter->released = counter->released + count;
  counter->live = counter->live - count;
}

/*
** The name of a counter, then spaces up to COUNTER_NAME_WIDTH: the
** columns of every statistics line align, whatever the name.
**
** Called by: counter_print
*/
static void	counter_print_name(const t_counter *counter, int fd)
{
  size_t	len;

  my_putstr_fd(fd, counter->name);
  len = my_strlen(counter->name);
  while (len < COUNTER_NAME_WIDTH)
    {
      my_putstr_fd(fd, " ");
      ++len;
    }
}

/*
** One line: "[stat] numbers  created 4, reused 5, released 9, live 0,
** peak 3".
**
** Called by: bistro_print_stats (bistro_stat.c)
*/
void		counter_print(const t_counter *counter, int fd)
{
  my_putstr_fd(fd, "[stat] ");
  counter_print_name(counter, fd);
  my_putstr_fd(fd, "created ");
  my_putsize_fd(fd, counter->created);
  my_putstr_fd(fd, ", reused ");
  my_putsize_fd(fd, counter->reused);
  my_putstr_fd(fd, ", released ");
  my_putsize_fd(fd, counter->released);
  my_putstr_fd(fd, ", live ");
  my_putsize_fd(fd, counter->live);
  my_putstr_fd(fd, ", peak ");
  my_putsize_fd(fd, counter->peak);
  my_putstr_fd(fd, "\n");
}

#else

/*
** Without the counters (a release build), this file compiles to nothing;
** ISO C still wants at least one declaration in it.
*/
extern int	g_counter_disabled;

#endif
