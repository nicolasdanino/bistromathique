/*
** list.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 14:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 15:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_LIST_H_
# define	BISTRO_LIST_H_

# include	"lib.h"
# include	"pool.h"

/*
** STRUCT
** A doubly linked list, inspired by the List lib of Zappy.
**
** t_list_node : a node, which carries any data.
** t_list      : the header, which knows the first node, the last one
**               and their count. Thanks to last, appending at the end
**               takes a single step, whatever the length.
**
** The header can live on the stack: t_list list; list_init(&list);
**
** With list_init_pool, the nodes come from a pool: list_destroy and
** list_pop_back no longer free them one by one, and list_destroy does not
** free the data either, which is expected to come from the same pool.
** Everything goes away with pool_destroy.
*/
typedef struct		s_list_node
{
  void			*data;
  struct s_list_node	*next;
  struct s_list_node	*prev;
}			t_list_node;

typedef struct		s_list
{
  t_list_node	*first;
  t_list_node	*last;
  size_t	count;
  t_pool	*pool;
}			t_list;

void		list_init(t_list *list);
void		list_init_pool(t_list *list, t_pool *pool);
t_list_node	*list_node_new(t_pool *pool, void *data);
t_bool		list_push_back(t_list *list, void *data);
void		list_move_back(t_list *from, t_list_node *node, t_list *to);
void		list_for_each(const t_list *list,
			     void (*f)(const void *data, void *ctx), void *ctx);
void		list_destroy(t_list *list, void (*f_delete)(void *data));

/*
** A list is also used as a stack: push and pop at the end, in a single
** step thanks to last.
*/
void		*list_back(const t_list *list);
void		*list_pop_back(t_list *list);

#endif		/* !BISTRO_LIST_H_ */
