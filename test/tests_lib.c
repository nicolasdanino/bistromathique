/*
** tests_lib.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "unit.h"
#include "subject.h"
#include "bistro.h"
#include "parser.h"
#include "token.h"
#include "xlib.h"

/*
** One test per public function of the libraries: the usual case, the
** limits, and the NULL values that the interface allows.
** Output functions write into a pipe, which is then read back.
*/
static int	g_pipe[2];

static void	capture_start(void)
{
  if (pipe(g_pipe) != 0)
    abort();
}

static int	captured(const char *expected)
{
  char		buf[512];
  ssize_t	r;

  close(g_pipe[1]);
  r = read(g_pipe[0], buf, sizeof(buf) - 1);
  close(g_pipe[0]);
  buf[(r > 0) ? r : 0] = '\0';
  if (strcmp(buf, expected) != 0)
    fprintf(stderr, "      output \"%s\", expected \"%s\"\n", buf, expected);
  return (strcmp(buf, expected) == 0);
}

/* ---- lib ---- */

static void	lib_strings(void)
{
  int		c;
  int		digits;

  CHECK(my_strlen("") == 0 && my_strlen("abc") == 3);
  for (digits = 0, c = 0; c < 256; ++c)
    digits += (my_isdigit(c) == TRUE);
  CHECK(digits == 10 && my_isdigit('0') && my_isdigit('9'));
  CHECK(my_strcmp("-h", "-h") == 0 && my_strcmp("", "") == 0);
  CHECK(my_strcmp("-h", "-hh") < 0 && my_strcmp("-hh", "-h") > 0);
  CHECK(my_strcmp("-h", "") > 0 && my_strcmp("a", "b") < 0);
  CHECK(my_strcmp("\xe9", "a") > 0);
}

static void	lib_numbers(void)
{
  size_t	n;

  CHECK(my_max_size(0, 0) == 0 && my_max_size(3, 7) == 7
	&& my_max_size(7, 3) == 7);
  CHECK(my_max_size(MY_LARGEST_SIZE, 1) == MY_LARGEST_SIZE);
  CHECK(my_min_size(0, 5) == 0 && my_min_size(5, 3) == 3
	&& my_min_size(4, 4) == 4);
  CHECK(my_str_is_decimal("0") && my_str_is_decimal("0042"));
  CHECK(!my_str_is_decimal("") && !my_str_is_decimal("-1")
	&& !my_str_is_decimal("1a"));
  CHECK(!my_str_is_decimal("+1") && !my_str_is_decimal(" 1")
	&& !my_str_is_decimal("1 "));
  CHECK(my_atoi_size("0", &n) && n == 0);
  CHECK(my_atoi_size("123", &n) && n == 123);
  CHECK(my_atoi_size("0042", &n) && n == 42);
  CHECK(my_atoi_size("18446744073709551615", &n) && n == MY_LARGEST_SIZE);
  CHECK(!my_atoi_size("18446744073709551616", &n));
  CHECK(!my_atoi_size("18446744073709551619", &n));
  CHECK(!my_atoi_size("99999999999999999999999", &n));
}

static void	lib_output(void)
{
  capture_start();
  my_putchar_fd(g_pipe[1], 'x');
  my_putstr_fd(g_pipe[1], "yz");
  my_putstr_fd(g_pipe[1], "");
  CHECK(captured("xyz"));
  capture_start();
  my_putsize_fd(g_pipe[1], 0);
  my_putchar_fd(g_pipe[1], ' ');
  my_putsize_fd(g_pipe[1], 1234567890);
  my_putchar_fd(g_pipe[1], ' ');
  my_putsize_fd(g_pipe[1], MY_LARGEST_SIZE);
  CHECK(captured("0 1234567890 18446744073709551615"));
}

/* ---- xlib ---- */

static void	xlib_io(void)
{
  char		buf[16];

  capture_start();
  CHECK(xwrite(g_pipe[1], "hello", 5) == 5);
  CHECK(xwrite(g_pipe[1], NULL, 0) == 0);
  close(g_pipe[1]);
  memset(buf, 0, sizeof(buf));
  CHECK(xread(g_pipe[0], buf, 10) == 5 && strcmp(buf, "hello") == 0);
  CHECK(xread(g_pipe[0], buf, 10) == 0);
  close(g_pipe[0]);
  CHECK(xwrite(-1, "x", 1) == -1);
  CHECK(xread(-1, buf, 1) == -1);
}

