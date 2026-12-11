/*
** debug.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sun Sep 27 19:00:00 2026 Nicolas Danino
** Last update Sun Sep 27 19:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_DEBUG_H_
# define	BISTRO_DEBUG_H_

/*
** Naming rule for every module (taken from Module_Spy, 2012):
**   x_new / x_delete   : allocate then initialize / clean then free;
**   x_init / x_destroy : initialize / clean an object whose memory
**                        belongs to someone else (the stack, a field);
**   x_reset            : x_destroy then x_init.
**
** BISTRO_ASSERT checks a contract (a programming error, not a runtime
** error): only in debug mode (make DEBUG=1), because assert is not
** among the functions the subject allows. Otherwise it costs nothing.
*/
# ifdef		BISTRO_DEBUG
#  include	<assert.h>
#  define	BISTRO_ASSERT(condition)	assert(condition)
# else
#  define	BISTRO_ASSERT(condition)	((void)0)
# endif

#endif		/* !BISTRO_DEBUG_H_ */
