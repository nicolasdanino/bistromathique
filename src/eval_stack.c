/*
** eval_stack.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 23:30:00 2026 Nicolas Danino
** Last update Sun Sep 27 18:00:00 2026 Nicolas Danino
*/

#include "eval_stack.h"
#include "debug.h"
#include "xlib.h"

/*
** A number of the recycler with room for one limb, lent to the small
** operands of the operations (make COMPACT=1): lending never allocates.
**
** Called by: eval_stack_init
*/
static t_big_integer	*eval_stack_operand_new(t_bistro *bistro)
{
  t_big_integer		*number;

  number = bistro_big_integer_get(bistro);
  if (number != NULL && big_integer_set_zero(number) == FALSE)
    {
      bistro_big_integer_put(bistro, number);
      number = NULL;
    }
  return (number);
}

/*
** A stack of capacity values (at least one), and its two operands. On
** failure nothing is left allocated, and the error is recorded.
**
** Called by: bistro_eval_rpn (bistro_modes.c),
**            bistro_eval_stream (bistro_modes.c)
*/
t_bool		eval_stack_init(t_eval_stack *stack, t_bistro *bistro,
				size_t capacity)
{
  t_bool	ok;

  stack->bistro = bistro;
  stack->count = 0;
  stack->capacity = my_max_size(capacity, 1);
  stack->items = xmalloc_array(stack->capacity, sizeof(*stack->items));
  stack->operand[0] = eval_stack_operand_new(bistro);
  stack->operand[1] = eval_stack_operand_new(bistro);
  ok = (stack->items != NULL && stack->operand[0] != NULL
	&& stack->operand[1] != NULL) ? TRUE : FALSE;
  if (ok == FALSE)
    {
      eval_stack_destroy(stack);
      error_set(&bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
    }
  return (ok);
}

/*
** Doubles the capacity of the stack.
**
** Called by: eval_stack_make_room
*/
static t_bool	eval_stack_grow(t_eval_stack *stack)
{
  t_value	*bigger;

  bigger = xgrow(stack->items, stack->count, &stack->capacity,
		 sizeof(*bigger));
  if (bigger != NULL)
    stack->items = bigger;
  return ((bigger != NULL) ? TRUE : FALSE);
}

/*
** The value of a big number: a small value when it holds in one limb
** (make COMPACT=1), its big number then going back to the recycler;
** otherwise the big number itself.
**
** Called by: eval_stack_push
*/
static void	eval_stack_value_of(t_eval_stack *stack, t_big_integer *number,
				    t_value *value)
{
  t_limb	limb;

  value->kind = KIND_BIG;
  value->sign = POSITIVE;
  value->as.big = number;
  if (BISTRO_COMPACT_ENABLED == 1
      && big_integer_get_small(number, &value->sign, &limb) == TRUE)
    {
      value->kind = KIND_SMALL;
      value->as.small = limb;
      bistro_big_integer_put(stack->bistro, number);
    }
}

/*
** Room for one more value: the stack grows if it is full, or the error
** is recorded.
**
** Called by: eval_stack_push, eval_stack_push_small
*/
static t_bool	eval_stack_make_room(t_eval_stack *stack)
{
  t_bool	ok;

  ok = (stack->count < stack->capacity) ? TRUE : eval_stack_grow(stack);
  if (ok == FALSE)
    error_set(&stack->bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  return (ok);
}

/*
** Pushes a big number, as its value. If the stack cannot grow, the
** number goes back to the recycler.
**
** Called by: eval_stack_apply_binary, eval_stack_push_big
*/
static t_bool	eval_stack_push(t_eval_stack *stack, t_big_integer *number)
{
  t_bool	ok;

  ok = eval_stack_make_room(stack);
  if (ok == TRUE)
    {
      eval_stack_value_of(stack, number, &stack->items[stack->count]);
      ++stack->count;
    }
  else
    bistro_big_integer_put(stack->bistro, number);
  return (ok);
}

/*
** Pushes a positive small value, read straight from the text.
**
** Called by: eval_stack_push_number
*/
static t_bool	eval_stack_push_small(t_eval_stack *stack, t_limb limb)
{
  t_bool	ok;

  ok = eval_stack_make_room(stack);
  if (ok == TRUE)
    {
      stack->items[stack->count].kind = KIND_SMALL;
      stack->items[stack->count].sign = POSITIVE;
      stack->items[stack->count].as.small = limb;
      ++stack->count;
    }
  return (ok);
}

/*
** Pushes the number written by a token as a big number (the error is
** recorded if it cannot be allocated).
**
** Called by: eval_stack_push_number
*/
static t_bool	eval_stack_push_big(t_eval_stack *stack, const t_token *token)
{
  t_big_integer		*number;
  t_bool	ok;

  number = bistro_eval_number(stack->bistro, token->lexeme, token->len);
  if (number == NULL)
    error_set(&stack->bistro->error, STATUS_ERR_ALLOC, BISTRO_NO_POS, '\0');
  ok = (number != NULL) ? eval_stack_push(stack, number) : FALSE;
  return (ok);
}

/*
** The on_number action: read straight as a small value when it holds in
** one limb (make COMPACT=1), otherwise as a big number.
**
** Called by: bistro_eval_rpn (bistro_modes.c),
**            bistro_eval_stream (bistro_modes.c, as a callback)
*/
t_bool		eval_stack_push_number(void *ctx, t_token *token, void *item)
{
  t_eval_stack	*stack;
  t_limb	limb;
  t_bool	ok;

  (void)item;
  stack = ctx;
  if (BISTRO_COMPACT_ENABLED == 1
      && big_integer_read_small(token->lexeme, token->len,
				&stack->bistro->notation,
				&limb) == TRUE)
    ok = eval_stack_push_small(stack, limb);
  else
    ok = eval_stack_push_big(stack, token);
  return (ok);
}

/*
** The big number of a value, for the arithmetic: its own, or the
** operand of the given slot, set to the small value.
**
** Called by: eval_stack_apply_binary, eval_stack_in_place
*/
static const t_big_integer	*eval_stack_lend(t_eval_stack *stack,
						 const t_value *value,
						 size_t slot)
{
  t_big_integer			*number;

  BISTRO_ASSERT(value->kind == KIND_SMALL || value->kind == KIND_BIG);
  number = NULL;
  if (value->kind == KIND_BIG)
    number = value->as.big;
  else if (value->kind == KIND_SMALL)
    {
      number = stack->operand[slot];
      big_integer_set_small(number, value->sign, value->as.small);
    }
  return (number);
}

/*
** A value taken off the stack: its big number, if any, goes back to the
** recycler.
**
** Called by: eval_stack_apply_binary, eval_stack_destroy
*/
static void	eval_stack_release(t_eval_stack *stack, const t_value *value)
{
  if (value->kind == KIND_BIG)
    bistro_big_integer_put(stack->bistro, value->as.big);
}

/*
** left + right or left - right written into left itself, when left is a
** big number of the stack (its own: nothing else uses it) and the
** operation is safe there (big_integer_try_add_in_place). Returns left,
** now the result, or NULL when it does not apply.
**
** Called by: eval_stack_apply_binary
*/
static t_big_integer	*eval_stack_in_place(t_eval_stack *stack,
					     const t_token *op,
					     const t_value *left,
					     const t_value *right)
{
  t_big_integer		*result;

  result = NULL;
  if (BISTRO_IN_PLACE_ENABLED == 1 && left->kind == KIND_BIG
      && (op->role == ROLE_ADDITION || op->role == ROLE_SUBTRACTION)
      && big_integer_try_add_in_place(left->as.big,
				      eval_stack_lend(stack, right, 1),
				      (op->role == ROLE_SUBTRACTION) ? TRUE
					  : FALSE)
      == TRUE)
    result = left->as.big;
  return (result);
}

/*
** A binary operator: its two operands are replaced by its result.
**
** Called by: eval_stack_apply
*/
static t_bool	eval_stack_apply_binary(t_eval_stack *stack, const t_token *op)
{
  const t_value	*left;
  const t_value	*right;
  t_big_integer		*result;

  BISTRO_ASSERT(stack->count >= 2);
  stack->count = stack->count - 2;
  left = &stack->items[stack->count];
  right = &stack->items[stack->count + 1];
  result = eval_stack_in_place(stack, op, left, right);
  if (result == NULL)
    {
      result = bistro_eval_apply(stack->bistro, op,
				 eval_stack_lend(stack, left, 0),
				 eval_stack_lend(stack, right, 1));
      eval_stack_release(stack, left);
    }
  eval_stack_release(stack, right);
  return ((result != NULL) ? eval_stack_push(stack, result) : FALSE);
}

/*
** A unary minus flips the sign of the top value (zero stays positive);
** a unary plus changes nothing.
**
** Called by: eval_stack_apply
*/
static void	eval_stack_negate(t_value *value)
{
  BISTRO_ASSERT(value->kind == KIND_SMALL || value->kind == KIND_BIG);
  if (value->kind == KIND_BIG)
    big_integer_negate(value->as.big);
  else if (value->kind == KIND_SMALL && value->as.small != 0)
    value->sign = (value->sign == POSITIVE) ? NEGATIVE : POSITIVE;
}

/*
** The on_operator action.
**
** Called by: bistro_eval_rpn (bistro_modes.c),
**            bistro_eval_stream (bistro_modes.c, as a callback)
*/
t_bool		eval_stack_apply(void *ctx, t_token *op, void *item)
{
  t_eval_stack	*stack;
  t_bool	ok;

  (void)item;
  stack = ctx;
  ok = TRUE;
  if (op->type == TOKEN_UNARY)
    {
      BISTRO_ASSERT(stack->count >= 1);
      if (op->role == ROLE_SUBTRACTION)
	eval_stack_negate(&stack->items[stack->count - 1]);
    }
  else
    ok = eval_stack_apply_binary(stack, op);
  return (ok);
}

/*
** The only value left, as a big number given to the caller: its own, or
** the first operand set to it (the stack no longer owns that operand).
**
** Called by: bistro_calc_write (bistro_modes.c)
*/
t_big_integer		*eval_stack_take_result(t_eval_stack *stack)
{
  const t_value	*value;
  t_big_integer		*number;

  BISTRO_ASSERT(stack->count == 1);
  stack->count = 0;
  value = &stack->items[0];
  BISTRO_ASSERT(value->kind == KIND_SMALL || value->kind == KIND_BIG);
  number = NULL;
  if (value->kind == KIND_BIG)
    number = value->as.big;
  else if (value->kind == KIND_SMALL)
    {
      number = stack->operand[0];
      big_integer_set_small(number, value->sign, value->as.small);
      stack->operand[0] = NULL;
    }
  return (number);
}

/*
** Gives back every big number still held (values and operands), and
** frees the stack.
**
** Called by: bistro_calc_write (bistro_modes.c), eval_stack_init
*/
void		eval_stack_destroy(t_eval_stack *stack)
{
  while (stack->count > 0)
    {
      --stack->count;
      eval_stack_release(stack, &stack->items[stack->count]);
    }
  bistro_big_integer_put(stack->bistro, stack->operand[0]);
  bistro_big_integer_put(stack->bistro, stack->operand[1]);
  stack->operand[0] = NULL;
  stack->operand[1] = NULL;
  xfree(stack->items);
  stack->items = NULL;
}
