#!/bin/bash
# Shared helpers, sourced by tests/mandatory.sh. Run from the root of the repository
# (make docker-mandatory does it in the image). Logs and the test program go to test_out/.
#
# The oracle is the host printf: tests/c/tester (compiled here, linked with
# libftprintf.a) calls ft_printf and printf with the same arguments, with stdout sent
# to a file and, in a second pass, to a pipe, and compares the bytes and the return
# value. It writes one verdict per case to a results file; run_group turns each into a
# PASS, FAIL or SKIP line. What the platforms disagree on is not compared with the host
# (see tests/c/cases_special.c and the README, "Tests").
#
# These scripts run on Linux and on macOS, with its bash 3.2 and BSD commands.
# Bytes, not characters: BSD sed and grep refuse invalid UTF-8 in a UTF-8 locale.
. "$(dirname "${BASH_SOURCE[0]}")/ui.sh"

export LC_ALL=C

OUT=test_out
FAILS=0
LIB=libftprintf.a
TESTER=$OUT/tester
mkdir -p "$OUT"

check() { # $1 = condition result (0 = ok), $2 = description
	if [ "$1" -eq 0 ]; then
		ui_pass "$2"
	else
		ui_fail "$2"
		FAILS=$((FAILS + 1))
	fi
}

run_limited() { # $1 = seconds, the rest = the command: killed (status 137) if it takes longer
	local seconds=$1 pid watchdog code
	shift
	# <&0: a background command would otherwise read /dev/null instead of our stdin.
	"$@" <&0 &
	pid=$!
	(sleep "$seconds"; kill -9 "$pid") >/dev/null 2>&1 &
	watchdog=$!
	wait "$pid" 2>/dev/null
	code=$?
	kill "$watchdog" 2>/dev/null
	wait "$watchdog" 2>/dev/null
	return "$code"
}

# A scratch copy of what make needs, for the checks that run clean, fclean and re: they
# must not touch the build of the project.
SCRATCH=
cleanup() { [ -z "$SCRATCH" ] || rm -rf "$SCRATCH"; }
trap cleanup EXIT
scratch_copy() {
	SCRATCH=$(mktemp -d "${TMPDIR:-/tmp}/ft_printf_scratch.XXXXXX") || return 1
	cp -R Makefile mk include sources "$SCRATCH"/
}

# What the library defines and needs, as plain names (the '_' that macOS puts in front
# of every C symbol is taken off).
lib_names() { # $1 = nm filter (awk condition on $1 and $2), prints $2 ($3 for defined symbols)
	nm "$LIB" 2>/dev/null | awk "$1" | sed 's/^_//'
}

# Builds the library, then the test program from tests/c/. Returns 1 when one fails.
build_tester() {
	make --no-print-directory all >"$OUT/make.log" 2>&1 || return 1
	cc -Wall -Wextra -Werror -Wno-format -Wno-format-security -Wno-format-extra-args \
		-fno-builtin -I include -I tests/c tests/c/*.c -L. -lftprintf -o "$TESTER" \
		>"$OUT/tester-build.log" 2>&1
}

# Runs the test program on one group of cases ($1) with stdout as a file or a pipe ($2),
# and prints one line per verdict. $3 is put in front of every description.
run_group() {
	local group=$1 mode=$2 prefix=${3:-} verdict desc detail code results="$OUT/results-$1-$2"
	rm -f "$results"
	run_limited 120 "$TESTER" "$group" "$mode" "$results" </dev/null >/dev/null 2>"$OUT/tester-$group-$mode.err"
	code=$?
	if [ -f "$results" ]; then
		while IFS=$'\t' read -r verdict desc detail; do
			case "$verdict" in
			ok) check 0 "$prefix$desc" ;;
			ko)
				check 1 "$prefix$desc"
				printf '        %s\n' "$detail"
				;;
			skip) ui_skip "$prefix$desc ($detail)" ;;
			esac
		done <"$results"
	fi
	[ "$code" -eq 0 ] && [ -s "$results" ]
	check $? "the test program of the group $group ($mode) gives its verdicts and ends normally (status $code: 137 is a hang, 128 and more a signal)"
}

# The leak tool: valgrind where it works (Linux, the Docker image), else the leaks tool
# of macOS. Valgrind can be installed on a Mac and still not run there: hence the probe.
LEAK_TOOL=
if command -v valgrind >/dev/null && { valgrind -q /bin/echo; } >/dev/null 2>&1; then
	LEAK_TOOL=valgrind
elif command -v leaks >/dev/null; then
	LEAK_TOOL=leaks
fi

leak_check() { # $1 = description, the rest = the command (stdout goes to /dev/null)
	local desc=$1
	shift
	case "$LEAK_TOOL" in
	valgrind)
		valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all \
			--error-exitcode=42 --log-file="$OUT/leaks.log" "$@" </dev/null >/dev/null 2>&1
		[ $? -ne 42 ] && grep -q "ERROR SUMMARY: 0 errors" "$OUT/leaks.log" \
			&& grep -qE "in use at exit: 0 bytes|no leaks are possible" "$OUT/leaks.log"
		check $? "$desc (valgrind)"
		;;
	leaks)
		leaks --atExit -- "$@" </dev/null >"$OUT/leaks.log" 2>&1
		grep -q "0 leaks for 0 total leaked bytes" "$OUT/leaks.log"
		check $? "$desc (leaks)"
		;;
	*) ui_skip "$desc: neither valgrind nor leaks runs here (valgrind is in the Docker image)" ;;
	esac
}
