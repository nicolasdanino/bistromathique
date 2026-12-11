/*
** error.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_ERROR_H_
# define	BISTRO_ERROR_H_

# include	"status.h"
# include	"lib.h"

/*
** An error with its context: its kind (the status), and the place in the
** expression where it was found. It is a plain value, never allocated:
** it is filled through its address. Only the first error counts: the
** following ones are only its consequences, and error_set ignores them.
**
** status     : the kind of error
** pos        : the byte at fault (from 0), or BISTRO_NO_POS
** found_char : the character there ('\0': the end of the expression)
*/
# define	BISTRO_NO_POS	((size_t)-1)

typedef struct	s_error
{
  t_status	status;
  size_t	pos;
  char		found_char;
}		t_error;

void		error_init(t_error *error);
void		error_set(t_error *error, t_status status, size_t pos,
			  char found);

/*
** In debug mode (make DEBUG=1), writes a diagnostic on the error output:
** "[debug] syntax error, character 7: ')'". Otherwise it does nothing:
** the output stays the one the subject requires.
*/
void		error_print_debug(const t_error *error, size_t len);

#endif		/* !BISTRO_ERROR_H_ */
