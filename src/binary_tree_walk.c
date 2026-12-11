/*
** binary_tree_walk.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <stddef.h>
#include "binary_tree.h"
#include "recycler.h"
#include "debug.h"

/*
** Walking a tree without recursion, with while loops only. Each node
** being visited has a frame on an explicit stack, which goes through
** three steps: 0: before its children, 1: between them, 2: after them.
** After step 0 the left child is pushed, after step 1 the right one,
** after step 2 the frame is popped.
**
** The stack is chained by the frames themselves (below), with no list.
** below is a void *, not a struct s_frame *: the recycler reads and
** writes it as a void *, and C only allows an object to be accessed
** through its own type. Its value converts to a t_frame * on its own.
** A finished frame is stored in a recycler and used again; new frames
** are cut out of a pool: a tree one million levels deep costs a few
** hundred mallocs (about 600 measured), not one per frame.
*/
typedef struct		s_frame
{
  void			*below;
  const t_binary_tree	*node;
  void			*results[2];
  int			step;
}			t_frame;

typedef struct		s_walk
{
  t_frame		*top;
  t_recycler		frames;
  t_pool		pool;
}			t_walk;

/*
** Called by: binary_tree_fold, binary_tree_visit
*/
static void	walk_init(t_walk *walk)
{
  walk->top = NULL;
  recycler_init(&walk->frames, offsetof(t_frame, below));
  pool_init(&walk->pool);
}

/*
** Pushes a frame for node (nothing if node is absent): a recycled frame
** if possible, otherwise a new frame from the pool. Returns FALSE if
** the memory runs out.
**
** Called by: binary_tree_fold, binary_tree_visit, walk_step
*/
static t_bool	walk_push(t_walk *walk, const t_binary_tree *node)
{
  t_frame	*frame;

  frame = NULL;
  if (node != NULL)
    {
      frame = recycler_get(&walk->frames);
      frame = (frame != NULL) ? frame : pool_alloc(&walk->pool,
						   sizeof(*frame));
    }
  if (frame != NULL)
    {
      frame->node = node;
      frame->results[0] = NULL;
      frame->results[1] = NULL;
      frame->step = 0;
      frame->below = walk->top;
      walk->top = frame;
    }
  return ((node == NULL || frame != NULL) ? TRUE : FALSE);
}

/*
** Called by: binary_tree_visit, fold_pop
*/
static void	walk_pop(t_walk *walk)
{
  t_frame	*frame;

  frame = walk->top;
  walk->top = frame->below;
  recycler_put(&walk->frames, frame);
}

/*
** Moves the top frame one step forward: after step 0 its left child is
** pushed, after step 1 its right child. Returns FALSE if the memory
** runs out.
**
** Called by: binary_tree_fold, binary_tree_visit
*/
static t_bool	walk_step(t_walk *walk)
{
  t_frame	*frame;
  t_bool	ok;

  frame = walk->top;
  ++frame->step;
  ok = walk_push(walk, (frame->step == 1) ? frame->node->left
		 : frame->node->right);
  return (ok);
}

/*
** f sees each node three times, in the order of a depth-first walk:
** step 0 before its children, step 1 between them, step 2 after them.
** Returns FALSE if the memory runs out (the walk then stops).
**
** Called by: parser_print (parser_tree.c)
*/
t_bool		binary_tree_visit(const t_binary_tree *tree,
				  t_binary_tree_visit f, void *ctx)
{
  t_walk	walk;
  const t_frame	*frame;
  t_bool	ok;

  BISTRO_ASSERT(f != NULL);
  walk_init(&walk);
  ok = walk_push(&walk, tree);
  while (ok == TRUE && walk.top != NULL)
    {
      frame = walk.top;
      f(frame->node, frame->step, ctx);
      if (frame->step < 2)
	ok = walk_step(&walk);
      else
	walk_pop(&walk);
    }
  pool_destroy(&walk.pool);
  return (ok);
}

/*
** binary_tree_fold, on the same walk: after step 2, the node is
** computed from the results of its children, which are then handed to
** f_drop, and its own result goes to its parent (the new top of the
** stack): results[0] if it came back from the left child (the parent
** is at step 1), results[1] if it came back from the right one (step
** 2). If a present child has failed (NULL result), the node fails too.
*/
typedef struct		s_fold
{
  t_binary_tree_fold	f;
  t_binary_tree_drop	f_drop;
  void			*ctx;
  void			*result;
  t_walk		walk;
}			t_fold;

/*
** Pops the top frame, handing the results it received to f_drop.
**
** Called by: binary_tree_fold, fold_finish
*/
static void	fold_pop(t_fold *fold)
{
  const t_frame	*frame;

  frame = fold->walk.top;
  if (fold->f_drop != NULL && frame->results[0] != NULL)
    fold->f_drop(frame->results[0], fold->ctx);
  if (fold->f_drop != NULL && frame->results[1] != NULL)
    fold->f_drop(frame->results[1], fold->ctx);
  walk_pop(&fold->walk);
}

/*
** Computes the node on top of the stack and hands its result to its
** parent. Always TRUE: a status, so that the fold loop is one choice
** between going down and finishing.
**
** Called by: binary_tree_fold
*/
static t_bool	fold_finish(t_fold *fold)
{
  const t_frame	*frame;
  t_frame	*parent;
  void		*result;

  result = NULL;
  frame = fold->walk.top;
  if ((frame->node->left == NULL || frame->results[0] != NULL)
      && (frame->node->right == NULL || frame->results[1] != NULL))
    {
      result = fold->f(frame->node->data, frame->results[0],
		       frame->results[1], fold->ctx);
    }
  fold_pop(fold);
  parent = fold->walk.top;
  if (parent == NULL)
    fold->result = result;
  else
    parent->results[parent->step - 1] = result;
  return (TRUE);
}

/*
** If a frame cannot be allocated, the stack is emptied, the partial
** results are handed to f_drop, and NULL is returned.
**
** Called by: bistro_tree_fold (bistro_tree.c)
*/
void		*binary_tree_fold(t_binary_tree *tree, t_binary_tree_fold f,
				  t_binary_tree_drop f_drop, void *ctx)
{
  t_fold	fold;
  t_bool	ok;

  BISTRO_ASSERT(f != NULL);
  fold.f = f;
  fold.f_drop = f_drop;
  fold.ctx = ctx;
  fold.result = NULL;
  walk_init(&fold.walk);
  ok = walk_push(&fold.walk, tree);
  while (ok == TRUE && fold.walk.top != NULL)
    {
      ok = (fold.walk.top->step < 2) ? walk_step(&fold.walk)
	: fold_finish(&fold);
    }
  while (fold.walk.top != NULL)
    fold_pop(&fold);
  pool_destroy(&fold.walk.pool);
  return (fold.result);
}
