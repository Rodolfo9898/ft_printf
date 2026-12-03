/* Capture of stdout, comparison, and the results file (see harness.h). */

#include "harness.h"

int			g_pipe;
static FILE	*g_results;
static int	g_tmp = -1;
static int	g_saved = -1;
static pid_t	g_child;

void	cap_init(const char *results, int use_pipe)
{
	FILE	*tmp;

	signal(SIGPIPE, SIG_IGN);
	g_pipe = use_pipe;
	g_results = fopen(results, "a");
	tmp = tmpfile();
	if (!g_results || !tmp)
		_exit(99);
	g_tmp = dup(fileno(tmp));
	fclose(tmp);
}

void	cap_close(void)
{
	fclose(g_results);
	close(g_tmp);
}

static void	copy_pipe_to_tmp(int from)
{
	char	buffer[4096];
	ssize_t	n;

	n = read(from, buffer, sizeof(buffer));
	while (n > 0)
	{
		if (write(g_tmp, buffer, n) != n)
			_exit(98);
		n = read(from, buffer, sizeof(buffer));
	}
	_exit(0);
}

/* From here on, what is written on fd 1 is kept. With g_pipe, fd 1 is the write end
   of a pipe and a child process empties it into the file: a pipe holds 64 KiB only. */
void	cap_start(void)
{
	int	p[2];

	fflush(stdout);
	g_saved = dup(1);
	if (!g_pipe)
	{
		dup2(g_tmp, 1);
		return ;
	}
	if (pipe(p) < 0)
		_exit(97);
	g_child = fork();
	if (g_child == 0)
	{
		close(p[1]);
		close(g_saved);
		copy_pipe_to_tmp(p[0]);
	}
	close(p[0]);
	dup2(p[1], 1);
	close(p[1]);
}

void	cap_stop(t_cap *cap)
{
	off_t	size;
	size_t	done;
	ssize_t	n;

	fflush(stdout);
	dup2(g_saved, 1);
	close(g_saved);
	if (g_pipe)
		waitpid(g_child, NULL, 0);
	size = lseek(g_tmp, 0, SEEK_END);
	lseek(g_tmp, 0, SEEK_SET);
	cap->data = malloc(size + 1);
	cap->len = size;
	done = 0;
	while (done < cap->len)
	{
		n = read(g_tmp, cap->data + done, cap->len - done);
		if (n <= 0)
			break ;
		done += n;
	}
	cap->data[done] = '\0';
	cap->len = done;
	if (ftruncate(g_tmp, 0) < 0)
		_exit(96);
	lseek(g_tmp, 0, SEEK_SET);
}

void	cap_free(t_cap *cap)
{
	free(cap->data);
	cap->data = NULL;
}

void	say_ok(const char *name)
{
	fprintf(g_results, "ok\t%s\n", name);
	fflush(g_results);
}

void	say_ko(const char *name, const char *detail)
{
	fprintf(g_results, "ko\t%s\t%s\n", name, detail);
	fflush(g_results);
}

void	say_skip(const char *name, const char *reason)
{
	fprintf(g_results, "skip\t%s\t%s\n", name, reason);
	fflush(g_results);
}

/* Up to 30 bytes of d from byte `from`, printable: the rest as \xNN. */
static void	show(char *out, const char *d, size_t len, size_t from)
{
	size_t	i;
	size_t	end;

	end = from + 30;
	if (end > len)
		end = len;
	*out++ = '"';
	for (i = from; i < end; i++)
	{
		if (d[i] >= 32 && d[i] < 127 && d[i] != '"' && d[i] != '\\')
			*out++ = d[i];
		else
			out += sprintf(out, "\\x%02x", (unsigned char)d[i]);
	}
	*out++ = '"';
	*out = '\0';
}

void	verdict(const char *name, const t_cap *ours, int ours_ret,
		const t_cap *want, int want_ret)
{
	char	detail[1024];
	char	a[200];
	char	b[200];
	size_t	at;

	if (ours->len == want->len && !memcmp(ours->data, want->data, want->len)
		&& ours_ret == want_ret)
	{
		say_ok(name);
		return ;
	}
	at = 0;
	while (at < ours->len && at < want->len && ours->data[at] == want->data[at])
		at++;
	if (at > 8)
		at -= 8;
	else
		at = 0;
	show(a, ours->data, ours->len, at);
	show(b, want->data, want->len, at);
	snprintf(detail, sizeof(detail),
		"got %zu bytes, returned %d, from byte %zu: %s / expected %zu bytes, returned %d: %s",
		ours->len, ours_ret, at, a, want->len, want_ret, b);
	say_ko(name, detail);
}
