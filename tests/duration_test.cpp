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

#include "duration.hpp"

#include <gtest/gtest.h>

using namespace std::chrono_literals;
using pororo::format_clock;
using pororo::format_duration;
using pororo::parse_duration;

TEST(ParseDuration, BareNumberMeansMinutes)
{
  EXPECT_EQ(parse_duration("25"), 25min);
}

TEST(ParseDuration, AcceptsUnitsInDescendingOrder)
{
  EXPECT_EQ(parse_duration("90s"), 90s);
  EXPECT_EQ(parse_duration("25m"), 25min);
  EXPECT_EQ(parse_duration("1h30m"), 90min);
  EXPECT_EQ(parse_duration("1h5m30s"), 1h + 5min + 30s);
  EXPECT_EQ(parse_duration("2h"), 2h);
}

TEST(ParseDuration, RejectsMalformedText)
{
  for (const char *text : { "", "m", "1x", "5m1h", "1m1m", "1h30", "-5",
                            "1.5m", " 5m", "5m ", "abc" })
    EXPECT_FALSE(parse_duration(text)) << text;
}

TEST(ParseDuration, RejectsValuesAboveTheLimit)
{
  EXPECT_FALSE(parse_duration("1000h"));
  EXPECT_FALSE(parse_duration("99999999999999999999s"));
  EXPECT_EQ(parse_duration("999h"), pororo::max_duration);
}

TEST(FormatClock, UsesMinutesAndSeconds)
{
  EXPECT_EQ(format_clock(0s), "00:00");
  EXPECT_EQ(format_clock(65s), "01:05");
  EXPECT_EQ(format_clock(25min), "25:00");
}

TEST(FormatClock, AddsHoursWhenNeeded)
{
  EXPECT_EQ(format_clock(1h + 2min + 3s), "1:02:03");
}

TEST(FormatClock, ClampsNegativeToZero)
{
  EXPECT_EQ(format_clock(-5s), "00:00");
}

TEST(FormatDuration, PrintsCompactUnits)
{
  EXPECT_EQ(format_duration(5min), "5m");
  EXPECT_EQ(format_duration(90s), "1m30s");
  EXPECT_EQ(format_duration(1h + 30min), "1h30m");
  EXPECT_EQ(format_duration(0s), "0s");
}
