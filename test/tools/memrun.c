/*
** memrun: runs a program with its standard input read from a file, and
** writes its peak memory (in KB) and its exit status on the standard
** error, for test/bench.py. A test tool, not part of the calculator.
**
** Why not from Python itself: Linux counts in the peak memory of a
** process the copy of its parent made before exec (fork), so a program
** started by the Python interpreter "uses" at least as much memory as
** the interpreter. This launcher weighs well under a megabyte.
**
** usage: memrun INPUT PROGRAM [ARGUMENTS...]
*/
#ifndef _DEFAULT_SOURCE
# define _DEFAULT_SOURCE
#endif
#include <fcntl.h>
#include <stdio.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

int		main(int argc, char **argv)
{
  struct rusage	usage;
  pid_t		pid;
  int		status;

  if (argc < 3)
    return (2);
  pid = fork();
  if (pid == 0)
    {
      dup2(open(argv[1], O_RDONLY), 0);
      dup2(open("/dev/null", O_WRONLY), 2);
      execv(argv[2], argv + 2);
      _exit(127);
    }
  if (pid < 0 || wait4(pid, &status, 0, &usage) < 0)
    return (2);
  fprintf(stderr, "%ld %d\n", usage.ru_maxrss,
	  WIFSIGNALED(status) ? -WTERMSIG(status) : WEXITSTATUS(status));
  return (0);
}
