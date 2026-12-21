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

#ifndef PORORO_PLAIN_HPP
#define PORORO_PLAIN_HPP

#include "frontend.hpp"
#include "options.hpp"

#include <string>

namespace pororo {

class PlainFrontend : public Frontend
{
public:
  explicit PlainFrontend(const Settings &settings);

  bool render(const Status &status, Clock::time_point now) override;
  std::optional<Clock::time_point>
  next_wakeup(Clock::time_point now,
              Clock::duration until_deadline) const override;
  void ring_bell() override;

private:
  std::string format_;
  Seconds tick_;
  bool started_ = false;
  Clock::time_point next_line_{};
  Phase last_phase_ = Phase::work;
  RunState last_state_ = RunState::running;
};

}

#endif
