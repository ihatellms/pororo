# Process this file with autoconf to produce a configure script.
#
# Copyright (C) 2026 mb6ockatf
#
# This file is free software; the copyright holder gives unlimited
# permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.

AC_PREREQ([2.71])
AC_INIT([pororo], [0.3], [mdddmmmm@outlook.com])
AC_CONFIG_SRCDIR([src/main.cpp])
AC_CONFIG_AUX_DIR([build-aux])
AC_CONFIG_MACRO_DIRS([m4])
AC_CONFIG_HEADERS([config.h])
AM_INIT_AUTOMAKE([gnits subdir-objects -Wall -Werror])

AC_PROG_CXX
AC_PROG_RANLIB
AM_PROG_AR
AC_LANG([C++])
AX_CXX_COMPILE_STDCXX([20], [noext], [mandatory])
PKG_PROG_PKG_CONFIG
AC_CHECK_FUNCS([pipe2])

PKG_CHECK_MODULES([NCURSES], [ncursesw])

# Desktop notifications over D-Bus (org.freedesktop.Notifications).
AC_ARG_WITH([notify],
  [AS_HELP_STRING([--without-notify],
    [build without desktop notifications (no GIO dependency)])],
  [], [with_notify=check])
have_gio=no
AS_IF([test "x$with_notify" != xno],
  [PKG_CHECK_MODULES([GIO], [gio-2.0],
    [have_gio=yes
     AC_DEFINE([HAVE_GIO], [1], [Define to 1 to send desktop notifications.])],
    [AS_IF([test "x$with_notify" = xyes],
       [AC_MSG_ERROR([--with-notify given but gio-2.0 was not found])])])])
AM_CONDITIONAL([HAVE_GIO], [test "x$have_gio" = xyes])

# X11 support: the "Open" notification action focuses the terminal window.
AC_ARG_WITH([x],
  [AS_HELP_STRING([--without-x],
    [build without X11 window focusing (no XCB dependency)])],
  [], [with_x=check])
have_xcb=no
AS_IF([test "x$with_x" != xno],
  [PKG_CHECK_MODULES([XCB], [xcb],
    [have_xcb=yes
     AC_DEFINE([HAVE_XCB], [1], [Define to 1 to focus the terminal window via XCB.])],
    [AS_IF([test "x$with_x" = xyes],
       [AC_MSG_ERROR([--with-x given but xcb was not found])])])])
AM_CONDITIONAL([HAVE_XCB], [test "x$have_xcb" = xyes])

# Unit tests use GoogleTest; without it only the command-line tests run.
PKG_CHECK_MODULES([GTEST], [gtest_main], [have_gtest=yes], [have_gtest=no])
AM_CONDITIONAL([HAVE_GTEST], [test "x$have_gtest" = xyes])

AC_ARG_ENABLE([werror],
  [AS_HELP_STRING([--enable-werror], [treat compiler warnings as errors])],
  [], [enable_werror=no])
WARN_CXXFLAGS="-Wall -Wextra -Wpedantic -Wshadow"
AS_IF([test "x$enable_werror" = xyes],
  [WARN_CXXFLAGS="$WARN_CXXFLAGS -Werror"])
AC_SUBST([WARN_CXXFLAGS])

AC_CONFIG_FILES([Makefile src/Makefile tests/Makefile doc/Makefile])
AC_OUTPUT

AC_MSG_NOTICE([
  desktop notifications: $have_gio
  X11 window focusing:   $have_xcb
  unit tests (gtest):    $have_gtest])
