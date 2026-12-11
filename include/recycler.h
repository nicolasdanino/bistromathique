/*
** recycler.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_RECYCLER_H_
# define	BISTRO_RECYCLER_H_

# include	<stddef.h>

/*
** A reserve of objects to recycle, on the principle of the ObjectPool of
** Zappy: instead of freeing an object that is no longer needed, it is
** stored (recycler_put); the next request takes it back (recycler_get)
** instead of calling malloc.
**
** The reserve costs no memory: a stored object is no longer used, so one
** of its fields (a pointer, at byte link_offset of the object) holds the
** address of the next stored object. Storing or taking back an object
** takes a single step, whatever the number of stored objects (the
** ObjectPool of Zappy went through its whole list on each request).
**
** recycler_get returns NULL if the reserve is empty: the caller then
** creates the object. recycler_destroy frees every stored object with
** f_free.
*/
# ifdef		USE_RECYCLER
#  define	RECYCLER_ENABLED	1
# else
#  define	RECYCLER_ENABLED	0
# endif

typedef struct	s_recycler
{
  void		*free_list;
  size_t	link_offset;
  size_t	reused;
}		t_recycler;

void		recycler_init(t_recycler *recycler, size_t link);
void		*recycler_get(t_recycler *recycler);
void		recycler_put(t_recycler *recycler, void *object);
void		recycler_destroy(t_recycler *recycler,
				 void (*f_free)(void *object));

#endif		/* !BISTRO_RECYCLER_H_ */
