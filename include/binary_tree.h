/*
** binary_tree.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 10:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 10:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_BINARY_TREE_H_
# define	BISTRO_BINARY_TREE_H_

# include	<stddef.h>
# include	"pool.h"

/*
** STRUCT
** A generic binary tree: each node carries any data and two children.
** The tree knows nothing about its data: everything about it goes
** through functions supplied by the caller, with a free ctx context.
*/
typedef struct		s_binary_tree
{
  void			*data;
  struct s_binary_tree	*left;
  struct s_binary_tree	*right;
}			t_binary_tree;

typedef void	(*t_binary_tree_free)(void *ptr);
typedef void	*(*t_binary_tree_fold)(void *data, void *left,
				       void *right, void *ctx);
typedef void	(*t_binary_tree_drop)(void *result, void *ctx);
typedef void	(*t_binary_tree_visit)(const t_binary_tree *node, int step,
				       void *ctx);

/*
** CONSTRUCTION
** binary_tree_join creates a node with two children already built. On
** failure, the children stay with the caller.
** binary_tree_delete does not recurse either. pool is NULL, or the pool
** the nodes come from: they are then not freed one by one, pool_destroy
** takes care of it.
*/
t_binary_tree	*binary_tree_new(t_pool *pool, void *data);
t_binary_tree	*binary_tree_join(t_pool *pool, void *data,
				  t_binary_tree *left, t_binary_tree *right);
void		binary_tree_delete(t_binary_tree *tree,
				   t_binary_tree_free f_delete, t_pool *pool);

/*
** EVALUATION
** Computes the tree bottom-up: each node receives its data and the
** results of its two children (NULL for a missing child), and returns
** its own result. Once used, the children's results are handed to
** f_drop, with ctx (which may free or recycle them). If a child fails
** (NULL), the failure goes up.
** Without recursion: the nodes in progress form a stack of frames, so
** the depth of the tree is limited by memory only. Frames are recycled,
** and new frames come from a pool: a handful of mallocs, whatever the
** size of the tree.
*/
void		*binary_tree_fold(t_binary_tree *tree, t_binary_tree_fold f,
				  t_binary_tree_drop f_drop, void *ctx);

/*
** VISIT (binary_tree_walk.c, like the fold)
** f sees each node three times, in the order of a depth-first walk:
** step 0 before its children, step 1 between them, step 2 after them.
** Without recursion either. Returns FALSE if the memory runs out.
*/
t_bool		binary_tree_visit(const t_binary_tree *tree,
				  t_binary_tree_visit f, void *ctx);

#endif		/* !BISTRO_BINARY_TREE_H_ */
