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

#include <gtest/gtest.h>

using namespace std::chrono_literals;
using pororo::Clock;
using pororo::Timer;

TEST(Timer, CountsDownFromTheStart)
{
  Clock::time_point origin{};
  Timer timer;
  timer.start(origin, 10s);
  EXPECT_EQ(timer.remaining(origin + 3s), 7s);
  EXPECT_EQ(timer.elapsed(origin + 3s), 3s);
  EXPECT_FALSE(timer.expired(origin + 9s));
  EXPECT_TRUE(timer.expired(origin + 10s));
  EXPECT_EQ(timer.remaining(origin + 15s), 0s);
}

TEST(Timer, PauseFreezesTheRemainingTime)
{
  Clock::time_point origin{};
  Timer timer;
  timer.start(origin, 10s);
  timer.pause(origin + 4s);
  EXPECT_TRUE(timer.paused());
  EXPECT_EQ(timer.remaining(origin + 100s), 6s);
  EXPECT_FALSE(timer.expired(origin + 100s));
  timer.resume(origin + 100s);
  EXPECT_EQ(timer.remaining(origin + 101s), 5s);
  EXPECT_TRUE(timer.expired(origin + 106s));
}

TEST(Timer, RepeatedPauseAndResumeAreHarmless)
{
  Clock::time_point origin{};
  Timer timer;
  timer.start(origin, 10s);
  timer.resume(origin + 1s);
  timer.pause(origin + 2s);
  timer.pause(origin + 5s);
  EXPECT_EQ(timer.remaining(origin + 5s), 8s);
}

TEST(Timer, WholeSecondsRoundUp)
{
  EXPECT_EQ(pororo::whole_seconds_left(1500ms), 2s);
  EXPECT_EQ(pororo::whole_seconds_left(1000ms), 1s);
  EXPECT_EQ(pororo::whole_seconds_left(0ms), 0s);
}
