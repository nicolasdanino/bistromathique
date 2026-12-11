/*
** lib_str.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include <stdlib.h>
#include "lib.h"
#include "xlib.h"
#include "debug.h"

/*
** memset: the n bytes from s set to c (converted to an unsigned char);
** returns s. The subject only allows malloc, free, read and write, and
** make builds with -fno-tree-loop-distribute-patterns, which keeps the
** compiler from turning this very loop back into a call to memset.
**
** Called by: syntax_init (syntax.c), syntax_verify (syntax.c)
*/
void		*my_memset(void *s, int c, size_t n)
{
  unsigned char	*bytes;
  size_t	i;

  bytes = s;
  i = 0;
  while (i < n)
    {
      bytes[i] = (unsigned char)c;
      ++i;
    }
  return (s);
}

/*
** Called by: big_integer_notation_init (big_integer.c),
**            counter_print_name (counter.c), eval_expr_copy (eval_expr.c),
**            my_putstr_fd (lib_output.c), syntax_init (syntax.c),
**            syntax_verify (syntax.c)
*/
size_t		my_strlen(const char *str)
{
  size_t	i;

  i = 0;
  while (str != NULL && str[i] != '\0')
    ++i;
  return (i);
}

/*
** Called by: my_str_is_decimal
*/
t_bool		my_isdigit(int c)
{
  t_bool	ok;

  ok = (c >= '0' && c <= '9') ? TRUE : FALSE;
  return (ok);
}

/*
** Compares two strings like strcmp: 0 if they are equal, otherwise the
** difference of the first two characters that differ, read as unsigned
** char. The libC's strcmp is not allowed by the subjects.
**
** Called by: subject_parse_args (subject.c)
*/
int		my_strcmp(const char *s1, const char *s2)
{
  size_t	i;
  int		diff;

  i = 0;
  while (s1[i] != '\0' && s1[i] == s2[i])
    ++i;
  diff = (unsigned char)s1[i] - (unsigned char)s2[i];
  return (diff);
}

/*
** TRUE if str is a decimal number, as the size_read argument must be: at
** least one character, and only the digits 0 to 9 (no sign, no space).
**
** Called by: my_atoi_size (lib_math.c), parse_expr_len (bistro_run.c)
*/
t_bool		my_str_is_decimal(const char *str)
{
  size_t	i;

  BISTRO_ASSERT(str != NULL);
  i = 0;
  while (str[i] != '\0' && my_isdigit((unsigned char)str[i]) == TRUE)
    ++i;
  return ((i > 0 && str[i] == '\0') ? TRUE : FALSE);
}

