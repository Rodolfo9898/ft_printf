#!/bin/bash
# Mandatory checks of ft_printf (ft_printf.pdf p.3, p.7 and p.8): the build and the
# Makefile, the library and what it may call, every conversion against the host printf,
# the return value, the cases the subject leaves open, write errors, memory. The
# project has no bonus (no bonus rule in the Makefile): there is no bonus.sh.
# Exit status: the number of failed checks.

source "$(dirname "$0")/setup.sh"

ui_section "The build (ft_printf.pdf p.3 and p.7)"
make --no-print-directory all >"$OUT/make.log" 2>&1
check $? "make builds the library"
[ -f "$LIB" ]
check $? "the library is called libftprintf.a and is at the root of the repository"
[ -f include/ft_printf.h ] && grep -Eq 'int[[:space:]]+ft_printf\(const char \*[a-z_]*, \.\.\.\);' include/ft_printf.h
check $? "the header is called ft_printf.h and holds the prototype int ft_printf(const char *, ...)"
printf '#include "ft_printf.h"\n#include "ft_printf.h"\nint main(void) { return (ft_printf("")); }\n' >"$OUT/twice.c"
cc -Wall -Wextra -Werror -I include "$OUT/twice.c" -L. -lftprintf -o "$OUT/twice" >"$OUT/twice.log" 2>&1
check $? "the header can be included twice and used alone"
ar t "$LIB" >"$OUT/members.log" 2>&1 && [ "$(grep -c '\.o$' "$OUT/members.log")" -ge 1 ]
check $? "the library is an archive made with ar (it lists its object files)"
grep -hv '^[[:space:]]*#' Makefile mk/*.mk | grep -Eq '(^|[^a-z])ar +-?rc'
check $? "the Makefile creates the library with ar"
! grep -hv '^[[:space:]]*#' Makefile mk/*.mk | grep -qi 'libtool'
check $? "libtool is not used (comments aside)"
make -q --no-print-directory all >/dev/null 2>&1
check $? "make has nothing left to do once built (no relink)"
touch "$OUT/stamp"
sleep 1
make --no-print-directory all >"$OUT/make2.log" 2>&1
[ ! "$LIB" -nt "$OUT/stamp" ] && ! grep -qE 'cc -|ar rcs' "$OUT/make2.log"
check $? "a second make neither compiles nor rebuilds the library"

ui_section "The Makefile rules: NAME, all, clean, fclean, re (ft_printf.pdf p.3 and p.7), on a copy"
if scratch_copy; then
	make -C "$SCRATCH" --no-print-directory -n re 2>/dev/null | grep -- ' -c ' >"$OUT/compile-lines.log"
	[ -s "$OUT/compile-lines.log" ] && [ -z "$(grep -vE '(^|[ ;])cc ' "$OUT/compile-lines.log")" ] \
		&& [ -z "$(grep -v -- '-Wall' "$OUT/compile-lines.log")" ] \
		&& [ -z "$(grep -v -- '-Wextra' "$OUT/compile-lines.log")" ] \
		&& [ -z "$(grep -v -- '-Werror' "$OUT/compile-lines.log")" ]
	check $? "every file is compiled with cc -Wall -Wextra -Werror"
	make -C "$SCRATCH" --no-print-directory libftprintf.a >"$SCRATCH/build.log" 2>&1 && [ -f "$SCRATCH/$LIB" ]
	check $? "make libftprintf.a (the NAME rule) builds the library, at the root"
	! grep -qE ': (warning|error):|^warning:|^error:' "$SCRATCH/build.log"
	check $? "the build from scratch prints no warning and no error"
	make -C "$SCRATCH" --no-print-directory -q libftprintf.a >/dev/null 2>&1
	check $? "make libftprintf.a has nothing left to do once built (no relink)"
	sleep 1 # make 3.81 (macOS) compares times to the second
	touch "$SCRATCH/include/ft_printf.h"
	make -C "$SCRATCH" --no-print-directory -q libftprintf.a >/dev/null 2>&1
	[ $? -ne 0 ]
	check $? "a touched header makes make rebuild (the objects depend on the headers)"
	make -C "$SCRATCH" --no-print-directory clean >"$SCRATCH/clean.log" 2>&1 && [ -f "$SCRATCH/$LIB" ] \
		&& [ ! -d "$SCRATCH/build" ] && [ -z "$(find "$SCRATCH" -name '*.o' | head -1)" ]
	check $? "make clean removes the objects and keeps the library"
	make -C "$SCRATCH" --no-print-directory fclean >"$SCRATCH/fclean.log" 2>&1 && [ ! -e "$SCRATCH/$LIB" ] \
		&& [ ! -d "$SCRATCH/build" ]
	check $? "make fclean removes the objects and the library"
	make -C "$SCRATCH" --no-print-directory clean >/dev/null 2>&1 && make -C "$SCRATCH" --no-print-directory fclean >/dev/null 2>&1
	check $? "make clean and make fclean succeed when there is nothing to remove"
	make -C "$SCRATCH" --no-print-directory all >"$SCRATCH/all.log" 2>&1 && [ -f "$SCRATCH/$LIB" ]
	check $? "make all builds the library"
	make -C "$SCRATCH" --no-print-directory re >"$SCRATCH/re.log" 2>&1 && [ -f "$SCRATCH/$LIB" ] \
		&& grep -q 'cc -' "$SCRATCH/re.log"
	check $? "make re rebuilds everything from scratch (it compiles again)"
else
	check 1 "a scratch copy of the project could not be made"
fi

ui_section "The library: what it calls, what it defines (ft_printf.pdf p.7)"
lib_names '$1=="U"{print $2}' | sort -u >"$OUT/undefined.txt"
lib_names 'NF==3&&$2~/^[TtDdBbSsRr]$/{print $3}' | sort -u >"$OUT/defined.txt"
comm -23 "$OUT/undefined.txt" "$OUT/defined.txt" >"$OUT/external.txt"
grep -qx ft_printf "$OUT/defined.txt"
check $? "libftprintf.a defines ft_printf"
BAD=$(grep -Evx 'write|malloc|free|__stack_chk_fail|__stack_chk_guard' "$OUT/external.txt" | tr '\n' ' ')
[ -z "$BAD" ]
check $? "it calls no external function but write, malloc and free (the compiler's stack protector aside)${BAD:+ (not: $BAD)}"
grep -qx write "$OUT/external.txt"
check $? "it writes with write"
GLOBALS=$(nm "$LIB" 2>/dev/null | awk 'NF==3 && $2 ~ /^[BbCcDdGg]$/ {print $3}' | tr '\n' ' ')
[ -z "$GLOBALS" ]
check $? "it has no global and no static variable (no data or bss symbol)${GLOBALS:+ (found: $GLOBALS)}"
! grep -hE '\b(printf|fprintf|sprintf|snprintf|dprintf|puts|putchar|fwrite|fputs|fflush|setvbuf)\(' sources/*.c sources/*/*.c 2>/dev/null | grep -q .
check $? "the sources call no stdio function (printf family, puts, putchar, fwrite, fflush...)"
head -1 README.md | grep -Eq '^\*This project has been created as part of the 42 curriculum by [A-Za-z0-9_-]+(, [A-Za-z0-9_-]+)*\.?\*$'
check $? "README.md starts with the italic line 'This project has been created as part of the 42 curriculum by <login>'"
grep -Eq '^#+ +Description' README.md && grep -Eq '^#+ +Instructions' README.md && grep -Eq '^#+ +Resources' README.md
check $? "README.md has the sections Description, Instructions and Resources"