static void	xlib_memory(void)
{
  size_t	live;
  void		*p;

  live = xtest_live();
  xfree(NULL);
  CHECK(xtest_live() == live);
  p = xmalloc(10);
  CHECK(p != NULL && xtest_live() == live + 1);
  xfree(p);
  CHECK(xtest_live() == live);
  xtest_fail_at(2);
  p = xmalloc(1);
  CHECK(p != NULL);
  CHECK(xmalloc(1) == NULL && xtest_calls() == 2);
  xfree(p);
  xtest_fail_at(0);
  CHECK(xtest_live() == live);
}

/* ---- list ---- */

static int	g_deleted;

static void	count_delete(void *data)
{
  (void)data;
  ++g_deleted;
}

static void	sum_data(const void *data, void *ctx)
{
  *(long *)ctx += (long)data;
}

static void	list_functions(void)
{
  t_list	l;
  long		sum;

  list_init(&l);
  CHECK(l.first == NULL && l.last == NULL && l.count == 0 && l.pool == NULL);
  CHECK(list_back(&l) == NULL && list_pop_back(&l) == NULL);
  CHECK(list_push_back(&l, (void *)1) && list_push_back(&l, (void *)2));
  CHECK(list_push_back(&l, (void *)3) && l.count == 3);
  CHECK(l.first->data == (void *)1 && l.first->prev == NULL);
  CHECK(l.last->data == (void *)3 && l.last->next == NULL);
  CHECK(l.first->next->next == l.last && l.last->prev->prev == l.first);
  sum = 0;
  list_for_each(&l, &sum_data, &sum);
  CHECK(sum == 6);
  CHECK(list_back(&l) == (void *)3 && list_pop_back(&l) == (void *)3);
  CHECK(l.count == 2 && l.last->next == NULL);
  g_deleted = 0;
  list_destroy(&l, &count_delete);
  CHECK(g_deleted == 2 && l.count == 0 && l.first == NULL);
  list_destroy(&l, &count_delete);
  CHECK(g_deleted == 2);
  CHECK(list_push_back(&l, (void *)9) && list_pop_back(&l) == (void *)9);
  CHECK(l.first == NULL && l.last == NULL && l.count == 0);
  list_destroy(&l, NULL);
}

static void	list_failure(void)
{
  t_list	l;
  t_list_node	*node;

  list_init(&l);
  xtest_fail_at(1);
  CHECK(list_push_back(&l, (void *)1) == FALSE && l.count == 0);
  xtest_fail_at(0);
  node = list_node_new(NULL, (void *)5);
  CHECK(node != NULL && node->data == (void *)5 && node->next == NULL);
  xfree(node);
  list_destroy(&l, NULL);
}

/* ---- counter ---- */

static void	counter_functions(void)
{
  t_counter	c;

  counter_init(&c, "things");
  CHECK(c.created == 0 && c.live == 0 && c.peak == 0);
  counter_create(&c, 3);
  counter_reuse(&c);
  CHECK(c.created == 3 && c.reused == 1 && c.live == 4 && c.peak == 4);
  counter_release(&c, 4);
  counter_create(&c, 0);
  CHECK(c.released == 4 && c.live == 0 && c.peak == 4);
  counter_reuse(&c);
  CHECK(c.live == 1 && c.peak == 4);
  capture_start();
  counter_print(&c, g_pipe[1]);
  CHECK(captured("[stat] things   created 3, reused 2, released 4,"
		 " live 1, peak 4\n"));
}

/* ---- status and error ---- */

