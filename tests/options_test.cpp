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

#include "options.hpp"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using namespace std::chrono_literals;
using pororo::ParseAction;
using pororo::ParseResult;

namespace {

ParseResult parse(const std::vector<const char *> &words,
                  bool notifications = true)
{
  std::vector<std::string> storage{ "pororo" };
  storage.insert(storage.end(), words.begin(), words.end());
  std::vector<char *> arguments;
  for (std::string &word : storage)
    arguments.push_back(word.data());
  arguments.push_back(nullptr);
  return pororo::parse_options(static_cast<int>(storage.size()),
                               arguments.data(), notifications);
}

}

TEST(Options, DefaultsMatchTheClassicTechnique)
{
  ParseResult result = parse({});
  ASSERT_EQ(result.action, ParseAction::run);
  EXPECT_EQ(result.settings.schedule.work, 25min);
  EXPECT_EQ(result.settings.schedule.short_break, 5min);
  EXPECT_EQ(result.settings.schedule.long_break, 15min);
  EXPECT_EQ(result.settings.schedule.interval, 4u);
  EXPECT_EQ(result.settings.schedule.cycles, 0u);
  EXPECT_TRUE(result.settings.notify);
  EXPECT_TRUE(result.settings.bell);
  EXPECT_FALSE(result.settings.plain);
}

TEST(Options, ParsesScheduleOptions)
{
  ParseResult result = parse({ "-w", "50", "--short-break=10m", "-l1h",
                               "--interval=3", "-c", "6", "-p", "long-break",
                               "--label", "thesis", "--wait" });
  ASSERT_EQ(result.action, ParseAction::run);
  EXPECT_EQ(result.settings.schedule.work, 50min);
  EXPECT_EQ(result.settings.schedule.short_break, 10min);
  EXPECT_EQ(result.settings.schedule.long_break, 1h);
  EXPECT_EQ(result.settings.schedule.interval, 3u);
  EXPECT_EQ(result.settings.schedule.cycles, 6u);
  EXPECT_EQ(result.settings.schedule.start, pororo::Phase::long_break);
  EXPECT_EQ(result.settings.label, "thesis");
  EXPECT_TRUE(result.settings.wait_between_phases);
}

TEST(Options, OnceMeansOneCycle)
{
  EXPECT_EQ(parse({ "--once" }).settings.schedule.cycles, 1u);
}

TEST(Options, ParsesNotificationAndOutputOptions)
{
  ParseResult result
      = parse({ "--urgency=critical", "--notify-timeout=0", "--no-bell",
                "--no-focus-action", "-x", "paplay 'done.oga'", "--plain",
                "--format=%p %r", "--tick=5s", "--color=never", "--compact" });
  ASSERT_EQ(result.action, ParseAction::run);
  const pororo::Settings &settings = result.settings;
  EXPECT_EQ(settings.urgency, pororo::Urgency::critical);
  EXPECT_EQ(settings.notify_timeout_ms, 0);
  EXPECT_FALSE(settings.bell);
  EXPECT_FALSE(settings.focus_action);
  EXPECT_EQ(settings.exec_command,
            (std::vector<std::string>{ "paplay", "done.oga" }));
  EXPECT_TRUE(settings.plain);
  EXPECT_EQ(settings.format, "%p %r");
  EXPECT_EQ(settings.tick, 5s);
  EXPECT_EQ(settings.color, pororo::ColorMode::never);
  EXPECT_TRUE(settings.compact);
}

TEST(Options, LastNotifyFlagWins)
{
  EXPECT_FALSE(parse({ "--notify", "--no-notify" }).settings.notify);
  EXPECT_TRUE(parse({ "--no-notify", "--notify" }).settings.notify);
}

TEST(Options, NotificationsDefaultOffWithoutSupport)
{
  EXPECT_FALSE(parse({}, false).settings.notify);
  EXPECT_EQ(parse({ "--notify" }, false).action, ParseAction::error);
}

TEST(Options, HelpAndVersion)
{
  EXPECT_EQ(parse({ "--help" }).action, ParseAction::help);
  EXPECT_EQ(parse({ "--version" }).action, ParseAction::version);
}

TEST(Options, RejectsInvalidValues)
{
  for (auto words : std::vector<std::vector<const char *>>{
           { "-w", "0" },
           { "-w", "soon" },
           { "--interval=0" },
           { "--cycles=-1" },
           { "-p", "lunch" },
           { "--urgency=high" },
           { "--notify-timeout=-1" },
           { "--format=%z" },
           { "--color=sometimes" },
           { "-x", "'unbalanced" },
           { "extra" } })
    {
      ParseResult result = parse(words);
      EXPECT_EQ(result.action, ParseAction::error) << words.front();
      EXPECT_FALSE(result.error.empty()) << words.front();
    }
}
