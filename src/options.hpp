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

#ifndef PORORO_OPTIONS_HPP
#define PORORO_OPTIONS_HPP

#include "schedule.hpp"

#include <string>
#include <vector>

namespace pororo {

enum class Urgency { low, normal, critical };
enum class ColorMode { automatic, always, never };

struct Settings
{
  ScheduleConfig schedule;
  std::string label;
  bool wait_between_phases = false;
  bool notify = true;
  bool focus_action = true;
  bool bell = true;
  bool plain = false;
  bool compact = false;
  Urgency urgency = Urgency::normal;
  int notify_timeout_ms = 10000;
  std::vector<std::string> exec_command;
  std::string format;
  Seconds tick = Seconds(1);
  ColorMode color = ColorMode::automatic;
};

enum class ParseAction { run, help, version, error };

struct ParseResult
{
  ParseAction action = ParseAction::run;
  Settings settings;
  std::string error;
};

ParseResult parse_options(int argument_count, char **arguments,
                          bool notifications_available);
std::string usage_text(std::string_view program_name);
std::string version_text();

}

#endif