#ifdef SUBJECT_2017
/*
** 2017: everything on the error output with the code 84, "syntax error"
** or "error"; the help (./calc -h) on the standard output, code 0.
*/
static void	status_table(void)
{
  int		saved;

  CHECK(status_message(STATUS_OK) == NULL && status_exit_code(STATUS_OK) == 0);
  CHECK(strncmp(status_message(STATUS_HELP), "USAGE\n", 6) == 0);
  CHECK(status_exit_code(STATUS_HELP) == 0);
  CHECK(status_exit_code(STATUS_ERR_USAGE) == 84);
  CHECK(status_exit_code(STATUS_ERR_BASE) == 84);
  CHECK(status_exit_code(STATUS_ERR_ALLOC) == 84);
  CHECK(status_exit_code(STATUS_ERR_SYNTAX) == 84);
  CHECK(strcmp(status_message(STATUS_ERR_OPS), "syntax error") == 0);
  CHECK(strcmp(status_message(STATUS_ERR_EXPR_LEN), "syntax error") == 0);
  CHECK(strcmp(status_message(STATUS_ERR_DIVISION_BY_ZERO),
	       "syntax error") == 0);
  CHECK(strcmp(status_message(STATUS_ERR_READ), "error") == 0);
  capture_start();
  saved = dup(STDERR_FILENO);
  dup2(g_pipe[1], STDERR_FILENO);
  status_print(STATUS_OK);
  status_print(STATUS_ERR_OPS);
  status_print(STATUS_ERR_ALLOC);
  dup2(saved, STDERR_FILENO);
  close(saved);
  CHECK(captured("syntax errorerror"));
}
#else
/*
** 2012-2013 and 42: the messages and exit codes of the 2012 main.c.
*/
static void	status_table(void)
{
  CHECK(status_message(STATUS_OK) == NULL && status_exit_code(STATUS_OK) == 0);
  CHECK(strcmp(status_message(STATUS_ERR_BASE), "Bad base\n") == 0);
  CHECK(status_exit_code(STATUS_ERR_USAGE) == 1);
  CHECK(status_exit_code(STATUS_ERR_BASE) == 1);
  CHECK(status_exit_code(STATUS_ERR_EXPR_LEN) == 2);
  CHECK(status_exit_code(STATUS_ERR_ALLOC) == 3);
  CHECK(status_exit_code(STATUS_ERR_READ) == 4);
  CHECK(status_exit_code(STATUS_ERR_OPS) == 5);
  CHECK(status_exit_code(STATUS_ERR_SYNTAX) == 0);
  CHECK(strcmp(status_message(STATUS_ERR_SYNTAX), "syntax error") == 0);
  CHECK(strcmp(status_message(STATUS_ERR_DIVISION_BY_ZERO),
	       "syntax error") == 0);
  capture_start();
  dup2(g_pipe[1], STDOUT_FILENO);
  status_print(STATUS_OK);
  status_print(STATUS_ERR_OPS);
  status_print(STATUS_ERR_SYNTAX);
  CHECK(captured("Bad ops\nsyntax error"));
  CHECK(strncmp(status_message(STATUS_ERR_USAGE), (SUBJECT_ARGS_42 == 1)
		? "Usage : ./calc base input_size" : "Usage : ./calc base ops",
		    23)
	== 0);
}
#endif

/*
** The arguments of the compiled subject: four in 2012 and 2017 (plus
** -h in 2017), two in 42 with the operators fixed.
*/
static void	subject_arguments(void)
{
  t_args	args;
  static char	*const four[] = {"calc", "01", "()+-*/%", "3", NULL};
  static char	*const two[] = {"calc", "01", "3", NULL};
  static char	*const help[] = {"calc", "-h", NULL};

  if (SUBJECT_ARGS_42 == 1)
    {
      CHECK(subject_parse_args(&args, 3, (char **)two) == STATUS_OK);
      CHECK(strcmp(args.base, "01") == 0 && strcmp(args.expr_len, "3") == 0);
      CHECK(strcmp(args.ops, SUBJECT_42_OPS) == 0);
      CHECK(subject_parse_args(&args, 4, (char **)four) == STATUS_ERR_USAGE);
    }
  else
    {
      CHECK(subject_parse_args(&args, 4, (char **)four) == STATUS_OK);
      CHECK(strcmp(args.ops, "()+-*/%") == 0 && strcmp(args.expr_len,
						       "3") == 0);
      CHECK(subject_parse_args(&args, 3, (char **)two) == STATUS_ERR_USAGE);
    }
  CHECK(subject_parse_args(&args, 2, (char **)help)
	== ((SUBJECT_HAS_HELP == 1) ? STATUS_HELP : STATUS_ERR_USAGE));
  CHECK(subject_parse_args(&args, 1, (char **)help) == STATUS_ERR_USAGE);
  CHECK(subject_parse_args(&args, 2, (char **)two) == STATUS_ERR_USAGE);
}

