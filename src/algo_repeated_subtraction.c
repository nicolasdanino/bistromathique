/*
** algo_repeated_subtraction.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Mon Sep 28 10:00:00 2026 Nicolas Danino
** Last update Mon Sep 28 10:00:00 2026 Nicolas Danino
*/

#include "big_integer_internal.h"
#include "xlib.h"
#include "debug.h"

/*
** The division by repeated subtraction: the definition of the division
** itself. The divisor is taken from the dividend as long as it can be,
** and the count is the quotient. With a quotient of q, it costs q
** subtractions, each as long as the numbers: unbeatable for a quotient
** of a few units (no normalization, a single allocation, no estimate to
** correct), hopeless for a large one. The operator only chooses it for a
** quotient of at most ALGO_REPEATED_SUBTRACTION_MAX_QUOTIENT
** (division_is_repeated_subtraction, operator_division.c), but it is
** exact for any quotient below B.
*/

/*
** Writes the count, the quotient, and what remains of the dividend, the
** remainder: both fit, since the quotient is below B and the remainder
** below the divisor.
**
** Called by: algo_repeated_subtraction_divide
*/
static void	repeated_subtraction_write(t_big_natural work,
					   unsigned long count,
					   t_big_integer *quotient,
					   t_big_integer *remainder)
{
  size_t	kept;

  if (quotient != NULL)
    big_integer_set_limb(quotient, 0, count);
  if (remainder != NULL)
    {
      kept = my_min_size(work.limb_count, remainder->abs.limb_count);
      big_natural_copy(remainder->abs, big_natural_part_view(work, 0, kept));
    }
}

/*
** quotient = |dividend| / |divisor| and remainder = |dividend| % |divisor|,
** with the contract of algo_knuth_divide: each can be NULL if it is not wanted;
** otherwise it is already set to zero (dividend's length in limbs for the
** quotient, divisor's for the remainder). The quotient must be below B. Returns
** FALSE if the work area cannot be allocated.
**
** Called by: algo_repeated_subtraction_run
*/
t_bool		algo_repeated_subtraction_divide(const t_big_integer *dividend,
						 const t_big_integer *divisor,
						 t_big_integer *quotient,
						 t_big_integer *remainder)
{
  t_big_natural			work;
  t_big_natural_view_only	divisor_abs;
  unsigned long			count;
  t_bool			ok;

  BISTRO_ASSERT(dividend != NULL && divisor != NULL);
  work.limb_count = dividend->abs.limb_count;
  work.limbs = big_integer_limbs_new(work.limb_count);
  ok = (work.limbs != NULL) ? TRUE : FALSE;
  if (ok == TRUE)
    {
      big_natural_copy(work, big_natural_to_view_only(dividend->abs));
      divisor_abs = big_natural_to_view_only(divisor->abs);
      count = 0;
      while (big_natural_view_compare(big_natural_to_view_only(work),
				      divisor_abs) >= 0)
	{
	  big_natural_subtract(divisor->limb_base, work, divisor_abs);
	  ++count;
	}
      BISTRO_ASSERT(count < divisor->limb_base);
      repeated_subtraction_write(work, count, quotient, remainder);
      xfree(work.limbs);
    }
  return (ok);
}

/*
** Whether the division by repeated subtraction fits: the quotient is at
** most K = ALGO_REPEATED_SUBTRACTION_MAX_QUOTIENT, which the top limbs L
** (of the dividend) and R (of the divisor) are enough to tell:
**   dividend shorter : q = 0
**   same length      : q < (L + 1) / R, so q <= K if L + 1 <= (K + 1) R
**   one limb longer  : q < (L + 1) B / R, so q <= K if
**                      L + 1 <= (K + 1) R / B
**   longer still     : q may be much larger
** Whether it is on is g_algo_repeated_subtraction.enabled (make SUBDIV).
**
** Called by: the global g_algo_repeated_subtraction
*/
static t_bool	algo_repeated_subtraction_fits(const t_division_task *task)
{
  unsigned long	top_left;
  unsigned long	limit;
  size_t	left;
  size_t	right;
  t_bool	fits;

  left = task->dividend->abs.limb_count;
  right = task->divisor->abs.limb_count;
  top_left = (unsigned long)task->dividend->abs.limbs[0] + 1;
  limit = (ALGO_REPEATED_SUBTRACTION_MAX_QUOTIENT + 1)
    * (unsigned long)task->divisor->abs.limbs[0];
  fits = FALSE;
  if (left < right)
    fits = TRUE;
  else if (left == right)
    fits = (top_left <= limit) ? TRUE : FALSE;
  else if (left == right + 1)
    fits = (top_left <= limit / task->divisor->limb_base) ? TRUE : FALSE;
  return (fits);
}

/*
** Called by: the global g_algo_repeated_subtraction
*/
static t_bool	algo_repeated_subtraction_run(const t_division_task *task)
{
  return (algo_repeated_subtraction_divide(task->dividend, task->divisor,
					   task->quotient, task->remainder));
}

const t_division_algorithm	g_algo_repeated_subtraction =
{
  "repeated_subtraction",
  ALGO_REPEATED_SUBTRACTION_ENABLED,
  &algo_repeated_subtraction_fits,
  &algo_repeated_subtraction_run
};
