/* One group per conversion of the subject: %c %s %p %d %i %u %x %X %%.
   Every case is compared with the host printf: text and return value. */

#include "harness.h"

#define INTS(M, F) \
	M(F, INT_MIN) M(F, -2147483647) M(F, INT_MAX) M(F, 2147483646) M(F, 0) \
	M(F, 1) M(F, -1) M(F, 9) M(F, 10) M(F, -10) M(F, 99) M(F, 100) M(F, 101) \
	M(F, 999) M(F, 1000) M(F, 42) M(F, -42) M(F, 12345) M(F, -12345) \
	M(F, 123456789) M(F, -123456789) M(F, 65535) M(F, 65536) M(F, 1000000000) \
	M(F, -1000000000) M(F, 2000000000)

#define UNSIGNEDS(M, F) \
	M(F, 0) M(F, 1) M(F, 9) M(F, 10) M(F, 99) M(F, 100) M(F, UINT_MAX) \
	M(F, 4294967295u) M(F, 2147483647u) M(F, 2147483648u) M(F, 3000000000u) \
	M(F, 4294967294u) M(F, 1000000000u) M(F, 12345u) M(F, INT_MAX) \
	M(F, INT_MIN) M(F, -1) M(F, -42) M(F, -2147483647)

#define HEXES(M, F) \
	M(F, 0) M(F, 1) M(F, 9) M(F, 10) M(F, 15) M(F, 16) M(F, 255) M(F, 256) \
	M(F, 4095) M(F, 4096) M(F, 65535) M(F, 0xdeadbeef) M(F, 0x7fffffff) \
	M(F, 0x80000000) M(F, UINT_MAX) M(F, INT_MAX) M(F, INT_MIN) M(F, -1) \
	M(F, 0xabcdef) M(F, 0x12345678) M(F, 0xCAFEBABE) M(F, 0x0a0b0c0d) \
	M(F, 0xF0000000) M(F, 0x10000000)

void	group_c(void)
{
	CMP1("%c", 'a') CMP1("%c", 'A') CMP1("%c", '0') CMP1("%c", ' ')
	CMP1("%c", '%') CMP1("%c", '\n') CMP1("%c", '\t') CMP1("%c", '\\')
	CMP1("%c", 127) CMP1("%c", 126) CMP1("%c", 1) CMP1("%c", 31)
	CMP1("%c", 0) CMP1("%c", 128) CMP1("%c", 200) CMP1("%c", 255)
	CMP1("%c", -1) CMP1("%c", 321)
	CMP("%c%c%c", 'a', 0, 'b');
	CMP("[%c]", 0);
	CMP("%c%c", 0, 0);
	CMP("%c%c%c%c", 128, 129, 254, 255);
	CMP("a%cb%cc", 'X', 'Y');
}

void	group_s(void)
{
	char *volatile	nothing = NULL;
	char			*utf8 = "h\xc3\xa9llo \xe2\x82\xac \xf0\x9f\x98\x80";

	CMP("%s", "");
	CMP("%s", "a");
	CMP("%s", "hello");
	CMP("%s", "hello world");
	CMP("%s", "tab\there\nand a newline");
	CMP("%s", "\x01\x02\x7f");
	CMP("%s", "\xff\xfe\x80");
	CMP("%s", utf8);
	CMP("%s", nothing);
	CMP("[%s]", nothing);
	CMP("%s%s", nothing, nothing);
	CMP("[%s]", "");
	CMP("%s%s%s", "a", "", "b");
	CMP("%s %s", "hello", "world");
	CMP("<%s>", "%");
	CMP("<%s>", "%%");
	CMP("%s", "%d %s %c %p %x");
	CMP("%s", "100%");
	CMP("%s", "50% off, %s, %5d, %-3c");
	CMP("%s", "%");
	CMP("a%sb", "-");
	CMP("%s", "a string with 40 characters in it, ok?");
}

void	group_p(void)
{
	int			local;
	static int	global;
	void		*heap;

	heap = malloc(16);
	CMP("%p", (void *)1);
	CMP("%p", (void *)0xa);
	CMP("%p", (void *)0x10);
	CMP("%p", (void *)0xff);
	CMP("%p", (void *)0x1000);
	CMP("%p", (void *)0xdeadbeef);
	CMP("%p", (void *)0x7fffffffffff);
	CMP("%p", (void *)0x123456789abcdef);
	CMP("%p", (void *)LONG_MAX);
	CMP("%p", (void *)LONG_MIN);
	CMP("%p", (void *)-1);
	CMP("%p", (void *)ULONG_MAX);
	CMP("%p", (void *)UINT_MAX);
	CMP("%p", (void *)INT_MAX);
	CMP("%p", &local);
	CMP("%p", &global);
	CMP("%p", heap);
	CMP("%p", "a string literal");
	CMP("[%p]", &local);
	CMP("%p %p", &local, &global);
	CMP("%p%p", heap, heap);
	CMP("%p and %s", &global, "text");
	free(heap);
}

void	group_d(void)
{
	INTS(CMP1, "%d")
	CMP("%d%d", 1, 2);
	CMP("%d,%d,%d", INT_MIN, 0, INT_MAX);
	CMP("a%db", 5);
	CMP("%d%%", 50);
	CMP("%d", (int)UINT_MAX);
}

void	group_i(void)
{
	INTS(CMP1, "%i")
	CMP("%i%i", 1, 2);
	CMP("%i %d", -7, -7);
	CMP("a%ib", 5);
}

void	group_u(void)
{
	UNSIGNEDS(CMP1, "%u")
	CMP("%u %u", 1u, 2u);
	CMP("a%ub", 5u);
	CMP("%u%%", 50u);
}

void	group_x(void)
{
	HEXES(CMP1, "%x")
	CMP("%x %x", 10, 11);
	CMP("0x%x", 255);
	CMP("a%xb", 255);
}

void	group_xx(void)
{
	HEXES(CMP1, "%X")
	CMP("%X %X", 10, 11);
	CMP("0x%X", 255);
	CMP("%x%X", 0xabc, 0xabc);
}

void	group_percent(void)
{
	CMP("%%");
	CMP("%%%%");
	CMP("%%%%%%");
	CMP("%%d");
	CMP("%%s %%c %%p");
	CMP("100%%");
	CMP("%%%d%%", 7);
	CMP("a%%b");
	CMP("%%%c%%", 'x');
	CMP("%c%%%c", 'a', 'b');
	CMP("%s%%%s", "left", "right");
	CMP("%%%%d%d", 1);
}
