/*
** bistro_stat.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <unistd.h>
#include "bistro.h"
#include "parser.h"
#include "token.h"

#ifdef	BISTRO_DEBUG
/*
** "[stat] pool     1 block(s), 608 / 608 bytes in the last block"
**
** Called by: bistro_print_stats
*/
static void	bistro_print_pool_stats(const t_pool *pool, int fd)
{
  my_putstr_fd(fd, "[stat] pool     ");
  my_putsize_fd(fd, pool_blocks(pool));
  my_putstr_fd(fd, " block(s), ");
  my_putsize_fd(fd, pool->used);
  my_putstr_fd(fd, " / ");
  my_putsize_fd(fd, pool->size);
  my_putstr_fd(fd, " bytes in the last block\n");
}

/*
** "[debug] tokens   3 + 6", when there are few enough to be read.
**
** Called by: bistro_print_expr_stats
*/
static void	bistro_print_token_stats(const t_list *tokens, int fd)
{
  int		out;

  out = fd;
  my_putstr_fd(fd, "[debug] tokens   ");
  if (tokens->count <= BISTRO_STAT_MAX_TOKENS)
    list_for_each(tokens, &lexer_token_print, &out);
  else
    {
      my_putsize_fd(fd, tokens->count);
      my_putstr_fd(fd, " (too many to print)");
    }
  my_putstr_fd(fd, "\n");
}

/*
** "[debug] tree     (+ 3 6)", for the same small expressions.
**
** Called by: bistro_print_expr_stats
*/
static void	bistro_print_tree_stats(const t_bistro *bistro, int fd)
{
  my_putstr_fd(fd, "[debug] tree     ");
  if (bistro->ast != NULL
      && bistro->tokens.count <= BISTRO_STAT_MAX_TOKENS)
    parser_print(bistro->ast, fd);
  my_putstr_fd(fd, "\n");
}

/*
** After a computation, every number must have been given back.
**
** Called by: bistro_print_stats
*/
static void	bistro_print_leak_stats(const t_counter *numbers, int fd)
{
  my_putstr_fd(fd, "[stat] leaks    ");
  if (numbers->live == 0)
    my_putstr_fd(fd, "none\n");
  else
    {
      my_putsize_fd(fd, numbers->live);
      my_putstr_fd(fd, " number(s) still live\n");
    }
}

/*
** "[debug] rpn      2 3 4 * +": the tokens reordered (EVAL=rpn), for the
** same small expressions.
**
** Called by: bistro_print_expr_stats
*/
static void	bistro_print_rpn_stats(const t_bistro *bistro, int fd)
{
  my_putstr_fd(fd, "[debug] rpn      ");
  if (bistro->rpn.count <= BISTRO_STAT_MAX_TOKENS)
    parser_print_rpn(&bistro->rpn, fd);
  else
    {
      my_putsize_fd(fd, bistro->rpn.count);
      my_putstr_fd(fd, " (too many to print)");
    }
  my_putstr_fd(fd, "\n");
}

/*
** The expression as the mode kept it: the tokens and the tree, the
** tokens in Reverse Polish Notation, or nothing (EVAL=stream keeps no
** tokens).
**
** Called by: bistro_print_stats
*/
static void	bistro_print_expr_stats(const t_bistro *bistro, int fd)
{
  if (bistro->eval_mode == BISTRO_MODE_TREE)
    {
      bistro_print_token_stats(&bistro->tokens, fd);
      bistro_print_tree_stats(bistro, fd);
    }
  else if (bistro->eval_mode == BISTRO_MODE_RPN)
    bistro_print_rpn_stats(bistro, fd);
  else
    my_putstr_fd(fd, "[debug] stream   no tokens kept\n");
}

/*
** Called by: print_debug (main.c)
*/
void		bistro_print_stats(const t_bistro *bistro, int fd)
{
  bistro_print_expr_stats(bistro, fd);
  counter_print(&bistro->memory.token_counter, fd);
  counter_print(&bistro->memory.node_counter, fd);
  counter_print(&bistro->memory.big_integer_counter, fd);
  bistro_print_pool_stats(&bistro->memory.pool, fd);
  bistro_print_leak_stats(&bistro->memory.big_integer_counter, fd);
}
#else
/*
** Called by: print_debug (main.c)
*/
void		bistro_print_stats(const t_bistro *bistro, int fd)
{
  (void)bistro;
  (void)fd;
}
#endif
