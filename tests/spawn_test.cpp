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

#include "spawn.hpp"

#include <gtest/gtest.h>

using pororo::split_command;

using Words = std::vector<std::string>;

TEST(SplitCommand, SplitsOnWhitespace)
{
  EXPECT_EQ(split_command("notify-send  -u low\thello"),
            (Words{ "notify-send", "-u", "low", "hello" }));
}

TEST(SplitCommand, HonoursQuotesAndBackslashes)
{
  EXPECT_EQ(split_command(R"(say "time's up" 'a "b"' back\ slash "")"),
            (Words{ "say", "time's up", "a \"b\"", "back slash", "" }));
}

TEST(SplitCommand, RejectsUnbalancedOrEmptyInput)
{
  EXPECT_FALSE(split_command(""));
  EXPECT_FALSE(split_command("   "));
  EXPECT_FALSE(split_command("say 'oops"));
  EXPECT_FALSE(split_command("trailing\\"));
}
