/* The test program of ft_printf (tests/c/): what every case needs.
**
** A case calls ft_printf() with stdout redirected to a temporary file (or to a pipe
** read by a child process), then compares what was written and the return value with
** the host printf (CMP) or with a text the test states itself (EXPECT). The verdicts
** go to a results file, one line each, which tests/setup.sh turns into PASS / FAIL /
** SKIP lines:  ok<TAB>name   ko<TAB>name<TAB>detail   skip<TAB>name<TAB>reason */

#ifndef HARNESS_H
# define HARNESS_H

# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <unistd.h>
# include <limits.h>
# include <stdint.h>
# include <signal.h>
# include <fcntl.h>
# include <sys/wait.h>
# include "ft_printf.h"

typedef struct s_cap
{
	char	*data;
	size_t	len;
}	t_cap;

extern int	g_pipe;

void	cap_init(const char *results, int use_pipe);
void	cap_close(void);
void	cap_start(void);
void	cap_stop(t_cap *cap);
void	cap_free(t_cap *cap);
void	verdict(const char *name, const t_cap *ours, int ours_ret,
			const t_cap *want, int want_ret);
void	say_ok(const char *name);
void	say_ko(const char *name, const char *detail);
void	say_skip(const char *name, const char *reason);

/* The same call to ft_printf and to the host printf: same text, same return value. */
# define CMPN(NAME, ...) do { \
	t_cap	ours_; \
	t_cap	host_; \
	int		ours_ret_; \
	int		host_ret_; \
	cap_start(); \
	ours_ret_ = ft_printf(__VA_ARGS__); \
	cap_stop(&ours_); \
	cap_start(); \
	host_ret_ = printf(__VA_ARGS__); \
	cap_stop(&host_); \
	verdict(NAME, &ours_, ours_ret_, &host_, host_ret_); \
	cap_free(&ours_); \
	cap_free(&host_); \
} while (0)

# define CMP(...) CMPN(#__VA_ARGS__, __VA_ARGS__)

/* The call to ft_printf must give this text and this return value. */
# define EXPECT(TEXT, RET, ...) do { \
	t_cap	ours_; \
	t_cap	want_; \
	int		ours_ret_; \
	cap_start(); \
	ours_ret_ = ft_printf(__VA_ARGS__); \
	cap_stop(&ours_); \
	want_.data = (char *)(TEXT); \
	want_.len = strlen(TEXT); \
	verdict(#__VA_ARGS__ " prints " #TEXT " and returns " #RET, \
		&ours_, ours_ret_, &want_, RET); \
	cap_free(&ours_); \
} while (0)

/* One value of a list, with the format in the name: "%d with INT_MIN". */
# define CMP1(F, V) CMPN(F " with " #V, F, V);

void	group_c(void);
void	group_s(void);
void	group_p(void);
void	group_d(void);
void	group_i(void);
void	group_u(void);
void	group_x(void);
void	group_xx(void);
void	group_percent(void);
void	group_format(void);
void	group_mixed(void);
void	group_long(void);
void	group_documented(void);
void	group_errors(void);
void	group_leak(void);

#endif
