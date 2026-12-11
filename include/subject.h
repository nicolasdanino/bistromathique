/*
** subject.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_SUBJECT_H_
# define	BISTRO_SUBJECT_H_

# include	"status.h"
# include	"lib.h"

/*
** The program follows one of three versions of the subject, chosen at
** compile time:
** - make             : 2012-2013, ./calc base ops size_read, and the
**                      messages and exit codes of the given main.c
**                      (Bad base 1, Bad expr len 2, could not alloc 3,
**                      could not read 4, Bad ops 5, syntax error 0);
** - make SUBJECT=2017: B-CPE-101, the same arguments plus ./calc -h;
**                      every error on the error output with the code 84,
**                      "syntax error", or "error" when memory or the
**                      input fails;
** - make SUBJECT=42  : Starfleet, ./calc base input_size, with the
**                      operators fixed to SUBJECT_42_OPS.
** Only the arguments (subject.c) and the table of statuses (status.c)
** change: the computation is the same.
*/
# define	SUBJECT_42_OPS	"()+-*/%"

# ifdef		SUBJECT_2017
#  define	SUBJECT_HAS_HELP	1
# else
#  define	SUBJECT_HAS_HELP	0
# endif

# ifdef		SUBJECT_42
#  define	SUBJECT_ARGS_42		1
# else
#  define	SUBJECT_ARGS_42		0
# endif

/*
** The three arguments of the program, wherever the subject puts them in
** argv (subject_parse_args, subject.c): main reads them from here, and never
** has to know which subject it was compiled for.
*/
typedef struct	s_args
{
  const char	*base;
  const char	*ops;
  const char	*expr_len;
}		t_args;

t_status	subject_parse_args(t_args *args, int argc, char **argv);

#endif		/* !BISTRO_SUBJECT_H_ */
