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

#include "schedule.hpp"

#include <gtest/gtest.h>

#include <vector>

using pororo::Phase;
using pororo::Schedule;
using pororo::ScheduleConfig;

namespace {

std::vector<Phase> run_phases(const ScheduleConfig &config, int limit)
{
  Schedule schedule(config);
  std::vector<Phase> phases{ schedule.current() };
  while (static_cast<int>(phases.size()) < limit && schedule.advance())
    phases.push_back(schedule.current());
  return phases;
}

}

TEST(Schedule, AlternatesWorkAndBreaksWithLongBreakAtInterval)
{
  ScheduleConfig config;
  config.interval = 2;
  std::vector<Phase> expected
      = { Phase::work, Phase::short_break, Phase::work, Phase::long_break,
          Phase::work, Phase::short_break };
  EXPECT_EQ(run_phases(config, 6), expected);
}

TEST(Schedule, IntervalOfOneAlwaysTakesLongBreaks)
{
  ScheduleConfig config;
  config.interval = 1;
  std::vector<Phase> expected
      = { Phase::work, Phase::long_break, Phase::work, Phase::long_break };
  EXPECT_EQ(run_phases(config, 4), expected);
}

TEST(Schedule, StopsAfterTheLastWorkSession)
{
  ScheduleConfig config;
  config.cycles = 2;
  Schedule schedule(config);
  EXPECT_TRUE(schedule.advance());
  EXPECT_TRUE(schedule.advance());
  EXPECT_EQ(schedule.current(), Phase::work);
  EXPECT_EQ(schedule.session(), 2u);
  EXPECT_FALSE(schedule.peek_next());
  EXPECT_FALSE(schedule.advance());
  EXPECT_TRUE(schedule.finished());
  EXPECT_EQ(schedule.completed_work(), 2u);
}

TEST(Schedule, CanStartWithABreak)
{
  ScheduleConfig config;
  config.start = Phase::long_break;
  config.cycles = 1;
  std::vector<Phase> expected = { Phase::long_break, Phase::work };
  EXPECT_EQ(run_phases(config, 5), expected);
}

TEST(Schedule, ReportsPhaseLengths)
{
  ScheduleConfig config;
  config.work = std::chrono::seconds(10);
  config.short_break = std::chrono::seconds(3);
  Schedule schedule(config);
  EXPECT_EQ(schedule.length(), std::chrono::seconds(10));
  schedule.advance();
  EXPECT_EQ(schedule.length(), std::chrono::seconds(3));
}

TEST(Phase, NamesRoundTrip)
{
  for (Phase phase : { Phase::work, Phase::short_break, Phase::long_break })
    EXPECT_EQ(pororo::parse_phase(pororo::phase_name(phase)), phase);
  EXPECT_FALSE(pororo::parse_phase("lunch"));
}
