/*
** error.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include <stdlib.h>
#include <unistd.h>
#include "status.h"
#include "lib.h"
#include "xlib.h"
#include "error.h"
#include "debug.h"

/*
** Called by: bistro_computation_init (bistro.c)
*/
void		error_init(t_error *error)
{
  BISTRO_ASSERT(error != NULL);
  error->status = STATUS_OK;
  error->pos = BISTRO_NO_POS;
  error->found_char = '\0';
}

/*
** Records the error, unless another one was recorded first.
**
** Called by: bistro_eval_apply (bistro_eval.c),
**            bistro_eval_divisor_ok (bistro_eval.c),
**            bistro_eval_node (bistro_tree.c),
**            bistro_eval_unary (bistro_tree.c),
**            bistro_eval_write (bistro_eval.c), bistro_parse (parser_tree.c),
**            check_fail (parser_check.c), eval_stack_init (eval_stack.c),
**            eval_stack_make_room (eval_stack.c),
**            eval_stack_push_big (eval_stack.c), lexer_fail (lexer.c),
**            lexer_next_token (lexer.c), parser_check (parser_check.c),
**            parser_fail (parser.c), parser_parse (parser.c),
**            tree_on_number (parser_tree.c), tree_on_operator (parser_tree.c)
*/
void		error_set(t_error *error, t_status status, size_t pos,
			  char found)
{
  BISTRO_ASSERT(error != NULL && status != STATUS_OK);
  if (error->status == STATUS_OK)
    {
      error->status = status;
      error->pos = pos;
      error->found_char = found;
    }
}

#ifdef	BISTRO_DEBUG
/*
** The kind of error, in plain words (the subject's message is always
** "syntax error", even for a division by zero).
**
** Called by: error_print_debug
*/
static const char	*error_name(t_status status)
{
  const char		*name;

  name = "syntax error";
  if (status == STATUS_ERR_DIVISION_BY_ZERO)
    name = "division by zero";
  else if (status == STATUS_ERR_ALLOC)
    name = "out of memory";
  return (name);
}

/*
** The diagnostic of the error, for an expression of len characters: its
** position and the character found there, a NUL byte inside the text, or
** the end of the expression.
**
** Called by: print_debug (main.c)
*/
void		error_print_debug(const t_error *error, size_t len)
{
  if (error->status != STATUS_OK)
    {
      my_puterr("[debug] ");
      my_puterr(error_name(error->status));
      if (error->pos != BISTRO_NO_POS && error->pos >= len)
	my_puterr(", at the end of the expression");
      else if (error->pos != BISTRO_NO_POS)
	{
	  my_puterr(", character ");
	  my_putsize_fd(STDERR_FILENO, error->pos + 1);
	  if (error->found_char == '\0')
	    my_puterr(": a NUL byte");
	  else
	    {
	      my_puterr(": '");
	      my_putchar_fd(STDERR_FILENO, error->found_char);
	      my_puterr("'");
	    }
	}
      my_puterr("\n");
    }
}
#else
/*
** Called by: print_debug (main.c)
*/
void		error_print_debug(const t_error *error, size_t len)
{
  (void)error;
  (void)len;
}
#endif
