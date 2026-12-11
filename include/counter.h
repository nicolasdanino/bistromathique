/*
** counter.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sun Sep 27 19:00:00 2026 Nicolas Danino
** Last update Sun Sep 27 19:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_COUNTER_H_
# define	BISTRO_COUNTER_H_

# include	<stddef.h>

/*
** A counter for one kind of object, like the number field of t_object in
** Module_Spy (2012):
** created  : objects allocated
** reused   : objects taken back from a recycler
** released : objects given back (freed, or stored in a recycler)
** live     : objects in use right now: created + reused - released
** peak     : the largest number of objects in use at the same time
** Once everything is given back, live must be 0: otherwise, a leak.
** In the statistics (counter_print), the name is followed by spaces up
** to COUNTER_NAME_WIDTH characters, the width of the first column of
** every "[stat]" line.
*/
# define	COUNTER_NAME_WIDTH	9

typedef struct	s_counter
{
  const char	*name;
  size_t	created;
  size_t	reused;
  size_t	released;
  size_t	live;
  size_t	peak;
}		t_counter;

/*
** The counters only serve the debug mode (the leak check, the
** statistics) and the tests (the memory properties): the program itself
** never reads them. Anywhere else, like BISTRO_ASSERT, they cost nothing:
** the calls vanish, their arguments are not even evaluated, and
** counter.c compiles to nothing.
*/
# if defined(BISTRO_DEBUG) || defined(BISTRO_TEST)
#  define	BISTRO_COUNTERS_ENABLED	1
void		counter_init(t_counter *counter, const char *name);
void		counter_create(t_counter *counter, size_t count);
void		counter_reuse(t_counter *counter);
void		counter_release(t_counter *counter, size_t count);
void		counter_print(const t_counter *counter, int fd);
#  define	COUNTER_INIT(counter, name)	counter_init(counter, name)
#  define	COUNTER_CREATE(counter, count)	counter_create(counter, count)
#  define	COUNTER_REUSE(counter)		counter_reuse(counter)
#  define	COUNTER_RELEASE(counter, count)	counter_release(counter, count)
# else
#  define	BISTRO_COUNTERS_ENABLED	0
#  define	COUNTER_INIT(counter, name)	((void)0)
#  define	COUNTER_CREATE(counter, count)	((void)0)
#  define	COUNTER_REUSE(counter)		((void)0)
#  define	COUNTER_RELEASE(counter, count)	((void)0)
# endif

#endif		/* !BISTRO_COUNTER_H_ */
