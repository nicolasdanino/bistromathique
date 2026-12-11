/*
** pool.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include "pool.h"
#include "xlib.h"
#include "debug.h"

/*
** The room an object of size bytes takes in the pool: its size rounded
** up to a multiple of the size of a pointer, so that every object is
** properly aligned.
**
** Called by: lexer_token_size (lexer.c), pool_alloc, pool_new_block,
**            pool_reserve
*/
size_t		pool_size(size_t size)
{
  size_t	align;
  size_t	rounded;

  align = sizeof(void *);
  rounded = (size + align - 1) / align * align;
  return (rounded);
}

/*
** Called by: bistro_computation_init (bistro.c), pool_destroy,
**            walk_init (binary_tree_walk.c)
*/
void		pool_init(t_pool *pool)
{
  pool->block = NULL;
  pool->used = 0;
  pool->size = 0;
}

/*
** Opens a new block of total bytes, header included, and hooks it in
** front of the chain of previous blocks.
**
** Called by: pool_alloc, pool_reserve
*/
static t_bool	pool_new_block(t_pool *pool, size_t total)
{
  char		*block;

  block = xmalloc(total);
  if (block != NULL)
    {
      *(char **)block = pool->block;
      pool->block = block;
      pool->used = pool_size(sizeof(char *));
      pool->size = total;
    }
  return ((block != NULL) ? TRUE : FALSE);
}

/*
** Reserves in one go the exact room for size bytes of objects: a single
** block with nothing wasted, when the need is known in advance.
**
** Called by: lexer_reserve (lexer.c)
*/
t_bool		pool_reserve(t_pool *pool, size_t size)
{
  t_bool	ok;

  BISTRO_ASSERT(pool != NULL);
  ok = (size <= POOL_LARGEST_OBJECT)
    ? pool_new_block(pool, pool_size(sizeof(char *)) + size) : FALSE;
  return (ok);
}

/*
** Cuts size bytes out of the current block. If there is no room left
** (nothing reserved, or a reservation that was too small), opens a 64 KB
** block: it is the safety net. Returns NULL if memory runs out.
**
** Called by: pool_or_malloc, walk_push (binary_tree_walk.c)
*/
void		*pool_alloc(t_pool *pool, size_t size)
{
  void		*ptr;
  size_t	header;

  BISTRO_ASSERT(pool != NULL && size > 0);
  ptr = NULL;
  size = (size <= POOL_LARGEST_OBJECT) ? pool_size(size) : 0;
  header = pool_size(sizeof(char *));
  if (size > 0 && (pool->block == NULL || pool->used + size > pool->size))
    {
      pool_new_block(pool, (size + header > POOL_BLOCK_SIZE)
		     ? size + header : POOL_BLOCK_SIZE);
    }
  if (size > 0 && pool->block != NULL && pool->used + size <= pool->size)
    {
      ptr = pool->block + pool->used;
      pool->used = pool->used + size;
    }
  return (ptr);
}

/*
** Frees every block, going up the chain.
**
** Called by: binary_tree_fold (binary_tree_walk.c),
**            binary_tree_visit (binary_tree_walk.c),
**            bistro_computation_destroy (bistro.c)
*/
void		pool_destroy(t_pool *pool)
{
  char		*previous;

  BISTRO_ASSERT(pool != NULL);
  while (pool->block != NULL)
    {
      previous = *(char **)pool->block;
      xfree(pool->block);
      pool->block = previous;
    }
  pool_init(pool);
}

/*
** Called by: binary_tree_new (binary_tree.c), lexer_token_new (token.c),
**            lexer_token_own_text (token.c), list_node_new (list.c)
*/
void		*pool_or_malloc(t_pool *pool, size_t size)
{
  void		*ptr;

  ptr = (pool != NULL) ? pool_alloc(pool, size) : xmalloc(size);
  return (ptr);
}

/*
** An object from the pool is never freed alone: pool_destroy takes care
** of it.
**
** Called by: binary_tree_delete (binary_tree.c), lexer_token_new (token.c),
**            list_pop_back (list.c)
*/
void		pool_or_free(const t_pool *pool, void *ptr)
{
  if (pool == NULL)
    xfree(ptr);
}

/*
** The number of blocks in the pool: 1 when the reservation was exact.
**
** Called by: bistro_print_pool_stats (bistro_stat.c)
*/
size_t		pool_blocks(const t_pool *pool)
{
  const char	*block;
  size_t	count;

  count = 0;
  block = pool->block;
  while (block != NULL)
    {
      ++count;
      block = *(char * const *)block;
    }
  return (count);
}
