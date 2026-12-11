/*
** pool.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_POOL_H_
# define	BISTRO_POOL_H_

# include	<stddef.h>
# include	"lib.h"

/*
** A memory pool, used by default (make POOL=0 to do without).
**
** Instead of one malloc per object, objects are cut out one after the
** other from a large block. An object is never freed alone: pool_destroy
** frees everything at once. It is meant for objects that all die
** together: the tokens, their list nodes and the tree nodes.
**
** When the room needed is known in advance, pool_reserve opens a single
** block of the exact size. Otherwise, or if the reservation is not
** enough, pool_alloc opens 64 KB blocks (below the threshold where the
** libc switches to mmap), and a larger object gets a block of its own
** size. Each block starts with the address of the previous block: the
** blocks form a chain, with no extra allocation.
*/
typedef enum	e_pool_size
{
  POOL_BLOCK_SIZE = 65536
}		t_pool_size;

# ifdef		USE_POOL
#  define	POOL_ENABLED		1
# else
#  define	POOL_ENABLED		0
# endif

/*
** The largest object the pool takes: half the address space, which no
** allocation can reach anyway. Below it, none of the pool's sums (the
** rounding, the block header, used + size) can wrap around.
*/
# define	POOL_LARGEST_OBJECT	(MY_LARGEST_SIZE / 2)

typedef struct	s_pool
{
  char		*block;
  size_t	used;
  size_t	size;
}		t_pool;

void		pool_init(t_pool *pool);
size_t		pool_size(size_t size);
t_bool		pool_reserve(t_pool *pool, size_t size);
void		*pool_alloc(t_pool *pool, size_t size);
void		pool_destroy(t_pool *pool);
size_t		pool_blocks(const t_pool *pool);

/*
** For code that works with or without a pool: pool is NULL when objects
** are allocated normally, one by one.
*/
void		*pool_or_malloc(t_pool *pool, size_t size);
void		pool_or_free(const t_pool *pool, void *ptr);

#endif		/* !BISTRO_POOL_H_ */
