/*
** operator_multiplication.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 12:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "xlib.h"
#include "debug.h"

/*
** The blocks: b at most half of a, a is cut into blocks of b.limb_count
** limbs, from the units. Each block times b goes into the scratch (at most
** 2 * b.limb_count limbs), multiplied by the algorithm that fits it, then
** is added into r at the position of the block.
**
** Called by: blocks_run
*/
static void	big_integer_multiply_blocks(t_multiplication m, t_big_natural r,
					    t_big_natural_view_only a,
					    t_big_natural_view_only b)
{
  size_t	from;
  size_t	len;
  t_big_natural	block;
  t_multiplication		child;

  from = 0;
  block.limbs = m.scratch;
  child.limb_base = m.limb_base;
  child.scratch = m.scratch + 2 * b.limb_count;
  while (from < a.limb_count)
    {
      len = my_min_size(b.limb_count, a.limb_count - from);
      block.limb_count = len + b.limb_count;
      big_natural_fill_zero(block);
      big_integer_multiply_into(child, block, big_natural_view_part(a, from,
								    len), b);
      big_natural_add_at(m.limb_base, r, big_natural_to_view_only(block), from);
      from = from + len;
    }
}

/*
** The blocks are worth it when the shorter operand is long enough for
** Karatsuba, but at most half of the longer.
**
** Called by: the global g_algo_blocks
*/
static t_bool	blocks_fits(size_t left_count, size_t right_count)
{
  t_bool	fits;

  fits = (right_count >= ALGO_KARATSUBA_LIMBS
	  && right_count <= left_count / 2) ? TRUE : FALSE;
  return (fits);
}

/*
** The current block (2 * m limbs), then what the multiplication of a
** block needs: a full block, or the last shorter one.
**
** Called by: the global g_algo_blocks
*/
static size_t	blocks_need(size_t left_count, size_t right_count)
{
  size_t	need;

  need = 2 * right_count
    + my_max_size(big_integer_multiply_need(right_count, right_count),
		  big_integer_multiply_need(left_count % right_count,
					    right_count));
  return (need);
}

/*
** Called by: the global g_algo_blocks
*/
static void	blocks_run(const t_task *task)
{
  big_integer_multiply_blocks(big_integer_multiply_context(task),
			      task->result, task->left, task->right);
}

/*
** The blocks exist so that Karatsuba can work on operands of very
** different sizes: they are on and off with it (make KARATSUBA=0).
*/
static const t_algorithm	g_algo_blocks =
{
  "blocks",
  ALGO_KARATSUBA_ENABLED,
  &blocks_fits,
  &blocks_need,
  &blocks_run
};

#if defined(USE_DISPATCH_TABLE)

/*
** The algorithms of multiplication, in their order of preference; the
** schoolbook comes last and fits everything.
*/
static const t_algorithm	*const g_multiplication[] =
{
  &g_algo_toom3,
  &g_algo_karatsuba,
  &g_algo_blocks,
  &g_algo_schoolbook
};

/*
** make DISPATCH=table: the first algorithm of the table that is enabled
** and fits la and lb (la the longer).
**
** Called by: big_integer_multiply_into, big_integer_multiply_need
*/
const t_algorithm	*big_integer_multiply_choose(size_t la, size_t lb)
{
  size_t	i;

  BISTRO_ASSERT(la >= lb);
  i = 0;
  while (g_multiplication[i]->enabled == FALSE
	 || g_multiplication[i]->fits(la, lb) == FALSE)
    ++i;
  return (g_multiplication[i]);
}

#else

/*
** make DISPATCH=if (the default): the same order of preference, written
** as a chain of if; the schoolbook comes last and fits everything.
**
** Called by: big_integer_multiply_into, big_integer_multiply_need
*/
const t_algorithm	*big_integer_multiply_choose(size_t la, size_t lb)
{
  const t_algorithm	*chosen;

  BISTRO_ASSERT(la >= lb);
  if (g_algo_toom3.enabled == TRUE && g_algo_toom3.fits(la, lb) == TRUE)
    chosen = &g_algo_toom3;
  else if (g_algo_karatsuba.enabled == TRUE
	   && g_algo_karatsuba.fits(la, lb) == TRUE)
    chosen = &g_algo_karatsuba;
  else if (g_algo_blocks.enabled == TRUE
	   && g_algo_blocks.fits(la, lb) == TRUE)
    chosen = &g_algo_blocks;
  else
    chosen = &g_algo_schoolbook;
  return (chosen);
}

#endif

/*
** The context that the algorithms of multiplication use inside: B and
** the scratch of the task.
**
** Called by: algo_karatsuba_run (algo_karatsuba.c),
**            algo_toom3_run (algo_toom3.c), blocks_run
*/
t_multiplication	big_integer_multiply_context(const t_task *task)
{
  t_multiplication	m;

  m.limb_base = task->limb_base;
  m.scratch = task->work.limbs;
  return (m);
}

