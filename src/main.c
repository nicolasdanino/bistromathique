/*
** main.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <stdlib.h>
#include <unistd.h>
#include "status.h"
#include "bistro.h"
#include "subject.h"
#include "xlib.h"
#include "debug.h"

/*
** usage: ./calc base operators size_read
** Reads size_read characters on the standard input, computes them and
** prints the result in the base. Each error is reported through the
** table in status.c (message, output, exit code).
*/




/*
** Prints the result, or the message of the first error. A result that
** cannot be written (a full disk, a closed output) is an error too: the
** outcome becomes STATUS_ERR_WRITE, so that the exit code says it.
**
** Called by: main
*/
static t_status	print_outcome(const t_bistro *bistro, t_status status)
{
  BISTRO_ASSERT(bistro != NULL);
  if (status == STATUS_OK && my_putstr(bistro->result) == FALSE)
    status = STATUS_ERR_WRITE;
  if (status != STATUS_OK)
    status_print(status);
  return (status);
}

/*
** In debug mode, once an expression has been read and computed: the
** error diagnostic and the statistics, on the error output.
**
** Called by: main
*/
static void	print_debug(const t_bistro *bistro)
{
  BISTRO_ASSERT(bistro != NULL);
  if (bistro->expr.str != NULL)
    {
      error_print_debug(&bistro->error, bistro->expr.len);
      bistro_print_stats(bistro, STDERR_FILENO);
    }
}

/*
** The process around the calculator: the context, the work itself
** (bistro_run), then what is printed and the exit code.
**
** Called by: the C runtime (the program starts here)
*/
int		main(int argc, char **argv)
{
  t_bistro	bistro;
  t_status	status;
  int		code;

  bistro_init(&bistro);
  status = bistro_run(&bistro, argc, argv);
  print_debug(&bistro);
  status = print_outcome(&bistro, status);
  code = status_exit_code(status);
  bistro_destroy(&bistro);
  return (code);
}
