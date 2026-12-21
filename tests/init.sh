# Shared setup for the pororo command-line tests.
#
# Copyright (C) 2026 mb6ockatf
#
# This file is free software; the copyright holder gives unlimited
# permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.

: "${PORORO:=../src/pororo}"
# Keep the tests away from the user's desktop.
unset DBUS_SESSION_BUS_ADDRESS DISPLAY WINDOWID
export LC_ALL=C

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/pororo-test.XXXXXX") || exit 99
trap 'rm -rf "$tmpdir"' EXIT

fail () { echo "FAIL: $*" >&2; exit 1; }

# expect_status STATUS COMMAND...: run COMMAND and check its exit status.
expect_status ()
{
  want=$1; shift
  "$@" >"$tmpdir/out" 2>"$tmpdir/err"
  got=$?
  test "$got" -eq "$want" || fail "'$*' exited $got, expected $want"
}
