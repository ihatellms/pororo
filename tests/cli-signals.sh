#!/bin/sh
# SIGUSR2 skips a phase, SIGUSR1 pauses, SIGTERM quits cleanly.
#
# Copyright (C) 2026 mb6ockatf
#
# This file is free software; the copyright holder gives unlimited
# permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.

. "${srcdir:-.}/init.sh"

"$PORORO" --plain --no-notify --no-bell --work=1h --short-break=1h \
  --format='%p %s' >"$tmpdir/out" 2>"$tmpdir/err" &
pid=$!

# wait_for LINE: wait up to 5 seconds for LINE to appear in the output.
wait_for ()
{
  tries=0
  until grep -x "$1" "$tmpdir/out" >/dev/null; do
    tries=$((tries + 1))
    test $tries -le 50 || { kill $pid; fail "never printed '$1'"; }
    sleep 0.1
  done
}

wait_for 'work running'
kill -USR1 $pid
wait_for 'work paused'
kill -USR1 $pid
kill -USR2 $pid
wait_for 'short-break running'
kill -TERM $pid
wait $pid
status=$?
test $status -eq 0 || fail "SIGTERM exit status $status"
