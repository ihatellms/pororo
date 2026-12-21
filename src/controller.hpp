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

#ifndef PORORO_CONTROLLER_HPP
#define PORORO_CONTROLLER_HPP

#include "schedule.hpp"
#include "timer.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace pororo {

enum class RunState { running, paused, waiting, finished };

std::string_view run_state_name(RunState state);

struct PhaseEnd
{
  Phase ended;
  std::optional<Phase> next;
  Seconds next_length{};
  bool skipped = false;
};

struct Status
{
  Phase phase = Phase::work;
  RunState state = RunState::running;
  Seconds length{};
  Seconds remaining{};
  Seconds elapsed{};
  unsigned session = 0;
  unsigned completed_work = 0;
  unsigned interval = 0;
  unsigned cycles = 0;
  std::string label;
};

class Controller
{
public:
  Controller(const ScheduleConfig &config, bool wait_between_phases,
             std::string label, Clock::time_point now);

  std::optional<PhaseEnd> tick(Clock::time_point now);
  std::optional<PhaseEnd> skip(Clock::time_point now);
  void toggle(Clock::time_point now);

  RunState state() const;
  bool finished() const { return schedule_.finished(); }
  const Schedule &schedule() const { return schedule_; }
  Status status(Clock::time_point now) const;
  Clock::duration until_deadline(Clock::time_point now) const;

private:
  PhaseEnd finish_phase(Clock::time_point now, bool skipped);

  Schedule schedule_;
  Timer timer_;
  bool wait_between_phases_;
  bool waiting_ = false;
  std::string label_;
};

}

#endif
