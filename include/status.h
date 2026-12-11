/*
** status.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_STATUS_H_
# define	BISTRO_STATUS_H_

/*
** The result of a step. One success, STATUS_OK, so that the steps chain
** with the same test; STATUS_HELP, the -h of the 2017 subject, which is
** not an error either; and one STATUS_ERR_ per failure, whose name says
** what failed, and so where. The message of each error, the output it
** is written to and the exit code are in the table in status.c: it is
** the only place to change the way an error is reported.
*/
typedef enum	e_status
{
  STATUS_OK,
  STATUS_HELP,
  STATUS_ERR_USAGE,
  STATUS_ERR_BASE,
  STATUS_ERR_OPS,
  STATUS_ERR_EXPR_LEN,
  STATUS_ERR_ALLOC,
  STATUS_ERR_READ,
  STATUS_ERR_WRITE,
  STATUS_ERR_SYNTAX,
  STATUS_ERR_DIVISION_BY_ZERO
}		t_status;

typedef struct	s_status_info
{
  t_status	status;
  const char	*message;
  int		fd;
  int		exit_code;
}		t_status_info;

void		status_print(t_status status);
int		status_exit_code(t_status status);
const char	*status_message(t_status status);

#endif		/* !BISTRO_STATUS_H_ */
