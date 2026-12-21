#!/bin/sh
# --help and --version follow the GNU Coding Standards.
#
# Copyright (C) 2026 mb6ockatf
#
# This file is free software; the copyright holder gives unlimited
# permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.

. "${srcdir:-.}/init.sh"

expect_status 0 "$PORORO" --help
grep '^Usage: pororo \[OPTION\]\.\.\.' "$tmpdir/out" >/dev/null || fail "no usage line"
for option in --work --short-break --long-break --interval --cycles --once \
    --start-with --label --wait --auto-start --notify --no-notify --urgency \
    --notify-timeout --no-focus-action --bell --no-bell --exec --plain \
    --format --tick --color --compact --help --version; do
  grep -e "$option" "$tmpdir/out" >/dev/null || fail "--help lacks $option"
done
test ! -s "$tmpdir/err" || fail "--help wrote to stderr"

expect_status 0 "$PORORO" --version
head -n 1 "$tmpdir/out" | grep '^pororo (pororo) [0-9]' >/dev/null \
  || fail "bad --version first line"
grep 'GPLv3+' "$tmpdir/out" >/dev/null || fail "--version lacks license"
