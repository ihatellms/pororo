/* Pororo, a pomodoro timer for the terminal.
   Copyright (C) 2026 mb6ockatf

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

#include "screen.hpp"

#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace pororo {

namespace {

bool want_colors(ColorMode mode)
{
  switch (mode)
    {
    case ColorMode::never:
      return false;
    case ColorMode::always:
      return true;
    case ColorMode::automatic:
      {
        const char *no_color = std::getenv("NO_COLOR");
        return no_color == nullptr || *no_color == '\0';
      }
    }
  return true;
}

}

Screen::Screen(ColorMode mode)
{
  screen_ = newterm(nullptr, stdout, stdin);
  if (screen_ == nullptr)
    throw std::runtime_error("cannot initialize the terminal");
  set_term(screen_);
  cbreak();
  noecho();
  nonl();
  keypad(stdscr, TRUE);
  nodelay(stdscr, TRUE);
  curs_set(0);

  if (want_colors(mode) && has_colors())
    {
      start_color();
      use_default_colors();
      init_pair(pair_work, COLOR_RED, -1);
      init_pair(pair_short_break, COLOR_GREEN, -1);
      init_pair(pair_long_break, COLOR_BLUE, -1);
      init_pair(pair_dim, COLOR_WHITE, -1);
      colors_ = true;
    }
}

Screen::~Screen()
{
  endwin();
  delscreen(screen_);
}

attr_t Screen::color(ColorPair pair) const
{
  if (!colors_)
    return pair == pair_dim ? A_DIM : A_NORMAL;
  return pair == pair_dim ? (COLOR_PAIR(pair) | A_DIM) : COLOR_PAIR(pair);
}

}
