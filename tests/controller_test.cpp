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

#include "controller.hpp"

#include <gtest/gtest.h>

using namespace std::chrono_literals;
using pororo::Clock;
using pororo::Controller;
using pororo::Phase;
using pororo::RunState;
using pororo::ScheduleConfig;

namespace {

ScheduleConfig short_config()
{
  ScheduleConfig config;
  config.work = 10s;
  config.short_break = 3s;
  config.long_break = 5s;
  config.interval = 2;
  return config;
}

}

TEST(Controller, MovesToTheNextPhaseWhenTheTimerExpires)
{
  Clock::time_point origin{};
  Controller controller(short_config(), false, "task", origin);
  EXPECT_FALSE(controller.tick(origin + 9s));
  auto event = controller.tick(origin + 10s);
  ASSERT_TRUE(event);
  EXPECT_EQ(event->ended, Phase::work);
  EXPECT_EQ(event->next, Phase::short_break);
  EXPECT_EQ(event->next_length, 3s);
  EXPECT_FALSE(event->skipped);
  EXPECT_EQ(controller.status(origin + 11s).remaining, 2s);
}

TEST(Controller, PauseAndResumeThroughToggle)
{
  Clock::time_point origin{};
  Controller controller(short_config(), false, "", origin);
  controller.toggle(origin + 2s);
  EXPECT_EQ(controller.state(), RunState::paused);
  EXPECT_FALSE(controller.tick(origin + 60s));
  EXPECT_EQ(controller.until_deadline(origin + 60s), Clock::duration::max());
  controller.toggle(origin + 60s);
  EXPECT_EQ(controller.state(), RunState::running);
  EXPECT_EQ(controller.status(origin + 61s).remaining, 7s);
}

TEST(Controller, WaitModeHoldsUntilToggled)
{
  Clock::time_point origin{};
  Controller controller(short_config(), true, "", origin);
  ASSERT_TRUE(controller.tick(origin + 10s));
  EXPECT_EQ(controller.state(), RunState::waiting);
  EXPECT_EQ(controller.status(origin + 50s).remaining, 3s);
  EXPECT_FALSE(controller.tick(origin + 50s));
  controller.toggle(origin + 50s);
  EXPECT_EQ(controller.state(), RunState::running);
  EXPECT_TRUE(controller.tick(origin + 53s));
}

TEST(Controller, SkipEndsThePhaseEarly)
{
  Clock::time_point origin{};
  Controller controller(short_config(), false, "", origin);
  auto event = controller.skip(origin + 1s);
  ASSERT_TRUE(event);
  EXPECT_TRUE(event->skipped);
  EXPECT_EQ(controller.schedule().current(), Phase::short_break);
  EXPECT_EQ(controller.schedule().completed_work(), 1u);
}

TEST(Controller, FinishesAfterTheConfiguredCycles)
{
  ScheduleConfig config = short_config();
  config.cycles = 1;
  Clock::time_point origin{};
  Controller controller(config, false, "", origin);
  auto event = controller.tick(origin + 10s);
  ASSERT_TRUE(event);
  EXPECT_FALSE(event->next);
  EXPECT_TRUE(controller.finished());
  EXPECT_EQ(controller.state(), RunState::finished);
  EXPECT_FALSE(controller.skip(origin + 11s));
}

TEST(Controller, StatusCarriesTheLabelAndCounters)
{
  Clock::time_point origin{};
  Controller controller(short_config(), false, "write report", origin);
  auto status = controller.status(origin + 4s);
  EXPECT_EQ(status.label, "write report");
  EXPECT_EQ(status.session, 1u);
  EXPECT_EQ(status.interval, 2u);
  EXPECT_EQ(status.elapsed, 4s);
}
