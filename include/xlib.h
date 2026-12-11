/*
** xlib.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_XLIB_H_
# define	BISTRO_XLIB_H_

# include	<sys/types.h>

/*
** Taken from the Xlib of Zappy (2011), with one deep difference: these
** functions never exit the program. They report the error (NULL or -1),
** and main stays the only exit point.
** xwrite writes everything, even if write only writes part of it; xread
** reads up to count bytes or up to the end; xfree ignores a NULL
** pointer.
*/
ssize_t		xwrite(int fd, const void *buf, size_t count);
ssize_t		xread(int fd, void *buf, size_t count);
void		*xmalloc(size_t size);
void		*xmalloc_array(size_t count, size_t size);
void		*xgrow(void *items, size_t count, size_t *capacity,
		       size_t size);
void		xfree(void *ptr);

/*
** Only in test builds (-DBISTRO_TEST): make the n-th allocation fail,
** count the calls to xmalloc, and the allocations not yet freed.
*/
# ifdef		BISTRO_TEST
void		xtest_fail_at(size_t n);
size_t		xtest_calls(void);
size_t		xtest_live(void);
# endif

#endif		/* !BISTRO_XLIB_H_ */
