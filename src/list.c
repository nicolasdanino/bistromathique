/*
** list.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 14:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 22:00:00 2026 Nicolas Danino
*/

#include <stdlib.h>
#include "list.h"
#include "xlib.h"
#include "debug.h"

/*
** Called by: list_init_pool
*/
void		list_init(t_list *list)
{
  BISTRO_ASSERT(list != NULL);
  list->first = NULL;
  list->last = NULL;
  list->count = 0;
  list->pool = NULL;
}

/*
** Called by: list_push_back
*/
t_list_node	*list_node_new(t_pool *pool, void *data)
{
  t_list_node	*node;

  node = pool_or_malloc(pool, sizeof(*node));
  if (node != NULL)
    {
      node->data = data;
      node->next = NULL;
      node->prev = NULL;
    }
  return (node);
}

/*
** Hangs an existing node at the end of the list.
**
** Called by: list_move_back, list_push_back
*/
static void	list_link_back(t_list *list, t_list_node *node)
{
  node->prev = list->last;
  node->next = NULL;
  if (list->last == NULL)
    list->first = node;
  else
    list->last->next = node;
  list->last = node;
  ++list->count;
}

/*
** Hooks a new node right after the last one: no traversal, the list
** knows where its end is.
**
** Called by: lexer_push_token (lexer.c)
*/
t_bool		list_push_back(t_list *list, void *data)
{
  t_list_node	*node;
  t_bool	ok;

  BISTRO_ASSERT(list != NULL);
  ok = FALSE;
  node = list_node_new(list->pool, data);
  if (node != NULL)
    {
      list_link_back(list, node);
      ok = TRUE;
    }
  return (ok);
}

/*
** Moves node from the list from to the end of the list to, without
** allocating anything: two lists sharing their nodes, like the tokens
** reordered in Reverse Polish Notation (EVAL=rpn).
**
** Called by: rpn_move (parser_rpn.c)
*/
void		list_move_back(t_list *from, t_list_node *node, t_list *to)
{
  BISTRO_ASSERT(from != NULL && node != NULL && to != NULL);
  if (node->prev == NULL)
    from->first = node->next;
  else
    node->prev->next = node->next;
  if (node->next == NULL)
    from->last = node->prev;
  else
    node->next->prev = node->prev;
  --from->count;
  list_link_back(to, node);
}

/*
** Calls f on the data of every node, from the first to the last, with
** the free context ctx.
**
** Called by: bistro_print_token_stats (bistro_stat.c),
**            parser_print_rpn (parser_rpn.c)
*/
void		list_for_each(const t_list *list,
			      void (*f)(const void *data, void *ctx), void *ctx)
{
  const t_list_node	*node;

  BISTRO_ASSERT(list != NULL && f != NULL);
  node = list->first;
  while (node != NULL)
    {
      f(node->data, ctx);
      node = node->next;
    }
}

/*
** Frees each node, and its data with f_delete (unless NULL). With a pool,
** there is nothing to free one by one: pool_destroy will do it. The list
** is empty afterwards, ready to be used again.
**
** Called by: bistro_computation_destroy (bistro.c), lexer_fail (lexer.c)
*/
void		list_destroy(t_list *list, void (*f_delete)(void *data))
{
  t_list_node	*node;
  t_list_node	*next;

  BISTRO_ASSERT(list != NULL);
  node = list->first;
  while (node != NULL && list->pool == NULL)
    {
      next = node->next;
      if (f_delete != NULL && node->data != NULL)
	f_delete(node->data);
      xfree(node);
      node = next;
    }
  list->first = NULL;
  list->last = NULL;
  list->count = 0;
}

/*
** The data of the last node (the top of the stack), or NULL.
**
** Called by: bistro_lex (lexer.c)
*/
void		*list_back(const t_list *list)
{
  void		*data;

  BISTRO_ASSERT(list != NULL);
  data = (list->last != NULL) ? list->last->data : NULL;
  return (data);
}

/*
** Removes the last node and returns its data (without freeing it).
**
** Called by: the tests only
*/
void		*list_pop_back(t_list *list)
{
  t_list_node	*node;
  void		*data;

  BISTRO_ASSERT(list != NULL);
  data = NULL;
  node = list->last;
  if (node != NULL)
    {
      data = node->data;
      list->last = node->prev;
      if (list->last == NULL)
	list->first = NULL;
      else
	list->last->next = NULL;
      --list->count;
      pool_or_free(list->pool, node);
    }
  return (data);
}

/*
** An empty list whose nodes will come from pool.
**
** Called by: bistro_computation_init (bistro.c)
*/
void		list_init_pool(t_list *list, t_pool *pool)
{
  list_init(list);
  list->pool = pool;
}
