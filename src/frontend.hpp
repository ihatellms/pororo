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

#ifndef PORORO_FRONTEND_HPP
#define PORORO_FRONTEND_HPP

#include "controller.hpp"

#include <optional>
#include <vector>

namespace pororo {

enum class Command { toggle, skip, quit };

class Frontend
{
public:
  virtual ~Frontend() = default;
  virtual int input_descriptor() const { return -1; }
  virtual std::vector<Command> read_input() { return {}; }
  virtual bool render(const Status &status, Clock::time_point now) = 0;
  virtual std::optional<Clock::time_point>
  next_wakeup(Clock::time_point now, Clock::duration until_deadline) const = 0;
  virtual void ring_bell() = 0;
};

}

#endif
