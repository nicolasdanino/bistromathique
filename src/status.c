/*
** status.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Mon Sep 28 10:00:00 2026 Nicolas Danino
** Last update Mon Sep 28 10:00:00 2026 Nicolas Danino
*/

#include <unistd.h>
#include "status.h"
#include "lib.h"
#include "debug.h"

/*
** The table of statuses: for each one, its message, the output it goes
** to and the exit code. There is one table per subject (see subject.h);
** the last line is the sentinel: STATUS_OK has no message (NULL).
** The subject says nothing about division by zero: it is a syntax
** error in all three, like the Poirier projects do.
** "syntax error" has no newline: it takes the place of the result,
** which the subjects print with no newline either (3+6 prints "9").
*/
#if defined(SUBJECT_2017)

/*
** 2017: every error on the error output, with the code 84. The
** subject's two macros: SYNTAX_ERROR_MSG "syntax error" for anything
** wrong in the arguments or the expression (its moulinette expects it
** for a bad base or bad operators), ERROR_MSG "error" when memory or
** the input fails. ./calc -h prints the usage of the subject.
*/
# define STATUS_2017_USAGE	"USAGE\n./calc base operators size_read\n\n"\
  "DESCRIPTION\n- base: all the symbols of the base\n"\
  "- operators: the symbols for the parentheses and the 5 operators\n"\
  "- size_read: number of characters to be read\n"

static const t_status_info	g_statuses[] =
{
  {STATUS_HELP, STATUS_2017_USAGE, STDOUT_FILENO, 0},
  {STATUS_ERR_USAGE, STATUS_2017_USAGE, STDERR_FILENO, 84},
  {STATUS_ERR_BASE, "syntax error", STDERR_FILENO, 84},
  {STATUS_ERR_EXPR_LEN, "syntax error", STDERR_FILENO, 84},
  {STATUS_ERR_ALLOC, "error", STDERR_FILENO, 84},
  {STATUS_ERR_READ, "error", STDERR_FILENO, 84},
  {STATUS_ERR_WRITE, "error", STDERR_FILENO, 84},
  {STATUS_ERR_OPS, "syntax error", STDERR_FILENO, 84},
  {STATUS_ERR_SYNTAX, "syntax error", STDERR_FILENO, 84},
  {STATUS_ERR_DIVISION_BY_ZERO, "syntax error", STDERR_FILENO, 84},
  {STATUS_OK, NULL, STDOUT_FILENO, 0}
};

#else

/*
** 2012-2013 (and 42, which gives no message of its own): faithful to
** the subject's main.c. The argument messages and their exit codes (1
** to 5) are the subject's, everything goes to the standard output, and
** an invalid expression prints "syntax error" with the exit code 0.
** The argument errors, printed by main itself before any computation,
** end with a newline. In 42, the usage goes to the error output: the
** subject shows "echo | ./calc" printing nothing. A result that cannot
** be written is not in the subject: it gets the next exit code, 6, and
** its message goes to the error output, since the standard output is
** the one that just failed.
*/
# ifdef SUBJECT_42
#  define STATUS_USAGE_MSG	"Usage : ./calc base input_size\n"
#  define STATUS_USAGE_FD	STDERR_FILENO
# else
#  define STATUS_USAGE_MSG	"Usage : ./calc base ops\"()+-*/%\" exp_len\n"
#  define STATUS_USAGE_FD	STDOUT_FILENO
# endif

static const t_status_info	g_statuses[] =
{
  {STATUS_ERR_USAGE, STATUS_USAGE_MSG, STATUS_USAGE_FD, 1},
  {STATUS_ERR_BASE, "Bad base\n", STDOUT_FILENO, 1},
  {STATUS_ERR_EXPR_LEN, "Bad expr len\n", STDOUT_FILENO, 2},
  {STATUS_ERR_ALLOC, "could not alloc\n", STDOUT_FILENO, 3},
  {STATUS_ERR_READ, "could not read\n", STDOUT_FILENO, 4},
  {STATUS_ERR_WRITE, "could not write\n", STDERR_FILENO, 6},
  {STATUS_ERR_OPS, "Bad ops\n", STDOUT_FILENO, 5},
  {STATUS_ERR_SYNTAX, "syntax error", STDOUT_FILENO, 0},
  {STATUS_ERR_DIVISION_BY_ZERO, "syntax error", STDOUT_FILENO, 0},
  {STATUS_OK, NULL, STDOUT_FILENO, 0}
};

#endif

/*
** The line of the status in the table. The search stops on the last line,
** the one of STATUS_OK: a status missing from the table would come out as
** a success, with no message and the exit code 0, so it stops the program
** in debug mode instead.
**
** Called by: status_exit_code, status_message, status_print
*/
static const t_status_info	*status_info(t_status status)
{
  size_t	i;

  i = 0;
  while (g_statuses[i].status != status && g_statuses[i].status != STATUS_OK)
    ++i;
  BISTRO_ASSERT(g_statuses[i].status == status);
  return (&g_statuses[i]);
}

/*
** Writes the message of the status, if it has one: STATUS_OK has none
** (NULL), so nothing is written, not even an empty write.
**
** Called by: print_outcome (main.c)
*/
void				status_print(t_status status)
{
  const t_status_info	*info;

  info = status_info(status);
  if (info->message != NULL)
    my_putstr_fd(info->fd, info->message);
}

/*
** Called by: main (main.c)
*/
int				status_exit_code(t_status status)
{
  int		code;

  code = status_info(status)->exit_code;
  return (code);
}

/*
** Called by: eval_expr (eval_expr.c)
*/
const char			*status_message(t_status status)
{
  const char			*message;

  message = status_info(status)->message;
  return (message);
}
