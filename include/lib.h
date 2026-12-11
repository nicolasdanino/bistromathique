/*
** lib.h for bistro
**
** Made by Nicolas Danino
**
** Started on  Sat Sep 26 19:00:00 2026 Nicolas Danino
** Last update Sat Sep 26 23:30:00 2026 Nicolas Danino
*/

#ifndef		BISTRO_LIB_H_
# define	BISTRO_LIB_H_

# include	<stddef.h>

/*
** The largest size_t, (size_t)-1: SIZE_MAX only exists since C99.
*/
# define	MY_LARGEST_SIZE	((size_t)-1)

typedef enum	e_bool
{
  FALSE = 0,
  TRUE = 1
}		t_bool;

/*
** A text and its length: the expression read may contain a null byte, so
** the final '\0' cannot be trusted.
*/
typedef struct	s_text
{
  const char	*str;
  size_t	len;
}		t_text;

/*
** Output (lib_output.c), through xwrite
*/
void		my_putchar_fd(int fd, char c);
t_bool		my_putstr_fd(int fd, const char *str);
t_bool		my_putstr(const char *str);
void		my_puterr(const char *str);
void		my_putsize_fd(int fd, size_t n);

/*
** Strings (lib_str.c)
*/
size_t		my_strlen(const char *str);
t_bool		my_isdigit(int c);
int		my_strcmp(const char *s1, const char *s2);
t_bool		my_str_is_decimal(const char *str);
void		*my_memset(void *s, int c, size_t n);

/*
** Numbers (lib_math.c)
*/
size_t		my_max_size(size_t a, size_t b);
size_t		my_min_size(size_t a, size_t b);
t_bool		my_atoi_size(const char *str, size_t *number);
t_bool		my_add_size(size_t a, size_t b, size_t *sum);
t_bool		my_mul_size(size_t a, size_t b, size_t *product);

#endif		/* !BISTRO_LIB_H_ */
