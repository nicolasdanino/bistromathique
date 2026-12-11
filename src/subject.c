/*
** subject.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <stddef.h>
#include "subject.h"
#include "debug.h"

/*
** Sets the three arguments, and says that they are all there.
**
** Called by: subject_parse_args
*/
static t_status	subject_set(t_args *args, const char *base, const char *ops,
			    const char *expr_len)
{
  args->base = base;
  args->ops = ops;
  args->expr_len = expr_len;
  return (STATUS_OK);
}

/*
** Where the arguments are, for the subject the program was compiled for
** (see subject.h), one case per way of calling it:
**   ./calc base operators size   the 2012 and 2017 subjects
**   ./calc base size             the 42 subject (fixed operators)
**   ./calc -h                    the help of the 2017 subject
** and anything else is a usage error.
**
** Called by: bistro_run (bistro_run.c)
*/
t_status	subject_parse_args(t_args *args, int argc, char **argv)
{
  t_status	status;

  BISTRO_ASSERT(args != NULL && argv != NULL);
  if (SUBJECT_ARGS_42 == 0 && argc == 4)
    status = subject_set(args, argv[1], argv[2], argv[3]);
  else if (SUBJECT_ARGS_42 == 1 && argc == 3)
    status = subject_set(args, argv[1], SUBJECT_42_OPS, argv[2]);
  else if (SUBJECT_HAS_HELP == 1 && argc == 2
	   && my_strcmp(argv[1], "-h") == 0)
    status = STATUS_HELP;
  else
    status = STATUS_ERR_USAGE;
  return (status);
}
