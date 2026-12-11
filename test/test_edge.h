/*
** test_edge.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#ifndef		TEST_EDGE_H_
# define	TEST_EDGE_H_

/*
** A table of expressions, each with its syntax and exactly what ./calc
** must print: the result, or the message of its error. The table ends
** with a NULL expression. Used by tests_edge.c.
*/
typedef struct	s_edge
{
  const char	*expr;
  const char	*base;
  const char	*ops;
  const char	*expected;
}		t_edge;

int		edges_ok(const t_edge *edges);

#endif		/* !TEST_EDGE_H_ */
