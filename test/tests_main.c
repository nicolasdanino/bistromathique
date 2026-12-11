/*
** tests_main.c for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 19:00:00 2026 Nicolas Danino
*/

#include <stdio.h>
#include "unit.h"

extern const t_test	g_big_integer_tests[];
extern const t_test	g_lexer_tests[];
extern const t_test	g_parser_tests[];
extern const t_test	g_eval_tests[];
extern const t_test	g_pool_tests[];
extern const t_test	g_base_tests[];
extern const t_test	g_fault_tests[];
extern const t_test	g_lib_tests[];
extern const t_test	g_death_tests[];
extern const t_test	g_edge_tests[];

int		main(void)
{
  int		ret;

  printf("== libraries\n");
  ret = unit_run(g_lib_tests);
  printf("\n== big numbers\n");
  ret = unit_run(g_big_integer_tests) || ret;
  printf("\n== lexer\n");
  ret = unit_run(g_lexer_tests) || ret;
  printf("\n== parser\n");
  ret = unit_run(g_parser_tests) || ret;
  printf("\n== evaluation\n");
  ret = unit_run(g_eval_tests) || ret;
  printf("\n== pool\n");
  ret = unit_run(g_pool_tests) || ret;
  printf("\n== edge cases\n");
  ret = unit_run(g_edge_tests) || ret;
  printf("\n== bases\n");
  ret = unit_run(g_base_tests) || ret;
  printf("\n== allocation failures\n");
  ret = unit_run(g_fault_tests) || ret;
  printf("\n== contracts (death tests)\n");
  ret = unit_run(g_death_tests) || ret;
  return (ret);
}
