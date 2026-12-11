/*
** bistro_run.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sun Sep 27 22:00:00 2026 Nicolas Danino
** Last update Sun Sep 27 22:00:00 2026 Nicolas Danino
*/

#include <unistd.h>
#include "bistro.h"
#include "subject.h"
#include "status.h"
#include "xlib.h"
#include "debug.h"

/*
** The length of the expression, from its argument: a decimal number
** (my_str_is_decimal), converted by an atoi (my_atoi_size) that refuses
** an overflow, and not zero.
**
** Called by: bistro_get_expr
*/
static t_status	parse_expr_len(const char *arg, size_t *expr_len)
{
  t_status	status;

  BISTRO_ASSERT(arg != NULL && expr_len != NULL);
  status = STATUS_OK;
  if (my_str_is_decimal(arg) == FALSE
      || my_atoi_size(arg, expr_len) == FALSE || *expr_len == 0)
    status = STATUS_ERR_EXPR_LEN;
  return (status);
}
/*
** Reserves the bistro's buffer: expr_len characters and the final '\0'.
** The largest size_t is refused: expr_len + 1 would wrap around to 0,
** malloc(0) would succeed, and the reading would write past the buffer.
**
** Called by: bistro_get_expr
*/
static t_status	bistro_reserve_input_buf(t_bistro *bistro, size_t expr_len)
{
  t_status	status;

  BISTRO_ASSERT(bistro != NULL && bistro->input == NULL);
  bistro->input = (expr_len < MY_LARGEST_SIZE) ? xmalloc(expr_len + 1) : NULL;
  status = (bistro->input == NULL) ? STATUS_ERR_ALLOC : STATUS_OK;
  return (status);
}
/*
** Reads exactly expr_len characters from the standard input into the buffer
** of bistro_reserve_input_buf, which becomes the bistro's expression. Fewer
** characters is an error; more are left unread (the subject reads size
** only).
**
** Called by: bistro_get_expr
*/
static t_status	bistro_read(t_bistro *bistro, size_t expr_len)
{
  t_status	status;

  BISTRO_ASSERT(bistro != NULL && bistro->input != NULL);
  status = STATUS_OK;
  if (xread(STDIN_FILENO, bistro->input, expr_len) != (ssize_t)expr_len)
    status = STATUS_ERR_READ;
  if (status == STATUS_OK)
    {
      bistro->input[expr_len] = '\0';
      bistro->expr.str = bistro->input;
      bistro->expr.len = expr_len;
    }
  return (status);
}
/*
** The subject's get_expr: the size given as an argument, the buffer, and
** the reading of exactly that many characters.
**
** Called by: bistro_run
*/
t_status	bistro_get_expr(t_bistro *bistro, const char *size_arg)
{
  t_status	status;
  size_t	expr_len;

  expr_len = 0;
  status = parse_expr_len(size_arg, &expr_len);
  if (status == STATUS_OK)
    status = bistro_reserve_input_buf(bistro, expr_len);
  if (status == STATUS_OK)
    status = bistro_read(bistro, expr_len);
  return (status);
}

/*
** Everything the calculator does, in the order of the subject's main.c:
** the arguments (laid out as the chosen subject wants, see subject.h),
** the base and the operators (the subject's check_base and check_ops),
** the expression (its get_expr), the computation (its eval_expr). Each
** step only runs if the previous ones succeeded; the first error is the
** outcome.
**
** Called by: main (main.c)
*/
t_status	bistro_run(t_bistro *bistro, int argc, char **argv)
{
  t_args	args;
  t_status	status;

  status = subject_parse_args(&args, argc, argv);
  if (status == STATUS_OK)
    status = syntax_init(&bistro->syntax, args.base, args.ops);
  if (status == STATUS_OK)
    status = bistro_get_expr(bistro, args.expr_len);
  if (status == STATUS_OK)
    status = bistro_eval(bistro);
  return (status);
}
