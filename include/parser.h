/*
** parser.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_PARSER_H_
# define	BISTRO_PARSER_H_

# include	"binary_tree.h"
# include	"list.h"
# include	"token.h"
# include	"bistro.h"


/*
** The precedence level of an operator, from the loosest to the
** tightest: a unary operator binds tighter than any binary one
** (-2*3 is (-2)*3). LEVEL_NONE: not an operator ('(' for example).
*/
typedef enum	e_level
{
  LEVEL_NONE,
  LEVEL_ADDITIVE,
  LEVEL_MULTIPLICATIVE,
  LEVEL_UNARY
}		t_level;

/*
** The role of an operator: its precedence as a binary operator, and
** whether it can also be used as a unary one (-x, +x). One line per
** operator in the table in parser_rules.c: it is the only place that
** describes
** them.
*/
typedef struct	s_role_info
{
  t_role	role;
  t_level	level;
  t_bool	unary;
}		t_role_info;

t_level		role_level(t_role role);
t_bool		role_is_unary(t_role role);

/*
** The parser reads the tokens for the grammar:
**
**   expr    := term   (additive term)*
**   term    := factor (multiplicative factor)*
**   factor  := unary factor | primary
**   primary := '(' expr ')' | number
**
** without any recursion: one loop and an explicit stack of the waiting
** operators (Dijkstra's shunting-yard). It announces what to do in the
** order of Reverse Polish Notation: 2+3*4 gives 2, 3, 4, *, +.
**
** It is cut in three, so that each part has one trade:
** - a SOURCE gives it the tokens: the list made by the lexer
**   (EVAL=tree and EVAL=rpn), or the lexer on demand (EVAL=stream);
** - the PARSER only keeps the grammar and its operator stack;
** - the ACTIONS (t_parser_actions, the semantic actions of yacc and
**   bison) receive each step: on_number for a number, on_operator for
**   an operator to apply to the last results (one for a TOKEN_UNARY,
**   two otherwise). They build a tree (parser_tree.c), move the list
**   node into the RPN list (parser_rpn.c), or compute (eval_stack.c).
**   The syntax is checked beforehand by a checker of its own
**   (parser_check.c), which needs no actions. item is the
**   token's list node, or NULL with the stream source. An action
**   returns FALSE after recording its error in the bistro.
**
** A run of identical parentheses is a single token ("((((" is worth
** four): it waits on the stack as one '(' whose len counts its levels,
** and a run of ')' closes as many levels as it holds. offset is the
** position, inside the current token, of the parenthesis at fault. The
** first error is recorded in the bistro, with the token where it was
** found (or the end of the expression).
*/
typedef struct	s_parser_actions
{
  t_bool	(*on_number)(void *ctx, t_token *token, void *item);
  t_bool	(*on_operator)(void *ctx, t_token *op, void *item);
  void		*ctx;
}		t_parser_actions;

/*
** Where the tokens come from: the bistro's token list, or the lexer on
** demand, straight from the text.
*/
typedef enum	e_source
{
  SOURCE_LIST,
  SOURCE_STREAM
}		t_source;

/*
** A waiting operator or '(': a copy of its token (the stream source
** reuses its token for the next one) and its list node.
*/
typedef struct	s_stacked_operator
{
  t_token	token;
  void		*item;
}		t_stacked_operator;

/*
** next: the next list node (list source); pos: the next character
** (stream source); token and item: the current token; ended: no token
** left.
*/
typedef struct		s_parser
{
  t_bistro		*bistro;
  const t_parser_actions		*actions;
  t_source		source;
  t_list_node		*next;
  size_t		pos;
  t_token		token;
  void			*item;
  t_bool		ended;
  t_stacked_operator		*ops;
  size_t		op_count;
  size_t		capacity;
  t_bool		expect_operand;
  size_t		offset;
}			t_parser;

/*
** The loop and the sources (parser.c)
*/
t_status	parser_parse(t_bistro *bistro, const t_parser_actions *actions,
			     t_source source);
void		parser_fail(t_parser *p, t_status status);

/*
** The syntax alone, with two variables and no stack (parser_check.c):
** the first pass of EVAL=stream. The same errors, at the same places,
** as the parser.
*/
t_status	parser_check(t_bistro *bistro);

/*
** The grammar (parser_rules.c): a token where an operand is expected,
** a token where an operator is expected, the end.
*/
void		parser_take_operand(t_parser *p);
void		parser_take_operator(t_parser *p);
void		parser_finish(t_parser *p);

/*
** EVAL=tree (parser_tree.c): the sink that builds the bistro's tree.
** bistro_parse (bistro.h) runs it.
*/
void		parser_delete(t_binary_tree *tree, t_pool *pool);
void		parser_print(const t_binary_tree *tree, int fd);

/*
** EVAL=rpn (parser_rpn.c): the sink that moves the tokens, in Reverse
** Polish Notation, from the bistro's token list to its rpn list.
*/
t_status	parser_build_rpn(t_bistro *bistro);
void		parser_print_rpn(const t_list *rpn, int fd);

#endif		/* !BISTRO_PARSER_H_ */
