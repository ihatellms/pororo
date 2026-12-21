## Process this file with automake to produce Makefile.in.
##
## Copyright (C) 2026 mb6ockatf
##
## This file is free software; the copyright holder gives unlimited
## permission to copy and/or distribute it, with or without
## modifications, as long as this notice is preserved.

CLI_TESTS = \
	cli-help.sh \
	cli-usage-errors.sh \
	cli-plain-run.sh \
	cli-signals.sh

TESTS = $(CLI_TESTS)
check_PROGRAMS =

if HAVE_GTEST
check_PROGRAMS += unit-tests
TESTS += unit-tests
endif

unit_tests_SOURCES = \
	controller_test.cpp \
	duration_test.cpp \
	format_test.cpp \
	options_test.cpp \
	schedule_test.cpp \
	spawn_test.cpp \
	timer_test.cpp
unit_tests_CPPFLAGS = -I$(top_srcdir)/src
unit_tests_CXXFLAGS = $(WARN_CXXFLAGS) $(GTEST_CFLAGS) -pthread
unit_tests_LDADD = $(top_builddir)/src/libcore.a $(GTEST_LIBS)
unit_tests_LDFLAGS = -pthread

# The shell tests find the program through PORORO.
AM_TESTS_ENVIRONMENT = PORORO='$(top_builddir)/src/pororo'; export PORORO;

EXTRA_DIST = $(CLI_TESTS) init.sh
