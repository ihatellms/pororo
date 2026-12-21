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

namespace pororo {

std::string_view phase_name(Phase phase)
{
  switch (phase)
    {
    case Phase::work:
      return "work";
    case Phase::short_break:
      return "short-break";
    case Phase::long_break:
      return "long-break";
    }
  return "work";
}

std::string_view phase_title(Phase phase)
{
  switch (phase)
    {
    case Phase::work:
      return "Work";
    case Phase::short_break:
      return "Short break";
    case Phase::long_break:
      return "Long break";
    }
  return "Work";
}

std::optional<Phase> parse_phase(std::string_view text)
{
  for (Phase phase : { Phase::work, Phase::short_break, Phase::long_break })
    if (text == phase_name(phase))
      return phase;
  return std::nullopt;
}

Schedule::Schedule(const ScheduleConfig &config)
  : config_(config), current_(config.start)
{
  if (config_.interval == 0)
    config_.interval = 1;
}

Seconds Schedule::length_of(Phase phase) const
{
  switch (phase)
    {
    case Phase::work:
      return config_.work;
    case Phase::short_break:
      return config_.short_break;
    case Phase::long_break:
      return config_.long_break;
    }
  return config_.work;
}

unsigned Schedule::session() const
{
  return current_ == Phase::work ? completed_work_ + 1 : completed_work_;
}

std::optional<Phase> Schedule::peek_next() const
{
  if (finished_)
    return std::nullopt;
  if (current_ != Phase::work)
    {
      if (config_.cycles > 0 && completed_work_ >= config_.cycles)
        return std::nullopt;
      return Phase::work;
    }
  unsigned completed = completed_work_ + 1;
  if (config_.cycles > 0 && completed >= config_.cycles)
    return std::nullopt;
  return completed % config_.interval == 0 ? Phase::long_break
                                           : Phase::short_break;
}

bool Schedule::advance()
{
  if (finished_)
    return false;
  auto next = peek_next();
  if (current_ == Phase::work)
    ++completed_work_;
  if (!next)
    {
      finished_ = true;
      return false;
    }
  current_ = *next;
  return true;
}

}
