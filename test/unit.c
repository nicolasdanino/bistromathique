/*
** unit.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 03:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 03:30:00 2026 Nicolas Danino
*/

#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include "unit.h"

int		g_failed = 0;

/*
** The number of CHECK run by the current test (in its child process).
** With UNIT_CHECKS set, each test reports it on the error output: a
** refactoring of the tests must keep every test's count.
*/
static unsigned long	g_checks;

static void	unit_report_checks(const char *name)
{
  if (getenv("UNIT_CHECKS") != NULL)
    fprintf(stderr, "checks %lu %s\n", g_checks, name);
}

/*
** Each test runs in a child process: a crash does not kill the other
** tests, it is simply reported.
*/
static int	unit_run_one(const t_test *test)
{
  pid_t		pid;
  int		status;
  int		ok;

  fflush(stdout);
  pid = fork();
  if (pid == 0)
    {
      test->f();
      unit_report_checks(test->name);
      exit(g_failed);
    }
  waitpid(pid, &status, 0);
  ok = (WIFEXITED(status) && WEXITSTATUS(status) == 0);
  if (WIFSIGNALED(status))
    printf("  CRASH  %s (signal %d)\n", test->name, WTERMSIG(status));
  else if (ok)
    printf("  ok     %s\n", test->name);
  else
    printf("  FAIL   %s\n", test->name);
  return (ok);
}

int		unit_run(const t_test *tests)
{
  int		i;
  int		passed;
  int		ret;

  i = 0;
  passed = 0;
  while (tests[i].name != NULL)
    {
      passed = passed + unit_run_one(&tests[i]);
      ++i;
    }
  printf("\n%d / %d tests passed\n", passed, i);
  ret = (passed == i ? EXIT_SUCCESS : EXIT_FAILURE);
  return (ret);
}

/*
** CHECK: records a failed condition, and says which one and where.
*/
void		unit_check(int ok, const char *cond, const char *file, int line)
{
  ++g_checks;
  if (ok == 0)
    {
      g_failed = 1;
      fprintf(stderr, "      failed: %s  (%s:%d)\n", cond, file, line);
    }
}

/*
** EXPECT_ABORT, first step: the child process of a death test. Returns 1
** in the child, whose error output is silenced, and 0 in the parent,
** which keeps the child's pid for unit_expect_abort.
*/
static pid_t	g_child;

int		unit_child(void)
{
  fflush(NULL);
  g_child = fork();
  if (g_child == 0)
    dup2(open("/dev/null", O_WRONLY), 2);
  return ((g_child == 0) ? 1 : 0);
}

/*
** The end of the child, if the statement did not abort.
*/
void		unit_child_end(void)
{
  _exit(0);
}

/*
** In the parent: the child must have ended with the signal of abort.
*/
void		unit_expect_abort(const char *stmt, const char *file, int line)
{
  int		status;

  status = 0;
  waitpid(g_child, &status, 0);
  if (!(WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT))
    {
      g_failed = 1;
      fprintf(stderr, "      did not abort: %s  (%s:%d)\n", stmt, file, line);
    }
}
