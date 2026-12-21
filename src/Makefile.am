## Process this file with automake to produce Makefile.in.
##
## Copyright (C) 2026 mb6ockatf
##
## This file is free software; the copyright holder gives unlimited
## permission to copy and/or distribute it, with or without
## modifications, as long as this notice is preserved.

bin_PROGRAMS = pororo

# The timer logic has no curses, D-Bus or X11 dependency so that the
# unit tests in ../tests can link it on its own.
noinst_LIBRARIES = libcore.a
libcore_a_SOURCES = \
	controller.cpp controller.hpp \
	duration.cpp duration.hpp \
	format.cpp format.hpp \
	options.cpp options.hpp \
	schedule.cpp schedule.hpp \
	spawn.cpp spawn.hpp \
	timer.cpp timer.hpp
libcore_a_CXXFLAGS = $(WARN_CXXFLAGS)

pororo_SOURCES = \
	app.cpp app.hpp \
	digits.cpp digits.hpp \
	focus.hpp \
	frontend.hpp \
	main.cpp \
	notifier.cpp notifier.hpp \
	plain.cpp plain.hpp \
	screen.cpp screen.hpp \
	signals.cpp signals.hpp \
	tui.cpp tui.hpp
pororo_CXXFLAGS = $(WARN_CXXFLAGS) $(NCURSES_CFLAGS) $(GIO_CFLAGS) $(XCB_CFLAGS)
pororo_LDADD = libcore.a $(NCURSES_LIBS) $(GIO_LIBS) $(XCB_LIBS)

if HAVE_XCB
pororo_SOURCES += focus.cpp
else
pororo_SOURCES += focus-none.cpp
endif
EXTRA_pororo_SOURCES = focus.cpp focus-none.cpp
