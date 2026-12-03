/* What the subject leaves open, and the failures of write(). The host printf is not
   the oracle here: the platforms disagree (or the call is undefined), so each case
   states the text it expects and where that comes from. */

#include "harness.h"

/* The subject: "%p The void * pointer argument has to be printed in hexadecimal
   format". It says nothing of NULL. The README of ft_printf: NULL prints what the
   host printf prints, "0x0" on macOS and "(nil)" on glibc (NULL_PTR_STR). */
static void	null_pointer(void)
{
	t_cap	ours;
	t_cap	host;
	int		ours_ret;
	int		host_ret;
	int		is_spelling;

	cap_start();
	ours_ret = ft_printf("%p", (void *)0);
	cap_stop(&ours);
	cap_start();
	host_ret = printf("%p", (void *)0);
	cap_stop(&host);
	is_spelling = (ours.len == 3 && !memcmp(ours.data, "0x0", 3))
		|| (ours.len == 5 && !memcmp(ours.data, "(nil)", 5));
	if (is_spelling && ours_ret == (int)ours.len)
		say_ok("%p of NULL prints 0x0 or (nil), and returns its length");
	else
		say_ko("%p of NULL prints 0x0 or (nil), and returns its length",
			"neither 0x0 nor (nil), or a wrong return value");
	verdict("%p of NULL prints what this platform's printf prints (README)",
		&ours, ours_ret, &host, host_ret);
	cap_free(&ours);
	cap_free(&host);
	CMP("[%p]", (void *)0);
	CMP("%p|%p", (void *)0, (void *)0);
	CMP("%p %s", (void *)0, "after");
}

/* Not in the subject (the mandatory part has no flag, no width, no precision) and
   undefined for several of them on one platform or the other: what ft_printf does,
   as its README says, is to print the text as it is and to read no argument. */
static void	flags_not_implemented(void)
{
	EXPECT("%5d", 3, "%5d", 42);
	EXPECT("%-5d|", 5, "%-5d|", 42);
	EXPECT("%05d", 4, "%05d", 42);
	EXPECT("%.3s", 4, "%.3s", "abcdef");
	EXPECT("%#x", 3, "%#x", 255);
	EXPECT("% d", 3, "% d", 42);
	EXPECT("%+d", 3, "%+d", 42);
	EXPECT("%10s|", 5, "%10s|", "abc");
	EXPECT("%ld", 3, "%ld", 42L);
	EXPECT("%5d1", 4, "%5d%d", 1, 7);
}

static void	unknown_specifiers(void)
{
	EXPECT("%y", 2, "%y");
	EXPECT("%z|", 3, "%z|");
	EXPECT("%y7", 3, "%y%d", 7);
	EXPECT("a%kb", 4, "a%kb");
	EXPECT("%%y", 3, "%%%y");
	EXPECT("%\xc3", 2, "%\xc3");
}

/* A '%' alone at the end, or followed only by flags or a width: the call returns -1
   and prints nothing at all, not even what came before (README, as glibc does).
   A NULL format returns -1 too. */
static void	bad_formats(void)
{
	const char *volatile	nothing = NULL;

	EXPECT("", -1, "%");
	EXPECT("", -1, "abc%");
	EXPECT("", -1, "abc%5");
	EXPECT("", -1, "abc%-");
	EXPECT("", -1, "%d%", 1);
	EXPECT("", -1, "%%%");
	EXPECT("", -1, "a%%b%");
	EXPECT("", -1, nothing);
}

/* "%5%": the subject lists only "%%". With a width or flags between, the platforms
   differ (a width on the host, which pads); ft_printf prints a single '%' (README). */
static void	flagged_percent(void)
{
	EXPECT("%", 1, "%5%");
	EXPECT("%", 1, "%-5%");
	EXPECT("%", 1, "%05%");
	EXPECT("a%b", 3, "a%.2%b");
}

void	group_documented(void)
{
	null_pointer();
	flags_not_implemented();
	unknown_specifiers();
	bad_formats();
	flagged_percent();
}

static char	g_big[200000];

static void	expect_failure(const char *what)
{
	char	name[200];
	char	detail[200];
	int		r1;
	int		r2;
	int		r3;
	int		r4;

	r1 = ft_printf("hello");
	r2 = ft_printf("%d", 42);
	r3 = ft_printf("a%sb", "x");
	r4 = ft_printf("%c", 'x');
	snprintf(name, sizeof(name), "%s: ft_printf returns -1 for hello, %%d, %%s, %%c",
		what);
	if (r1 == -1 && r2 == -1 && r3 == -1 && r4 == -1)
		say_ok(name);
	else
	{
		snprintf(detail, sizeof(detail), "returned %d, %d, %d, %d: expected -1 each",
			r1, r2, r3, r4);
		say_ko(name, detail);
	}
	r1 = ft_printf("%s", g_big);
	snprintf(name, sizeof(name), "%s: ft_printf returns -1 for a long string", what);
	if (r1 == -1)
		say_ok(name);
	else
		say_ko(name, "expected -1");
}

/* The subject: ft_printf mimics printf, which returns a negative value on an output
   error. ft_printf returns -1 (README). Three ways for write() to fail: a closed
   stdout (EBADF), a pipe nobody reads (EPIPE, SIGPIPE ignored) and a full disk
   (ENOSPC, /dev/full: Linux only). */
void	group_errors(void)
{
	int	saved;
	int	p[2];
	int	full;

	memset(g_big, 'x', sizeof(g_big) - 1);
	saved = dup(1);
	if (pipe(p) == 0)
	{
		close(p[0]);
		dup2(p[1], 1);
		close(p[1]);
		expect_failure("a pipe with no reader");
		dup2(saved, 1);
	}
	full = open("/dev/full", O_WRONLY);
	if (full >= 0)
	{
		dup2(full, 1);
		close(full);
		expect_failure("/dev/full");
		dup2(saved, 1);
	}
	else
		say_skip("/dev/full: ft_printf returns -1", "this system has no /dev/full");
	close(1);
	expect_failure("a closed stdout");
	dup2(saved, 1);
	close(saved);
}

/* The calls of a run under a leak checker: stdout goes where the caller sends it. */
void	group_leak(void)
{
	char	*volatile	nothing = NULL;

	ft_printf("%c%s%p%d%i%u%x%X%%\n", 'a', "text", (void *)&g_big, INT_MIN, 7, 3u,
		255, 255);
	ft_printf("%s %p %c|\n", nothing, (void *)0, 0);
	ft_printf("%d %u %x\n", INT_MAX, UINT_MAX, UINT_MAX);
	ft_printf("%5d %y %5%\n", 1);
	ft_printf("a%");
	ft_printf(NULL);
	memset(g_big, 'z', 100000);
	g_big[100000] = '\0';
	ft_printf("%s\n", g_big);
}
