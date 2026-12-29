#!/bin/sh
set -eu

fail()
{
	echo "portable utilities test: $1" >&2
	exit 1
}

temporary_directory=$(mktemp -d)
trap 'rm -rf "$temporary_directory"' EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM

compare_getopt()
{
	actual=$(./getopt_host "$@")
	expected=$(/usr/bin/getopt "$@")
	[ "$actual" = "$expected" ] || fail "getopt differential: $*"
}

compare_getopt 'ab:c' -a -b value operand
compare_getopt 'ab:' -abvalue tail
compare_getopt 'a' -- -a operand
compare_getopt 'ab:' operand
compare_getopt 'a' - tail
compare_getopt 'a-' -a tail
if output=$(./getopt_host 'ab:' -z 2>&1); then
	fail "getopt accepts an unknown option"
fi
case "$output" in
*"option z is invalid"*" --"*) ;;
*) fail "getopt unknown-option result" ;;
esac
if output=$(./getopt_host 'ab:' -b 2>&1); then
	fail "getopt accepts a missing option argument"
fi
case "$output" in
*"option b requires an argument"*" --"*) ;;
*) fail "getopt missing-argument result" ;;
esac
if output=$(./getopt_host 'a' --a tail 2>&1); then
	fail "getopt accepts an unsupported long option"
fi
case "$output" in
*"option --a is invalid"*" -- tail"*) ;;
*) fail "getopt long-option result" ;;
esac
case "$output" in
*" -a"*) fail "getopt partially parses an unsupported long option" ;;
esac

status=0
./getopt_host 'a' --bad -a tail >"$temporary_directory/getopt.out" \
    2>"$temporary_directory/getopt.err" || status=$?
[ "$status" -eq 1 ] || fail "getopt accepts an unsupported long option"
[ "$(cat "$temporary_directory/getopt.out")" = " -a -- tail" ] ||
	fail "getopt does not resume after an unsupported long option"
grep -Fq "option --bad is invalid" "$temporary_directory/getopt.err" ||
	fail "getopt long-option diagnostic"

output=$(./getopt_host 'b:' -b --bad tail)
[ "$output" = " -b --bad -- tail" ] ||
	fail "getopt rejects a double-dash option argument"

status=0
./getopt_host 'a' --- tail >"$temporary_directory/getopt.out" \
    2>"$temporary_directory/getopt.err" || status=$?
[ "$status" -eq 1 ] || fail "getopt accepts a triple-dash token"
[ "$(cat "$temporary_directory/getopt.out")" = " -- tail" ] ||
	fail "getopt partially parses a triple-dash token"

output=$(./yes_host one two | head -n 3)
expected='one two
one two
one two'
[ "$output" = "$expected" ] || fail "yes output"

./fixture_writer
printf '\000abc\000hello world\000' > regular.bin
output=$(./strings_host regular.bin)
[ "$output" = "hello world" ] || fail "strings default minimum"
output=$(./strings_host -n 3 regular.bin)
expected='abc
hello world'
[ "$output" = "$expected" ] || fail "strings selected minimum"
output=$(./strings_host raw.aout)
expected='TEXT
DATA'
[ "$output" = "$expected" ] || fail "strings raw a.out range"
dd if=raw.aout of=raw-truncated.aout bs=1 count=35 2>/dev/null
if output=$(./strings_host raw-truncated.aout 2>&1); then
	fail "strings accepts a truncated raw a.out"
fi
case "$output" in
*"truncated a.out"*) ;;
*) fail "strings truncated a.out diagnostic" ;;
esac
if output=$(./strings_host packed.aout 2>&1); then
	fail "strings accepts packed a.out as expanded data"
fi
case "$output" in
*"packed a.out requires -a"*) ;;
*) fail "strings packed a.out diagnostic" ;;
esac
output=$(./strings_host -a packed.aout)
case "$output" in
*PACKEDBYTES*) ;;
*) fail "strings packed container scan" ;;
esac

output=$(./users_host users.utmp)
[ "$output" = "alice bob" ] || fail "users sorting and deduplication"
if output=$(./users_host users-overflow.utmp 2>&1); then
	fail "users accepts an over-capacity input"
fi
case "$output" in
*"too many distinct users"*) ;;
*) fail "users capacity diagnostic" ;;
esac

# The operand cases run unprivileged: the owner stays the caller, and the
# group is a supplementary one where chgrp(1) accepts it, so that a parse
# that drops the group is visible in the listing.
programs=$(pwd)
cd "$temporary_directory"
user_id=$(id -u)
user_name=$(id -un)
: >owned
: >probe
# The listing is split into words on purpose.
# shellcheck disable=SC2046
set -- $(ls -ldn owned)
first_group=$4
other_group=$first_group
for group_id in $(id -G); do
	if [ "$group_id" != "$first_group" ] &&
	    chgrp "$group_id" probe 2>/dev/null; then
		other_group=$group_id
		break
	fi
done

