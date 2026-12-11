/*
** lib_output.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include <unistd.h>
#include "lib.h"
#include "xlib.h"

/*
** Every output goes through the same path:
** my_putchar / my_putstr / my_puterr -> ..._fd -> xwrite -> write.
**
** Called by: error_print_debug (error.c), lexer_token_print (token.c),
**            parser_print_node (parser_tree.c),
**            parser_print_token (parser_rpn.c)
*/
void		my_putchar_fd(int fd, char c)
{
  xwrite(fd, &c, 1);
}

/*
** Called by: bistro_print_expr_stats (bistro_stat.c),
**            bistro_print_leak_stats (bistro_stat.c),
**            bistro_print_pool_stats (bistro_stat.c),
**            bistro_print_rpn_stats (bistro_stat.c),
**            bistro_print_token_stats (bistro_stat.c),
**            bistro_print_tree_stats (bistro_stat.c),
**            counter_print (counter.c), counter_print_name (counter.c),
**            my_puterr, my_putstr, parser_print_node (parser_tree.c),
**            status_print (status.c)
*/
t_bool		my_putstr_fd(int fd, const char *str)
{
  t_bool	written;

  written = (xwrite(fd, str, my_strlen(str)) != -1) ? TRUE : FALSE;
  return (written);
}

/*
** Called by: print_outcome (main.c)
*/
t_bool		my_putstr(const char *str)
{
  t_bool	written;

  written = my_putstr_fd(STDOUT_FILENO, str);
  return (written);
}

/*
** Called by: error_print_debug (error.c)
*/
void		my_puterr(const char *str)
{
  my_putstr_fd(STDERR_FILENO, str);
}

/*
** Writes n in decimal on fd, in a single write. A byte holds less than
** 3 decimal digits (2^8 = 256 < 10^3), so sizeof(size_t) * 3 characters
** hold any size_t (20 digits for the largest on 64 bits).
**
** Called by: bistro_print_leak_stats (bistro_stat.c),
**            bistro_print_pool_stats (bistro_stat.c),
**            bistro_print_rpn_stats (bistro_stat.c),
**            bistro_print_token_stats (bistro_stat.c),
**            counter_print (counter.c), error_print_debug (error.c)
*/
void		my_putsize_fd(int fd, size_t n)
{
  char		buf[sizeof(size_t) * 3];
  size_t	i;

  i = sizeof(buf) - 1;
  buf[i] = (char)('0' + n % 10);
  while (n >= 10)
    {
      n = n / 10;
      --i;
      buf[i] = (char)('0' + n % 10);
    }
  xwrite(fd, buf + i, sizeof(buf) - i);
}
