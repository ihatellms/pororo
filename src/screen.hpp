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

#ifndef PORORO_SCREEN_HPP
#define PORORO_SCREEN_HPP

#include "options.hpp"

#include <curses.h>

namespace pororo {

enum ColorPair : short
{
  pair_work = 1,
  pair_short_break,
  pair_long_break,
  pair_dim
};

class Screen
{
public:
  explicit Screen(ColorMode mode);
  ~Screen();
  Screen(const Screen &) = delete;
  Screen &operator=(const Screen &) = delete;

  bool colors() const { return colors_; }
  attr_t color(ColorPair pair) const;

private:
  SCREEN *screen_ = nullptr;
  bool colors_ = false;
};

}

#endif