expect_owner()
{
	operand=$1
	want_group=$2
	chgrp "$first_group" owned
	"$programs/chown_host" "$operand" owned ||
		fail "chown rejects $operand"
	# shellcheck disable=SC2046
	set -- $(ls -ldn owned)
	[ "$3 $4" = "$user_id $want_group" ] ||
		fail "chown $operand left owner $3 group $4"
}

expect_owner "$user_id:$other_group" "$other_group"
expect_owner "$user_name:$other_group" "$other_group"
expect_owner "$user_id.$other_group" "$other_group"
expect_owner "$user_name" "$first_group"
# shellcheck disable=SC2046
set -- $(ls -ld probe)
expect_owner "$user_name:$4" "$other_group"

# An empty owner or an empty group is an unknown name. The diagnostic is
# part of the check: an empty owner read as uid 0 also fails for an
# unprivileged caller, with a permission error.
expect_refusal()
{
	operand=$1
	diagnostic=$2
	chgrp "$first_group" owned
	status=0
	message=$("$programs/chown_host" "$operand" owned 2>&1) || status=$?
	[ "$status" -ne 0 ] || fail "chown accepts '$operand'"
	case "$message" in
	*"$diagnostic"*) ;;
	*) fail "chown '$operand' reports: $message" ;;
	esac
	# shellcheck disable=SC2046
	set -- $(ls -ldn owned)
	[ "$3 $4" = "$user_id $first_group" ] ||
		fail "chown '$operand' left owner $3 group $4"
}

expect_refusal ":$other_group" "unknown user id"
expect_refusal ".$other_group" "unknown user id"
expect_refusal "" "unknown user id"
expect_refusal ":" "unknown group"
expect_refusal "." "unknown group"
expect_refusal "$user_name:" "unknown group"
expect_refusal "$user_id." "unknown group"

# rm runs with a non-terminal standard input, which implies -f, so each case
# checks the file and not the status alone.
: >./-x
"$programs/rm_host" -- -x </dev/null || fail "rm rejects --"
[ ! -e ./-x ] || fail "rm -- left its operand"
: >./--
"$programs/rm_host" -f -- -- </dev/null || fail "rm rejects a second --"
[ ! -e ./-- ] || fail "rm -- took a later -- as an option"
: >./-f
"$programs/rm_host" - -f </dev/null || fail "rm rejects a lone -"
[ ! -e ./-f ] || fail "rm - no longer ends the options"
if "$programs/rm_host" --x </dev/null 2>/dev/null; then
	fail "rm accepts an unknown -- option"
fi

: >./-source
"$programs/mv_host" -- -source -moved </dev/null || fail "mv rejects --"
[ -f ./-moved ] && [ ! -e ./-source ] || fail "mv -- did not move"
: >./--
"$programs/mv_host" -f -- -- renamed </dev/null || fail "mv rejects a second --"
[ -f renamed ] || fail "mv -- took a later -- as an option"
"$programs/mv_host" - -moved -again </dev/null || fail "mv rejects a lone -"
[ -f ./-again ] || fail "mv - no longer ends the options"
if "$programs/mv_host" --x renamed other </dev/null 2>/dev/null; then
	fail "mv accepts an unknown -- option"
fi
cd "$programs"

# Only the -p case uses a relative path (run from the temporary directory):
# the inherited -p loop calls stat("") for a leading slash. The other mkdir
# cases use the absolute $temporary_directory path.
mkdir_binary=$PWD/mkdir_host

mode_of()
{
	stat -c %a "$1" 2>/dev/null || stat -f %Lp "$1"
}

./mkdir_host -m 0700 "$temporary_directory/mode-owner" ||
	fail "mkdir -m rejects octal 0700"
[ "$(mode_of "$temporary_directory/mode-owner")" = 700 ] ||
	fail "mkdir -m does not set the octal mode"
(umask 077 && ./mkdir_host -m 755 "$temporary_directory/mode-umask") ||
	fail "mkdir -m fails under umask 077"
[ "$(mode_of "$temporary_directory/mode-umask")" = 755 ] ||
	fail "mkdir -m is masked by the umask"
(cd "$temporary_directory" && "$mkdir_binary" -p -m 750 mode-parent/leaf) ||
	fail "mkdir -p -m fails"
[ "$(mode_of "$temporary_directory/mode-parent/leaf")" = 750 ] ||
	fail "mkdir -p -m does not set the final directory"
for mode in 888 10000 77777 rwx u+x ''; do
	target=$temporary_directory/mode-refused
	status=0
	./mkdir_host -m "$mode" "$target" \
	    >/dev/null 2>"$temporary_directory/mkdir.err" || status=$?
	[ "$status" -eq 1 ] || fail "mkdir accepts mode '$mode'"
	[ ! -e "$target" ] || fail "mkdir creates before refusing mode '$mode'"
	grep -Fq "invalid file mode" "$temporary_directory/mkdir.err" ||
		fail "mkdir invalid-mode diagnostic for '$mode'"
done

echo "portable utility tests passed"