ui_section "The test program"
build_tester
check $? "tests/c/ compiles and links with libftprintf.a (see $OUT/tester-build.log)"
if [ ! -x "$TESTER" ]; then
	echo "    the test program is missing: the checks of the conversions cannot run"
	ui_summary mandatory "$FAILS"
	exit "$FAILS"
fi

ui_section "%c: a single character (stdout is a file)"
run_group c file
ui_section "%s: a string, NULL included"
run_group s file
ui_section "%p: a pointer in hexadecimal"
run_group p file
ui_section "%d: a decimal number"
run_group d file
ui_section "%i: an integer in base 10"
run_group i file
ui_section "%u: an unsigned decimal number"
run_group u file
ui_section "%x: lowercase hexadecimal"
run_group x file
ui_section "%X: uppercase hexadecimal"
run_group xx file
ui_section "%%: a percent sign"
run_group percent file

ui_section "The format and the return value (the number of characters printed)"
run_group format file
run_group mixed file

ui_section "Outputs longer than any buffer (up to 1 MB, to a file)"
run_group long file

ui_section "What the subject leaves open: ft_printf's documented behaviour (README), not the host's"
run_group documented file

ui_section "Output errors: a closed stdout, a pipe with no reader, /dev/full"
run_group errors file

ui_section "The same, with stdout a pipe (a reader process empties it)"
for group in c s p d i u x xx percent format mixed long documented; do
	run_group "$group" pipe "(pipe) "
done

ui_section "Memory"
leak_check "ft_printf leaks nothing and reads no uninitialised or invalid memory" "$TESTER" leak file "$OUT/leak-results"
if [ "$LEAK_TOOL" == "valgrind" ]; then
	leak_check "every case of the suite runs without a memory error in the library" "$TESTER" all file "$OUT/leak-results-all"
else
	ui_skip "memory errors (invalid reads, uninitialised values) need valgrind, which does not run here (it is in the Docker image)"
fi

ui_section "The Norm (norminette)"
if command -v norminette >/dev/null; then
	norminette include sources >"$OUT/norm.log" 2>&1
	check $? "include/ and sources/ pass norminette"
else
	ui_skip "norminette is not installed here (pip install norminette)"
fi

ui_summary mandatory "$FAILS"
exit "$FAILS"
