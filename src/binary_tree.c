/*
** binary_tree.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 22:00:00 2026 Nicolas Danino
*/

#include <stdlib.h>
#include "binary_tree.h"
#include "xlib.h"
#include "debug.h"

/*
** Called by: binary_tree_join, tree_on_number (parser_tree.c)
*/
t_binary_tree	*binary_tree_new(t_pool *pool, void *data)
{
  t_binary_tree	*node;

  node = pool_or_malloc(pool, sizeof(*node));
  if (node != NULL)
    {
      node->data = data;
      node->left = NULL;
      node->right = NULL;
    }
  return (node);
}

/*
** Called by: tree_on_operator (parser_tree.c)
*/
t_binary_tree	*binary_tree_join(t_pool *pool, void *data,
				  t_binary_tree *left, t_binary_tree *right)
{
  t_binary_tree	*node;

  BISTRO_ASSERT(right != NULL);
  node = binary_tree_new(pool, data);
  if (node != NULL)
    {
      node->left = left;
      node->right = right;
    }
  return (node);
}

/*
** Destroys the tree without recursion. While the current node has a left
** child, the tree is rotated to the right (the left child moves up into
** its place); otherwise the node is freed and we move right. Each node
** is freed once, with no stack and no extra memory. With a pool and no
** data to free, there is nothing to do.
**
** Called by: bistro_computation_destroy (bistro.c),
**            parser_delete (parser_tree.c)
*/
void		binary_tree_delete(t_binary_tree *tree,
				   t_binary_tree_free f_delete, t_pool *pool)
{
  t_binary_tree	*left;
  t_binary_tree	*next;

  while (tree != NULL && (pool == NULL || f_delete != NULL))
    {
      if (tree->left != NULL)
	{
	  left = tree->left;
	  tree->left = left->right;
	  left->right = tree;
	  tree = left;
	}
      else
	{
	  next = tree->right;
	  if (f_delete != NULL && tree->data != NULL)
	    f_delete(tree->data);
	  pool_or_free(pool, tree);
	  tree = next;
	}
    }
}