static void	error_functions(void)
{
  t_error	e;

  error_init(&e);
  CHECK(e.status == STATUS_OK && e.pos == BISTRO_NO_POS
	&& e.found_char == '\0');
  error_set(&e, STATUS_ERR_SYNTAX, 4, ')');
  error_set(&e, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  CHECK(e.status == STATUS_ERR_SYNTAX && e.pos == 4 && e.found_char == ')');
  error_init(&e);
  error_print_debug(&e, 0);
  CHECK(e.status == STATUS_OK);
}

/* ---- syntax and tokens ---- */

static void	syntax_functions(void)
{
  t_syntax	s;
  int		c;
  int		digits;
  int		unknown;

  CHECK(syntax_init(&s, "0123456789", "()+-*/%") == STATUS_OK);
  CHECK(s.base_len == 10);
  for (digits = 0, unknown = 0, c = 0; c < 256; ++c)
    {
      digits += (syntax_classify(&s, (char)c) == ROLE_DIGIT);
      unknown += (syntax_classify(&s, (char)c) == ROLE_NONE);
    }
  CHECK(digits == 10 && unknown == 256 - 17);
  CHECK(syntax_classify(&s, '\0') == ROLE_NONE);
  CHECK(syntax_classify(&s, '%') == ROLE_MODULO && s.digit_of['7'] == 7);
  CHECK(s.digit_of['a'] == SYNTAX_NO_DIGIT);
  CHECK(role_level(ROLE_ADDITION) == LEVEL_ADDITIVE);
  CHECK(role_level(ROLE_MODULO) == LEVEL_MULTIPLICATIVE);
  CHECK(role_level(ROLE_OPEN_PAREN) == LEVEL_NONE);
  CHECK(role_level(ROLE_DIGIT) == LEVEL_NONE);
  CHECK(role_is_unary(ROLE_SUBTRACTION) && role_is_unary(ROLE_ADDITION));
  CHECK(!role_is_unary(ROLE_MULTIPLICATION) && !role_is_unary(ROLE_DIGIT));
}

static void	token_kinds(const char *expr);

static void	token_functions(void)
{
  const char	*expr;
  t_token	*t;
  int		fd;

  expr = "12+(3";
  lexer_token_delete(NULL);
  t = lexer_token_new(NULL, ROLE_DIGIT, expr, 2);
  CHECK(t != NULL && t->type == TOKEN_NUMBER && t->len == 2);
  CHECK(strncmp(t->lexeme, "12", 2) == 0);
#ifndef TOKEN_COPY
  CHECK(t->lexeme == expr && lexer_token_pos(t, expr) == 0);
#endif
  capture_start();
  fd = g_pipe[1];
  lexer_token_write(t, fd);
  lexer_token_print(t, &fd);
  CHECK(captured("1212 "));
  lexer_token_delete(t);
  token_kinds(expr);
}

/*
** The other kinds of tokens, and a token whose allocation fails.
*/
static void	token_kinds(const char *expr)
{
  t_token	*t;

  t = lexer_token_new(NULL, ROLE_ADDITION, expr + 2, 1);
  CHECK(t != NULL && t->type == TOKEN_OPERATOR && t->role == ROLE_ADDITION);
#ifndef TOKEN_COPY
  CHECK(lexer_token_pos(t, expr) == 2);
#endif
  lexer_token_delete(t);
  t = lexer_token_new(NULL, ROLE_OPEN_PAREN, expr + 3, 1);
  CHECK(t != NULL && t->type == TOKEN_OPEN_PAREN);
  lexer_token_delete(t);
  xtest_fail_at(1);
  CHECK(lexer_token_new(NULL, ROLE_DIGIT, expr, 2) == NULL);
  xtest_fail_at(0);
}

/* ---- binary tree ---- */

static void	*sum_node(void *data, void *left, void *right, void *ctx)
{
  long		*sum;

  (void)ctx;
  sum = malloc(sizeof(*sum));
  *sum = (long)data + (left ? *(long *)left : 0) + (right ? *(long *)right : 0);
  return (sum);
}

static void	*fail_on_3(void *data, void *left, void *right, void *ctx)
{
  return ((long)data == 3 ? NULL : sum_node(data, left, right, ctx));
}

static void	drop_result(void *result, void *ctx)
{
  ++*(int *)ctx;
  free(result);
}

static void	tree_functions(void)
{
  t_binary_tree	*t;
  long		*sum;
  int		drops;

  binary_tree_delete(NULL, NULL, NULL);
  t = binary_tree_join(NULL, (void *)1, binary_tree_new(NULL, (void *)2),
		       binary_tree_join(NULL, (void *)3, NULL,
					binary_tree_new(NULL, (void *)4)));
  CHECK(t != NULL && t->left->data == (void *)2 && t->right->left == NULL);
  drops = 0;
  sum = binary_tree_fold(t, &sum_node, &drop_result, &drops);
  CHECK(sum != NULL && *sum == 10 && drops == 3);
  free(sum);
  drops = 0;
  CHECK(binary_tree_fold(t, &fail_on_3, &drop_result, &drops) == NULL);
  CHECK(drops == 2);
  CHECK(binary_tree_fold(NULL, &sum_node, NULL, NULL) == NULL);
  g_deleted = 0;
  binary_tree_delete(t, &count_delete, NULL);
  CHECK(g_deleted == 4);
}

static void	tree_failure(void)
{
  t_binary_tree	*leaf;

  xtest_fail_at(1);
  CHECK(binary_tree_new(NULL, (void *)1) == NULL);
  xtest_fail_at(0);
  leaf = binary_tree_new(NULL, (void *)1);
  xtest_fail_at(1);
  CHECK(binary_tree_join(NULL, (void *)2, NULL, leaf) == NULL);
  xtest_fail_at(0);
  binary_tree_delete(leaf, NULL, NULL);
}

/*
** The visit sees each node at steps 0, 1 and 2, depth first, even on a
** tree far too deep for a recursion.
*/
static void	record_step(const t_binary_tree *node, int step, void *ctx)
{
  char		*out;

  out = ctx;
  out[strlen(out)] = (char)('0' + (long)node->data);
  out[strlen(out)] = (char)('0' + step);
}

static void	count_steps(const t_binary_tree *node, int step, void *ctx)
{
  (void)node;
  (void)step;
  ++*(long *)ctx;
}

static void	tree_visit(void)
{
  t_binary_tree	*t;
  char		out[64];
  long		steps;
  int		i;

  t = binary_tree_join(NULL, (void *)1, binary_tree_new(NULL, (void *)2),
		       binary_tree_join(NULL, (void *)3, NULL,
					binary_tree_new(NULL, (void *)4)));
  memset(out, 0, sizeof(out));
  CHECK(binary_tree_visit(t, &record_step, out) == TRUE);
  CHECK(strcmp(out, "102021221130314041423212") == 0);
  CHECK(binary_tree_visit(NULL, &record_step, out) == TRUE);
  binary_tree_delete(t, NULL, NULL);
  t = binary_tree_new(NULL, (void *)1);
  for (i = 0; i < 200000 && t != NULL; ++i)
    t = binary_tree_join(NULL, (void *)1, t, binary_tree_new(NULL, (void *)1));
  steps = 0;
  CHECK(binary_tree_visit(t, &count_steps, &steps) == TRUE);
  CHECK(steps == 3 * 400001);
  xtest_fail_at(2);
  CHECK(binary_tree_visit(t, &count_steps, &steps) == FALSE);
  xtest_fail_at(0);
  binary_tree_delete(t, NULL, NULL);
}

/*
** A tree deeper than one pool block of frames (about 1600 frames in
** 64 KB): the second block fails while frames are on the stack, which
** must all be popped.
*/
static void	tree_deep_failure(void)
{
  t_binary_tree	*t;
  size_t	live;
  int		drops;
  int		i;

  live = xtest_live();
  t = binary_tree_new(NULL, (void *)1);
  for (i = 0; i < 5000 && t != NULL; ++i)
    t = binary_tree_join(NULL, (void *)1, t, binary_tree_new(NULL, (void *)1));
  CHECK(t != NULL);
  drops = 0;
  xtest_fail_at(2);
  CHECK(binary_tree_fold(t, &sum_node, &drop_result, &drops) == NULL);
  xtest_fail_at(0);
  binary_tree_delete(t, NULL, NULL);
  CHECK(xtest_live() == live);
}

/*
** The debug output: error diagnostics and statistics, on a pipe.
*/
#ifdef	BISTRO_DEBUG
/*
** Like captured, but the output only has to contain expected, and the
** leak line of bistro_print_stats is checked too.
*/
static int	captured_contains(const char *expected)
{
  char		buf[2048];
  ssize_t	r;
  int		ok;

  close(g_pipe[1]);
  r = read(g_pipe[0], buf, sizeof(buf) - 1);
  close(g_pipe[0]);
  buf[(r > 0) ? r : 0] = '\0';
  ok = (strstr(buf, expected) != NULL
	&& strstr(buf, "[stat] leaks    1 number(s) still live\n") != NULL);
  if (!ok)
    fprintf(stderr, "      output \"%s\"\n", buf);
  return (ok);
}

static void	debug_statistics(void);

static void	debug_output(void)
{
  t_error	e;

  capture_start();
  dup2(g_pipe[1], STDERR_FILENO);
  error_init(&e);
  error_set(&e, STATUS_ERR_SYNTAX, 6, ')');
  error_print_debug(&e, 7);
  error_init(&e);
  error_set(&e, STATUS_ERR_SYNTAX, 3, '\0');
  error_print_debug(&e, 3);
  error_init(&e);
  error_set(&e, STATUS_ERR_SYNTAX, 1, '\0');
  error_print_debug(&e, 3);
  error_init(&e);
  error_set(&e, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  error_print_debug(&e, 0);
  error_init(&e);
  error_set(&e, STATUS_ERR_DIVISION_BY_ZERO, 1, '/');
  error_print_debug(&e, 3);
  CHECK(captured("[debug] syntax error, character 7: ')'\n"
		 "[debug] syntax error, at the end of the expression\n"
		 "[debug] syntax error, character 2: a NUL byte\n"
		 "[debug] out of memory\n"
		 "[debug] division by zero, character 2: '/'\n"));
  debug_statistics();
}

/*
** The statistics of a bistro, and the diagnostics of its tree.
*/
static void	debug_statistics(void)
{
  t_bistro	b;

  bistro_init(&b);
  b.eval_mode = BISTRO_MODE_TREE;
  syntax_init(&b.syntax, "0123456789", "()+-*/%");
  b.expr.str = "3+6";
  b.expr.len = 3;
  bistro_eval(&b);
  counter_create(&b.memory.big_integer_counter, 1);
  capture_start();
  bistro_print_stats(&b, g_pipe[1]);
  counter_release(&b.memory.big_integer_counter, 1);
  bistro_destroy(&b);
  close(g_pipe[1]);
  g_pipe[1] = open("/dev/null", O_WRONLY);
  CHECK(captured_contains("[debug] tokens   3 + 6 \n"
			  "[debug] tree     (+ 3 6)\n"));
}
/*
** More than BISTRO_STAT_MAX_TOKENS tokens: only their number is printed.
*/
static void	debug_many_tokens(void)
{
  t_bistro	b;
  char		expr[256];
  char		buf[1024];
  ssize_t	r;
  int		i;

  for (i = 0; i < 100; ++i)
    memcpy(expr + 2 * i, "1+", 2);
  memcpy(expr + 200, "1", 2);
  bistro_init(&b);
  b.eval_mode = BISTRO_MODE_TREE;
  syntax_init(&b.syntax, "0123456789", "()+-*/%");
  b.expr.str = expr;
  b.expr.len = strlen(expr);
  CHECK(bistro_eval(&b) == STATUS_OK && strcmp(b.result, "101") == 0);
  capture_start();
  bistro_print_stats(&b, g_pipe[1]);
  close(g_pipe[1]);
  r = read(g_pipe[0], buf, sizeof(buf) - 1);
  close(g_pipe[0]);
  buf[(r > 0) ? r : 0] = '\0';
  CHECK(strstr(buf, "[debug] tokens   201 (too many to print)\n") != NULL);
  bistro_destroy(&b);
}
/*
** The debug output of EVAL=rpn (the tokens reordered, or their number
** when there are too many) and of EVAL=stream (no tokens kept).
*/
static int	debug_shows(t_eval_mode mode, const char *expr,
			    const char *line)
{
  t_bistro	b;
  char		buf[1024];
  ssize_t	r;

  bistro_init(&b);
  b.eval_mode = mode;
  syntax_init(&b.syntax, "0123456789", "()+-*/%");
  b.expr.str = expr;
  b.expr.len = strlen(expr);
  bistro_eval(&b);
  capture_start();
  bistro_print_stats(&b, g_pipe[1]);
  close(g_pipe[1]);
  r = read(g_pipe[0], buf, sizeof(buf) - 1);
  close(g_pipe[0]);
  buf[(r > 0) ? r : 0] = '\0';
  bistro_destroy(&b);
  return (strstr(buf, line) != NULL);
}

static void	debug_modes(void)
{
  char		expr[256];
  int		i;

  for (i = 0; i < 100; ++i)
    memcpy(expr + 2 * i, "1+", 2);
  memcpy(expr + 200, "1", 2);
  CHECK(debug_shows(BISTRO_MODE_RPN, "2+3*-4",
		    "[debug] rpn      2 3 4 u- * + \n"));
  CHECK(debug_shows(BISTRO_MODE_RPN, expr, "[debug] rpn      201 (too many"));
  CHECK(debug_shows(BISTRO_MODE_STREAM, "2+3",
		    "[debug] stream   no tokens kept\n"));
}
#else
static void	debug_output(void)
{
}

static void	debug_many_tokens(void)
{
}

static void	debug_modes(void)
{
}
#endif

/*
** Sizes that do not fit in a size_t: the two primitives saturate to the
** largest size_t and answer FALSE, so an array allocation fails instead
** of getting a small wrapped-around size (audit B08).
*/
static void	sizes_never_wrap(void)
{
  size_t	r;

  CHECK(my_add_size(2, 3, &r) == TRUE && r == 5);
  CHECK(my_add_size(MY_LARGEST_SIZE, 0, &r) == TRUE && r == MY_LARGEST_SIZE);
  CHECK(my_add_size(MY_LARGEST_SIZE, 1, &r) == FALSE
	&& r == MY_LARGEST_SIZE);
  CHECK(my_mul_size(6, 7, &r) == TRUE && r == 42);
  CHECK(my_mul_size(MY_LARGEST_SIZE, 0, &r) == TRUE && r == 0);
  CHECK(my_mul_size(MY_LARGEST_SIZE / 2 + 1, 2, &r) == FALSE
	&& r == MY_LARGEST_SIZE);
  CHECK(xmalloc_array(MY_LARGEST_SIZE / 8 + 1, 8) == NULL);
}

/*
** A result that cannot be written is a failure: xwrite and my_putstr_fd
** say it on /dev/full (audit B10).
*/
static void	write_failure_is_reported(void)
{
  int		fd;

  fd = open("/dev/full", O_WRONLY);
  if (fd == -1)
    return ;
  CHECK(xwrite(fd, "42", 2) == -1);
  CHECK(my_putstr_fd(fd, "42") == FALSE);
  CHECK(xwrite(fd, "", 0) == 0);
  close(fd);
  fd = open("/dev/null", O_WRONLY);
  CHECK(fd == -1 || my_putstr_fd(fd, "42") == TRUE);
  if (fd != -1)
    close(fd);
}

const t_test		g_lib_tests[] =
{
  {"my_strlen, my_isdigit, my_strcmp", &lib_strings},
  {"my_max_size, my_min_size, my_str_is_decimal, my_atoi_size", &lib_numbers},
  {"my_putchar_fd, my_putstr_fd, my_putsize_fd", &lib_output},
  {"xwrite, xread (pipe, end of input, bad fd)", &xlib_io},
  {"xmalloc, xfree (NULL, counting, failure)", &xlib_memory},
  {"list: every function, empty list, NULL delete", &list_functions},
  {"list: failed allocation", &list_failure},
  {"counter: create, reuse, release, peak, print", &counter_functions},
  {"status table: messages, exit codes, print", &status_table},
  {"subject: the arguments of the compiled subject", &subject_arguments},
  {"error: init, first error wins", &error_functions},
  {"syntax: the 256 bytes, levels, unary", &syntax_functions},
  {"token: new, pos, write, print, delete NULL", &token_functions},
  {"binary tree: join, fold, failure, delete", &tree_functions},
  {"binary tree: failed allocation", &tree_failure},
  {"binary tree: failure deep in the fold", &tree_deep_failure},
  {"binary tree: visit (steps, depth 200 000, failure)", &tree_visit},
  {"debug output: diagnostics and statistics", &debug_output},
  {"debug output: too many tokens to print", &debug_many_tokens},
  {"debug output: EVAL=rpn and EVAL=stream", &debug_modes},
  {"sizes: no sum or product wraps around", &sizes_never_wrap},
  {"output: a failed write is reported", &write_failure_is_reported},
  {NULL, NULL}
};
