/*
** bistromathique.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sun Sep 27 22:00:00 2026 Nicolas Danino
** Last update Sun Sep 27 22:00:00 2026 Nicolas Danino
*/

#ifndef		BISTROMATHIQUE_H_
# define	BISTROMATHIQUE_H_

/*
** The function the 2012 subject declares in its own header, and that its
** main.c calls: my_putstr(eval_expr(av[1], av[2], expr, size)).
*/
char		*eval_expr(char *base, char *ops, char *expr,
			   unsigned int size);

#endif		/* !BISTROMATHIQUE_H_ */
