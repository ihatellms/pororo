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

#ifndef PORORO_SCHEDULE_HPP
#define PORORO_SCHEDULE_HPP

#include "duration.hpp"

#include <optional>
#include <string_view>

namespace pororo {

enum class Phase { work, short_break, long_break };

std::string_view phase_name(Phase phase);
std::string_view phase_title(Phase phase);
std::optional<Phase> parse_phase(std::string_view text);

struct ScheduleConfig
{
  Seconds work = std::chrono::minutes(25);
  Seconds short_break = std::chrono::minutes(5);
  Seconds long_break = std::chrono::minutes(15);
  unsigned interval = 4;
  unsigned cycles = 0;
  Phase start = Phase::work;
};

class Schedule
{
public:
  explicit Schedule(const ScheduleConfig &config);

  Phase current() const { return current_; }
  Seconds length() const { return length_of(current_); }
  Seconds length_of(Phase phase) const;
  unsigned completed_work() const { return completed_work_; }
  unsigned session() const;
  bool finished() const { return finished_; }
  const ScheduleConfig &config() const { return config_; }

  std::optional<Phase> peek_next() const;
  bool advance();

private:
  ScheduleConfig config_;
  Phase current_;
  unsigned completed_work_ = 0;
  bool finished_ = false;
};

}

#endif
