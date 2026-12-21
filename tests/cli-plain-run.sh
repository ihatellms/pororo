#!/bin/sh
# --plain prints status lines and stops after --cycles work sessions.
#
# Copyright (C) 2026 mb6ockatf
#
# This file is free software; the copyright holder gives unlimited
# permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.

. "${srcdir:-.}/init.sh"

expect_status 0 "$PORORO" --plain --no-notify --no-bell \
  --work=2s --cycles=1 --format='%p %r %n/%N'
head -n 1 "$tmpdir/out" | grep '^work 00:02 1/1$' >/dev/null \
  || fail "unexpected first line: $(head -n 1 "$tmpdir/out")"
grep '^work 00:01 1/1$' "$tmpdir/out" >/dev/null || fail "no countdown line"

# --exec runs the command with the phase in the environment.
marker=$tmpdir/marker
expect_status 0 "$PORORO" --plain --no-notify --no-bell --work=1s --once \
  --exec="sh -c 'echo \"\$PORORO_PHASE:\$PORORO_NEXT\" > $marker'"
waited=0
while test ! -s "$marker" && test $waited -lt 20; do
  sleep 0.1; waited=$((waited + 1))
done
test "$(cat "$marker")" = "work:" || fail "--exec did not run as expected"
