/*
** unit.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 03:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 03:30:00 2026 Nicolas Danino
*/

#ifndef		UNIT_H_
# define	UNIT_H_

# include	<stdio.h>
# include	<fcntl.h>
# include	<signal.h>
# include	<unistd.h>
# include	<sys/types.h>
# include	<sys/wait.h>

extern int	g_failed;

/*
** Checks a condition; if it is false, prints which one and where
** (unit_check, unit.c).
*/
# define CHECK(cond)	unit_check((cond) ? 1 : 0, #cond, __FILE__, __LINE__)

/*
** A death test: stmt must stop the program with abort (a failed
** BISTRO_ASSERT, in debug mode). It runs in a child process, with its
** error output silenced; the parent checks how the child ended.
*/
# define EXPECT_ABORT(stmt)					\
  if (unit_child() == 1)					\
    {								\
      stmt;							\
      unit_child_end();					\
    }								\
  else								\
    unit_expect_abort(#stmt, __FILE__, __LINE__)

void		unit_check(int ok, const char *cond, const char *file,
			   int line);
int		unit_child(void);
void		unit_child_end(void);
void		unit_expect_abort(const char *stmt, const char *file,
				  int line);

typedef struct	s_test
{
  const char	*name;
  void		(*f)(void);
}		t_test;

int		unit_run(const t_test *tests);

#endif		/* !UNIT_H_ */
