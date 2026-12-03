/* The test program of ft_printf: ./tester GROUP MODE RESULTS
   GROUP: c s p d i u x xx percent format mixed long documented errors, all, or leak
   MODE: file (stdout is a file) or pipe (stdout is a pipe read by a child)
   RESULTS: the file the verdicts are appended to (see harness.h). */

#include "harness.h"

typedef struct s_group
{
	const char	*name;
	void		(*run)(void);
}	t_group;

static const t_group	g_groups[] = {
	{"c", group_c}, {"s", group_s}, {"p", group_p}, {"d", group_d},
	{"i", group_i}, {"u", group_u}, {"x", group_x}, {"xx", group_xx},
	{"percent", group_percent}, {"format", group_format},
	{"mixed", group_mixed}, {"long", group_long},
	{"documented", group_documented}, {"errors", group_errors},
	{NULL, NULL}
};

int	main(int argc, char **argv)
{
	int	i;
	int	found;

	if (argc != 4)
		return (2);
	cap_init(argv[3], strcmp(argv[2], "pipe") == 0);
	if (strcmp(argv[1], "leak") == 0)
		group_leak();
	found = 0;
	for (i = 0; g_groups[i].name; i++)
	{
		if (strcmp(argv[1], "all") == 0 || strcmp(argv[1], g_groups[i].name) == 0)
		{
			g_groups[i].run();
			found = 1;
		}
	}
	cap_close();
	return (found || strcmp(argv[1], "leak") == 0 ? 0 : 2);
}
