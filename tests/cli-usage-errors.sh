#!/bin/sh
# Invalid usage exits with status 1 and a hint to use --help.
#
# Copyright (C) 2026 mb6ockatf
#
# This file is free software; the copyright holder gives unlimited
# permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.

. "${srcdir:-.}/init.sh"

expect_status 1 "$PORORO" --no-such-option
grep "Try 'pororo --help'" "$tmpdir/err" >/dev/null || fail "no --help hint"

expect_status 1 "$PORORO" --work=soon
grep "invalid duration 'soon'" "$tmpdir/err" >/dev/null \
  || fail "no duration message"

expect_status 1 "$PORORO" --format='%z'
expect_status 1 "$PORORO" --interval=0
expect_status 1 "$PORORO" stray-operand
