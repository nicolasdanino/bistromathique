/*
** bistro.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_H_
# define	BISTRO_H_

# include	"syntax.h"
# include	"error.h"
# include	"pool.h"
# include	"recycler.h"
# include	"counter.h"
# include	"list.h"
# include	"binary_tree.h"
# include	"token.h"
# include	"big_integer.h"

/*
** All the memory of the calculator.
** pool     : the tokens, their list nodes and the tree nodes, freed
**            together (make POOL=0 to allocate them one by one).
** recycler : the big numbers no longer in use, kept with their digit
**            arrays to be used again (make RECYCLE=0 to free them).
** token_counter, node_counter, big_integer_counter : one counter per kind of
**            object (created, reused, released, live, peak), in debug
**            mode and in the tests only (see counter.h). After a
**            computation, no number may still be live: otherwise, a leak.
*/
typedef struct	s_memory
{
  t_pool	pool;
  t_recycler	recycler;
# if BISTRO_COUNTERS_ENABLED == 1
  t_counter	token_counter;
  t_counter	node_counter;
  t_counter	big_integer_counter;
# endif
}		t_memory;

/*
** The three ways to evaluate, all compiled in; make EVAL=stream (the
** default: the best measured), EVAL=rpn or EVAL=tree only chooses the
** one bistro_init sets (without any EVAL define, BISTRO_MODE_TREE). A test can
** switch bistro->eval_mode before bistro_eval.
** BISTRO_MODE_TREE  : the tokens, then a tree, then its evaluation
** BISTRO_MODE_RPN   : the tokens, reordered in Reverse Polish Notation by
**              moving their list nodes, then a stack evaluation
** BISTRO_MODE_STREAM: no tokens kept: the lexer on demand, a first pass that
**              only checks the syntax, a second one that computes
*/
typedef enum	e_eval_mode
{
  BISTRO_MODE_TREE,
  BISTRO_MODE_RPN,
  BISTRO_MODE_STREAM
}		t_eval_mode;

# if defined(BISTRO_EVAL_RPN)
#  define	BISTRO_DEFAULT_EVAL_MODE	BISTRO_MODE_RPN
# elif defined(BISTRO_EVAL_STREAM)
#  define	BISTRO_DEFAULT_EVAL_MODE	BISTRO_MODE_STREAM
# else
#  define	BISTRO_DEFAULT_EVAL_MODE	BISTRO_MODE_TREE
# endif

/*
** The central object of the calculator, like t_zappy in Zappy. It
** carries everything, from the expression read to the result:
**
**   input, expr --bistro_lex--> tokens --bistro_parse--> ast
**               --bistro_eval--> result          (EVAL=tree, see above)
**
** syntax    : the base and the operators, with their tables
** notation  : how the numbers of the base are written (see big_integer.h),
**             made from the syntax by bistro_eval; the numbers keep none
**             of it but their limb base
** input     : the buffer the standard input is read into, owned and
**             freed by the bistro (NULL when a test gives the expression
**             directly)
** expr      : the expression to compute and its length (in the program,
**             it points into input)
** eval_mode : which of the three evaluations to use (t_eval_mode)
** tokens    : the doubly linked list of tokens, made by the lexer
** ast       : the abstract syntax tree, made by the parser (EVAL=tree)
** rpn       : the doubly linked list of the tokens in Reverse Polish
**             Notation (EVAL=rpn): the same nodes, moved from tokens,
**             where only the parentheses remain
** result    : the result written in the base
** error     : the first error met, and where
** memory    : the memory reserves
**
** The generic libraries (list, tree, big numbers, pool) never receive
** it: only the part they need.
*/
typedef struct	s_bistro
{
  t_syntax	syntax;
  t_notation	notation;
  char		*input;
  t_text	expr;
  t_eval_mode	eval_mode;
  t_list	tokens;
  t_binary_tree	*ast;
  t_list	rpn;
  char		*result;
  t_error	error;
  t_memory	memory;
}		t_bistro;

/*
** Life cycle (bistro.c). bistro_reset frees what a computation produced
** (tokens, tree, result, pool, recycled numbers) and keeps the syntax
** and the text; bistro_destroy frees everything.
*/
void		bistro_init(t_bistro *bistro);
void		bistro_reset(t_bistro *bistro);
void		bistro_destroy(t_bistro *bistro);
t_pool		*bistro_pool(t_bistro *bistro);

/*
** In debug mode (make DEBUG=1), writes on fd the tokens and the tree
** (up to BISTRO_STAT_MAX_TOKENS tokens), the counters, the pool and the
** leak check (bistro_stat.c). Otherwise, does nothing.
*/
typedef enum	e_bistro_stat
{
  BISTRO_STAT_MAX_TOKENS = 64
}		t_bistro_stat;

void		bistro_print_stats(const t_bistro *bistro, int fd);

/*
** The steps. Each returns the status, and records the first error in
** bistro->error.
** bistro_lex   (lexer.c)       : text -> tokens
** bistro_parse (parser_tree.c) : tokens -> tree (EVAL=tree)
** bistro_eval  (bistro_eval.c) : all the steps of bistro->eval_mode, up to
**                                the result
*/
t_status	bistro_lex(t_bistro *bistro);
t_bool		lexer_next_token(t_bistro *bistro, size_t *pos, t_token *token);
t_status	bistro_parse(t_bistro *bistro);
t_status	bistro_eval(t_bistro *bistro);
t_status	bistro_get_expr(t_bistro *bistro, const char *size_arg);
t_status	bistro_run(t_bistro *bistro, int argc, char **argv);

#endif		/* !BISTRO_H_ */
