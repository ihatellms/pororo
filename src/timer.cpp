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

#include "timer.hpp"

#include <ctime>

namespace pororo {

BootClock::time_point BootClock::now() noexcept
{
  struct timespec reading = {};
#ifdef CLOCK_BOOTTIME
  clock_gettime(CLOCK_BOOTTIME, &reading);
#else
  clock_gettime(CLOCK_MONOTONIC, &reading);
#endif
  return time_point(std::chrono::seconds(reading.tv_sec)
                    + std::chrono::nanoseconds(reading.tv_nsec));
}

void Timer::start(Clock::time_point now, Seconds length)
{
  length_ = length;
  deadline_ = now + length;
  paused_ = false;
  paused_remaining_ = Clock::duration::zero();
}

void Timer::pause(Clock::time_point now)
{
  if (paused_)
    return;
  paused_remaining_ = remaining(now);
  paused_ = true;
}

void Timer::resume(Clock::time_point now)
{
  if (!paused_)
    return;
  deadline_ = now + paused_remaining_;
  paused_ = false;
}

Clock::duration Timer::remaining(Clock::time_point now) const
{
  if (paused_)
    return paused_remaining_;
  Clock::duration left = deadline_ - now;
  return left < Clock::duration::zero() ? Clock::duration::zero() : left;
}

Clock::duration Timer::elapsed(Clock::time_point now) const
{
  return Clock::duration(length_) - remaining(now);
}

bool Timer::expired(Clock::time_point now) const
{
  return !paused_ && now >= deadline_;
}

Seconds whole_seconds_left(Clock::duration remaining)
{
  return std::chrono::ceil<Seconds>(remaining);
}

}
