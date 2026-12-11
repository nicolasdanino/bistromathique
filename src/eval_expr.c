/*
** eval_expr.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sun Sep 27 22:00:00 2026 Nicolas Danino
** Last update Sun Sep 27 22:00:00 2026 Nicolas Danino
*/

#include "bistromathique.h"
#include "bistro.h"
#include "status.h"
#include "xlib.h"
#include "lib.h"

/*
** A copy of str, allocated.
**
** Called by: eval_expr
*/
static char	*eval_expr_copy(const char *str)
{
  char		*copy;
  size_t	i;

  copy = xmalloc(my_strlen(str) + 1);
  i = 0;
  while (copy != NULL && str[i] != '\0')
    {
      copy[i] = str[i];
      ++i;
    }
  if (copy != NULL)
    copy[i] = '\0';
  return (copy);
}

/*
** The subject's function, with its exact signature: the result of expr
** (size characters), written with the symbols of base and ops, in a new
** string that the caller owns. An error gives the message the compiled
** subject has for it (an invalid expression: "syntax error"; a bad base:
** "Bad base"): the subject's main prints whatever eval_expr returns. NULL
** only if even that copy cannot be allocated. Our own main does not use it:
** it goes through bistro_run, which also chooses the exit code.
**
** Called by: the tests only
*/
char		*eval_expr(char *base, char *ops, char *expr, unsigned int size)
{
  t_bistro	bistro;
  t_status	status;
  char		*result;

  bistro_init(&bistro);
  status = syntax_init(&bistro.syntax, base, ops);
  bistro.expr.str = expr;
  bistro.expr.len = size;
  if (status == STATUS_OK)
    status = bistro_eval(&bistro);
  result = bistro.result;
  bistro.result = NULL;
  if (status != STATUS_OK)
    {
      xfree(result);
      result = eval_expr_copy(status_message(status));
    }
  bistro_destroy(&bistro);
  return (result);
}
