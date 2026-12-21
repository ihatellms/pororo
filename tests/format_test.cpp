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

#include "format.hpp"

#include <gtest/gtest.h>

using namespace std::chrono_literals;
using pororo::expand_format;
using pororo::invalid_format_directive;
using pororo::Phase;
using pororo::RunState;
using pororo::Status;

namespace {

Status sample_status()
{
  Status status;
  status.phase = Phase::short_break;
  status.state = RunState::paused;
  status.length = 5min;
  status.remaining = 3min + 7s;
  status.elapsed = 1min + 53s;
  status.session = 2;
  status.completed_work = 2;
  status.interval = 4;
  status.cycles = 0;
  status.label = "thesis";
  return status;
}

}

TEST(Format, ExpandsEveryDirective)
{
  EXPECT_EQ(expand_format("%p|%P|%r|%e|%n|%c|%i|%N|%l|%s|%%", sample_status()),
            "short-break|Short break|03:07|01:53|2|2|4|-|thesis|paused|%");
}

TEST(Format, DefaultFormat)
{
  EXPECT_EQ(expand_format(pororo::default_plain_format, sample_status()),
            "short-break 03:07 2/4");
}

TEST(Format, ShowsCycleCountWhenSet)
{
  Status status = sample_status();
  status.cycles = 8;
  EXPECT_EQ(expand_format("%N", status), "8");
}

TEST(Format, ValidatesDirectives)
{
  EXPECT_FALSE(invalid_format_directive("%p %r plain text"));
  EXPECT_EQ(invalid_format_directive("%q"), 'q');
  EXPECT_EQ(invalid_format_directive("ends with %"), '%');
}
