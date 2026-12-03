/* The format string and the return value: plain text, several conversions at once,
   long outputs. Compared with the host printf. */

#include "harness.h"

void	group_format(void)
{
	CMP("");
	CMP("a");
	CMP("plain text, no conversion at all");
	CMP("a line\n");
	CMP("\n\n\n");
	CMP("tab\tseparated\tvalues");
	CMP("\xc3\xa9\xe2\x82\xac bytes above 127 in the format");
	CMP("%s", "returns the number of characters printed: ");
	CMP("%d", 0);
	CMP("%c", 'x');
	CMP("12345678901234567890123456789012345678901234567890%d", 1);
	CMP("%d12345678901234567890123456789012345678901234567890", 1);
}

#define TEN(x) x, x, x, x, x, x, x, x, x, x
#define INTS16 1, -2, 3, -4, 5, -6, 7, -8, 9, -10, 11, -12, 13, -14, 15, -16

void	group_mixed(void)
{
	char *volatile	nothing = NULL;

	CMP("%c%s%p%d%i%u%x%X%%", 'a', "b", (void *)0x10, -1, 2, 3u, 255, 255);
	CMP("%d %i %u %x %X", INT_MIN, INT_MIN, INT_MIN, INT_MIN, INT_MIN);
	CMP("%d %i %u %x %X", INT_MAX, INT_MAX, INT_MAX, INT_MAX, INT_MAX);
	CMP("%d %i %u %x %X", -1, -1, -1, -1, -1);
	CMP("%d %i %u %x %X", 0, 0, 0, 0, 0);
	CMP("%s is %d years old and has %c as initial (%x, %X, %u)", "Ada", 36, 'A',
		36, 36, 36u);
	CMP("%s%s%s%s", "a", "b", "c", nothing);
	CMP("%c%c%c%c%c%c%c%c", 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h');
	CMP("%d%d%d%d%d%d%d%d%d%d", 0, 1, 2, 3, 4, 5, 6, 7, 8, 9);
	CMP("%%%c%%%s%%%d%%%i%%%u%%%x%%%X%%", 'c', "s", 1, 2, 3u, 4, 5);
	CMP("%x%X%x%X", 0xabc, 0xabc, 0xdef, 0xdef);
	CMP("sixteen ints: %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
		INTS16);
	CMP("again, as %i: %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i", 0,
		INTS16);
	CMP("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d "
		"%d %d %d %d %d %d %d %d %d", INTS16, INTS16);
	CMP("%s %s %s %s %s %s %s %s %s %s %s %s", "1", "2", "3", "4", "5", "6",
		"7", "8", "9", "10", "11", nothing);
	CMP("%c %d %s %c %d %s %c %d %s %c %d %s %c %d %s", 'a', 1, "x", 'b', 2,
		"y", 'c', 3, "z", 'd', 4, "w", 'e', 5, "v");
	CMP("%p %p %p %p %p %p %p %p", (void *)1, (void *)2, (void *)3,
		(void *)4, (void *)5, (void *)6, (void *)7, (void *)8);
}

static char	g_text[300000];
static char	g_format[300000];

static void	fill(char *buffer, size_t length, const char *pattern)
{
	size_t	n;
	size_t	i;

	n = strlen(pattern);
	for (i = 0; i < length; i++)
		buffer[i] = pattern[i % n];
	buffer[length] = '\0';
}

/* Outputs that are longer than any buffer (a pipe holds 64 KiB, a page 4 KiB). */
void	group_long(void)
{
	char	*mega;

	fill(g_text, 70000, "abcdefghij");
	CMPN("%s of 70000 characters", "%s", g_text);
	CMPN("[%s] of 70000 characters", "[%s]", g_text);
	fill(g_text, 4096, "x");
	CMPN("%s of 4096 characters", "%s", g_text);
	fill(g_text, 4097, "y");
	CMPN("%s of 4097 characters", "%s", g_text);
	fill(g_text, 65536, "z");
	CMPN("%s of 65536 characters", "%s", g_text);
	fill(g_text, 65537, "z");
	CMPN("%s of 65537 characters", "%s", g_text);
	fill(g_text, 250000, "0123456789\n");
	CMPN("%s of 250000 characters", "%s", g_text);
	CMPN("%s twice, 500000 characters", "%s|%s", g_text, g_text);
	fill(g_format, 100000, "plain format text. ");
	CMPN("a format of 100000 characters, no conversion", g_format);
	fill(g_format, 200000, "ab%%");
	CMPN("a format of 200000 characters with %% in it", g_format);
	mega = malloc(1000001);
	fill(mega, 1000000, "0123456789abcdef");
	CMPN("%s of 1000000 characters", "%s", mega);
	CMPN("%s of 1000000 characters between two %d", "%d%s%d", 1, mega, 2);
	free(mega);
}
