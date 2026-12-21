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

#ifndef PORORO_TIMER_HPP
#define PORORO_TIMER_HPP

#include "duration.hpp"

#include <chrono>

namespace pororo {

struct BootClock
{
  using duration = std::chrono::nanoseconds;
  using rep = duration::rep;
  using period = duration::period;
  using time_point = std::chrono::time_point<BootClock>;
  static constexpr bool is_steady = true;
  static time_point now() noexcept;
};

using Clock = BootClock;

class Timer
{
public:
  void start(Clock::time_point now, Seconds length);
  void pause(Clock::time_point now);
  void resume(Clock::time_point now);

  bool paused() const { return paused_; }
  Seconds length() const { return length_; }
  Clock::duration remaining(Clock::time_point now) const;
  Clock::duration elapsed(Clock::time_point now) const;
  bool expired(Clock::time_point now) const;
  Clock::time_point deadline() const { return deadline_; }

private:
  Seconds length_{};
  Clock::time_point deadline_{};
  Clock::duration paused_remaining_{};
  bool paused_ = false;
};

Seconds whole_seconds_left(Clock::duration remaining);

}

#endif