/*
** r = a * b, by the algorithm big_integer_multiply_choose picks for their
** lengths; the longer operand goes first.
**
** Called by: algo_karatsuba_middle (algo_karatsuba.c),
**            algo_karatsuba_multiply (algo_karatsuba.c),
**            algo_toom3_multiply_points (algo_toom3.c),
**            big_integer_multiply_blocks,
**            burnikel_ziegler_correct (algo_burnikel_ziegler.c),
**            operator_multiplication_write_limbs
*/
void		big_integer_multiply_into(t_multiplication m, t_big_natural r,
					  t_big_natural_view_only a,
					  t_big_natural_view_only b)
{
  t_task	task;

  BISTRO_ASSERT(r.limb_count == a.limb_count + b.limb_count);
  task.limb_base = m.limb_base;
  task.left = (a.limb_count >= b.limb_count) ? a : b;
  task.right = (a.limb_count >= b.limb_count) ? b : a;
  task.result = r;
  task.work.limbs = m.scratch;
  task.work.limb_count = big_integer_multiply_need(task.left.limb_count,
						   task.right.limb_count);
  big_integer_multiply_choose(task.left.limb_count,
			      task.right.limb_count)->run(&task);
}

/*
** The scratch limbs to multiply la limbs by lb limbs: what the algorithm
** that will be chosen needs, by the same choice as the multiplication.
**
** Called by: algo_burnikel_ziegler_3by2 (algo_burnikel_ziegler.c),
**            algo_karatsuba_need (algo_karatsuba.c),
**            algo_toom3_need (algo_toom3.c), big_integer_multiply_into,
**            blocks_need, operator_multiplication_write_limbs
*/
size_t		big_integer_multiply_need(size_t la, size_t lb)
{
  size_t	n;
  size_t	m;

  n = my_max_size(la, lb);
  m = my_min_size(la, lb);
  return (big_integer_multiply_choose(n, m)->need(n, m));
}

/*
** The multiplication operator: the schoolbook algorithm, and above a
** size Karatsuba's (algo_karatsuba.c, make KARATSUBA=1).
*/

/*
** Called by: the global g_operator_multiplication
*/
static size_t	operator_multiplication_max_len(const t_operation *op)
{
  size_t	size;

  size = op->left->abs.limb_count + op->right->abs.limb_count;
  return (size);
}

/*
** The rule of signs of a product, which is also the one of a quotient:
** positive when both operands have the same sign.
**
** Called by: the global g_operator_division (operator_division.c),
**            the global g_operator_multiplication
*/
t_sign		operator_sign_of_product(const t_operation *op)
{
  t_sign	sign;

  sign = (op->left->sign == op->right->sign) ? POSITIVE : NEGATIVE;
  return (sign);
}

/*
** The pieces of an operation: all the limbs of its result and of its
** two operands.
**
** Called by: operator_multiplication_write_limbs
*/
static void	operator_multiplication_pieces(const t_operation *op,
					       t_big_natural *r,
					       t_big_natural_view_only *a,
					       t_big_natural_view_only *b)
{
  r->limbs = op->result->abs.limbs;
  r->limb_count = op->result->abs.limb_count;
  a->limbs = op->left->abs.limbs;
  a->limb_count = op->left->abs.limb_count;
  b->limbs = op->right->abs.limbs;
  b->limb_count = op->right->abs.limb_count;
}

/*
** The result is already set to zero, with left->abs.limb_count +
** right->abs.limb_count limbs. The algorithm is always the dispatcher's
** (big_integer_multiply_into), so that each make option keeps exactly its
** own algorithm on or off; the scratch memory it announces is allocated
** once for all the levels of the recursion (none for the schoolbook).
** Returns FALSE if the allocation fails; the answer is decided before the
** scratch is freed, since a freed pointer may no longer even be compared.
**
** Called by: the global g_operator_multiplication
*/
static t_bool	operator_multiplication_write_limbs(const t_operation *op)
{
  t_multiplication		m;
  t_big_natural	r;
  t_big_natural_view_only	a;
  t_big_natural_view_only	b;
  size_t	need;
  t_bool	ok;

  operator_multiplication_pieces(op, &r, &a, &b);
  m.limb_base = op->result->limb_base;
  need = big_integer_multiply_need(a.limb_count, b.limb_count);
  m.scratch = (need > 0) ? big_integer_limbs_new(need) : NULL;
  ok = (need == 0 || m.scratch != NULL) ? TRUE : FALSE;
  if (ok == TRUE)
    big_integer_multiply_into(m, r, a, b);
  xfree(m.scratch);
  return (ok);
}

const t_operator	g_operator_multiplication =
{
  &operator_multiplication_max_len,
  &operator_sign_of_product,
  &operator_multiplication_write_limbs
};
