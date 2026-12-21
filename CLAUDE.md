# pororo

A pomodoro timer for the terminal in C++20, built with Autotools at gnits strictness.

Documentation format: Texinfo manual in doc/pororo.texi (plus README, NEWS, ChangeLog).

- No comments in `.cpp`/`.hpp` files except the license header; no one-character variable names.
- Every user-visible change updates doc/pororo.texi, the `--help` text in src/options.cpp, NEWS and ChangeLog in the same commit.
- Build: `./bootstrap && ./configure && make -j$(nproc) && make check`; release gate: `make distcheck`.
- Logic without curses, D-Bus or X11 goes into `libcore.a` (src/Makefile.am) so the gtest suites in tests/ can link it.
