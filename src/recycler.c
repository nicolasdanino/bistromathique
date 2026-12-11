/*
** recycler.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include "recycler.h"
#include "debug.h"

/*
** The field of the object that holds the address of the next stored
** object.
**
** Called by: recycler_get, recycler_put
*/
static void	**recycler_next(const t_recycler *recycler, void *object)
{
  void		**next;

  next = (void **)((char *)object + recycler->link_offset);
  return (next);
}

/*
** Called by: bistro_computation_init (bistro.c), walk_init (binary_tree_walk.c)
*/
void		recycler_init(t_recycler *recycler, size_t link)
{
  BISTRO_ASSERT(recycler != NULL && link % sizeof(void *) == 0);
  recycler->free_list = NULL;
  recycler->link_offset = link;
  recycler->reused = 0;
}

/*
** Takes back the last stored object, or NULL if the recycler is empty.
**
** Called by: bistro_big_integer_get (bistro_eval.c), recycler_destroy,
**            walk_push (binary_tree_walk.c)
*/
void		*recycler_get(t_recycler *recycler)
{
  void		*object;

  object = recycler->free_list;
  if (object != NULL)
    {
      recycler->free_list = *recycler_next(recycler, object);
      ++recycler->reused;
    }
  return (object);
}

/*
** Called by: bistro_big_integer_put (bistro_eval.c),
**            walk_pop (binary_tree_walk.c)
*/
void		recycler_put(t_recycler *recycler, void *object)
{
  BISTRO_ASSERT(recycler != NULL);
  if (object != NULL)
    {
      *recycler_next(recycler, object) = recycler->free_list;
      recycler->free_list = object;
    }
}

/*
** Called by: bistro_computation_destroy (bistro.c)
*/
void		recycler_destroy(t_recycler *recycler,
				 void (*f_free)(void *object))
{
  void		*object;

  object = recycler_get(recycler);
  while (object != NULL)
    {
      f_free(object);
      object = recycler_get(recycler);
    }
  recycler->reused = 0;
}
