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

#include "plain.hpp"
#include "format.hpp"

#include <cstdio>
#include <unistd.h>

namespace pororo {

PlainFrontend::PlainFrontend(const Settings &settings)
  : format_(settings.format), tick_(settings.tick)
{
}

bool PlainFrontend::render(const Status &status, Clock::time_point now)
{
  bool changed = !started_ || status.phase != last_phase_
                 || status.state != last_state_;
  if (!changed && now < next_line_)
    return true;

  if (changed)
    next_line_ = now + tick_;
  else
    while (next_line_ <= now)
      next_line_ += tick_;
  started_ = true;
  last_phase_ = status.phase;
  last_state_ = status.state;

  std::string line = expand_format(format_, status);
  line += '\n';
  if (std::fputs(line.c_str(), stdout) == EOF || std::fflush(stdout) == EOF)
    return false;
  return true;
}

std::optional<Clock::time_point>
PlainFrontend::next_wakeup(Clock::time_point, Clock::duration) const
{
  return next_line_;
}

void PlainFrontend::ring_bell()
{
  if (isatty(STDERR_FILENO))
    {
      ssize_t written = write(STDERR_FILENO, "\a", 1);
      static_cast<void>(written);
    }
}

}
