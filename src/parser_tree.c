/*
** parser_tree.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include "parser.h"
#include "debug.h"
#include "xlib.h"

/*
** EVAL=tree: the sink that builds the tree. Numbers wait on its stack as
** leaves; an operator takes its operands (one if unary: a node with no
** left child) and puts the new node back. Each node points to its token
** in the list: the list owns the tokens, the tree only shows them.
*/
typedef struct		s_tree_builder
{
  t_bistro		*bistro;
  t_binary_tree		**trees;
  size_t		count;
}			t_tree_builder;

/*
** Called by: tree_builder_init (as a callback)
*/
static t_bool	tree_on_number(void *ctx, t_token *token, void *item)
{
  t_tree_builder	*builder;
  t_binary_tree	*leaf;

  (void)token;
  builder = ctx;
  leaf = binary_tree_new(builder->bistro->tokens.pool,
			 ((t_list_node *)item)->data);
  COUNTER_CREATE(&builder->bistro->memory.node_counter, (leaf != NULL) ? 1 : 0);
  if (leaf == NULL)
    error_set(&builder->bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  else
    {
      builder->trees[builder->count] = leaf;
      ++builder->count;
    }
  return ((leaf != NULL) ? TRUE : FALSE);
}

/*
** Called by: bistro_parse, tree_on_operator
*/
static t_binary_tree	*tree_pop(t_tree_builder *builder)
{
  BISTRO_ASSERT(builder->count > 0);
  --builder->count;
  return (builder->trees[builder->count]);
}

/*
** The node op above its operands, which it takes ownership of: if the
** allocation fails, they are destroyed and the error is recorded. The
** token in the list gets the role the parser found (TOKEN_UNARY).
**
** Called by: tree_builder_init (as a callback)
*/
static t_bool	tree_on_operator(void *ctx, t_token *op, void *item)
{
  t_tree_builder	*builder;
  t_token	*token;
  t_binary_tree	*left;
  t_binary_tree	*right;
  t_binary_tree	*node;

  builder = ctx;
  token = ((t_list_node *)item)->data;
  token->type = op->type;
  right = tree_pop(builder);
  left = (op->type == TOKEN_UNARY) ? NULL : tree_pop(builder);
  node = binary_tree_join(builder->bistro->tokens.pool, token, left, right);
  COUNTER_CREATE(&builder->bistro->memory.node_counter, (node != NULL) ? 1 : 0);
  if (node == NULL)
    {
      error_set(&builder->bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
      parser_delete(left, builder->bistro->tokens.pool);
      parser_delete(right, builder->bistro->tokens.pool);
    }
  else
    {
      builder->trees[builder->count] = node;
      ++builder->count;
    }
  return ((node != NULL) ? TRUE : FALSE);
}

/*
** The tree builder, with a stack that has room for every token.
**
** Called by: bistro_parse
*/
static t_bool	tree_builder_init(t_tree_builder *tree,
				  t_parser_actions *actions,
				  t_bistro *bistro)
{
  tree->bistro = bistro;
  tree->count = 0;
  tree->trees = xmalloc_array(bistro->tokens.count + 1,
			      sizeof(*tree->trees));
  actions->on_number = &tree_on_number;
  actions->on_operator = &tree_on_operator;
  actions->ctx = tree;
  return ((tree->trees != NULL) ? TRUE : FALSE);
}

/*
** Builds the bistro's tree from its tokens: the whole list has to form
** one expression, which is then the only tree left on the builder's
** stack. On failure, the tree stays NULL, and the trees still waiting
** are destroyed.
**
** Called by: bistro_eval_tree (bistro_tree.c)
*/
t_status	bistro_parse(t_bistro *bistro)
{
  t_tree_builder	tree;
  t_parser_actions	actions;

  BISTRO_ASSERT(bistro != NULL && bistro->ast == NULL);
  if (tree_builder_init(&tree, &actions, bistro) == FALSE)
    error_set(&bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  else if (parser_parse(bistro, &actions, SOURCE_LIST) == STATUS_OK)
    bistro->ast = tree_pop(&tree);
  while (tree.count > 0)
    parser_delete(tree_pop(&tree), bistro->tokens.pool);
  xfree(tree.trees);
  return (bistro->error.status);
}

/*
** The tokens belong to the list: only the nodes are freed.
**
** Called by: bistro_parse, tree_on_operator
*/
void		parser_delete(t_binary_tree *tree, t_pool *pool)
{
  binary_tree_delete(tree, NULL, pool);
}

/*
** One step of the prefix print: a number when it is met; for an
** operator, "(op " before its children, a space between them (if it
** has a left child) and ")" after them.
**
** Called by: parser_print (as a callback)
*/
static void	parser_print_node(const t_binary_tree *node, int step,
				  void *fd)
{
  const t_token	*token;
  const char	*between;
  int		out;

  token = node->data;
  out = *(int *)fd;
  between = (node->left != NULL) ? " " : "";
  if (token->type == TOKEN_NUMBER && step == 0)
    lexer_token_write(token, out);
  else if (token->type != TOKEN_NUMBER && step == 0)
    {
      my_putchar_fd(out, '(');
      lexer_token_write(token, out);
      my_putchar_fd(out, ' ');
    }
  else if (token->type != TOKEN_NUMBER)
    my_putstr_fd(out, (step == 2) ? ")" : between);
}
/*
** Prints the tree in prefix notation on fd, without recursion:
** 2+3*-4 gives (+ 2 (* 3 (- 4))).
**
** Called by: bistro_print_tree_stats (bistro_stat.c)
*/
void		parser_print(const t_binary_tree *tree, int fd)
{
  binary_tree_visit(tree, &parser_print_node, &fd);
}
