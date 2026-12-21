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

#include <utility>

namespace pororo {

std::string_view run_state_name(RunState state)
{
  switch (state)
    {
    case RunState::running:
      return "running";
    case RunState::paused:
      return "paused";
    case RunState::waiting:
      return "waiting";
    case RunState::finished:
      return "finished";
    }
  return "running";
}

Controller::Controller(const ScheduleConfig &config, bool wait_between_phases,
                       std::string label, Clock::time_point now)
  : schedule_(config), wait_between_phases_(wait_between_phases),
    label_(std::move(label))
{
  timer_.start(now, schedule_.length());
}

std::optional<PhaseEnd> Controller::tick(Clock::time_point now)
{
  if (finished() || waiting_ || !timer_.expired(now))
    return std::nullopt;
  return finish_phase(now, false);
}

std::optional<PhaseEnd> Controller::skip(Clock::time_point now)
{
  if (finished())
    return std::nullopt;
  if (waiting_)
    {
      waiting_ = false;
      timer_.start(now, schedule_.length());
    }
  return finish_phase(now, true);
}

void Controller::toggle(Clock::time_point now)
{
  if (finished())
    return;
  if (waiting_)
    {
      waiting_ = false;
      timer_.start(now, schedule_.length());
    }
  else if (timer_.paused())
    timer_.resume(now);
  else
    timer_.pause(now);
}

RunState Controller::state() const
{
  if (finished())
    return RunState::finished;
  if (waiting_)
    return RunState::waiting;
  return timer_.paused() ? RunState::paused : RunState::running;
}

Status Controller::status(Clock::time_point now) const
{
  Status result;
  result.phase = schedule_.current();
  result.state = state();
  result.length = schedule_.length();
  if (waiting_)
    result.remaining = result.length;
  else if (finished())
    result.remaining = Seconds::zero();
  else
    result.remaining = whole_seconds_left(timer_.remaining(now));
  result.elapsed = result.length - result.remaining;
  result.session = schedule_.session();
  result.completed_work = schedule_.completed_work();
  result.interval = schedule_.config().interval;
  result.cycles = schedule_.config().cycles;
  result.label = label_;
  return result;
}

Clock::duration Controller::until_deadline(Clock::time_point now) const
{
  if (finished() || waiting_ || timer_.paused())
    return Clock::duration::max();
  return timer_.remaining(now);
}

PhaseEnd Controller::finish_phase(Clock::time_point now, bool skipped)
{
  PhaseEnd event;
  event.ended = schedule_.current();
  event.skipped = skipped;
  if (!schedule_.advance())
    return event;
  event.next = schedule_.current();
  event.next_length = schedule_.length();
  if (wait_between_phases_)
    waiting_ = true;
  else
    timer_.start(now, schedule_.length());
  return event;
}

}
