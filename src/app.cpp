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

#include "app.hpp"
#include "controller.hpp"
#include "notifier.hpp"
#include "plain.hpp"
#include "signals.hpp"
#include "spawn.hpp"
#include "tui.hpp"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <memory>
#include <poll.h>
#include <stdexcept>
#include <unistd.h>

namespace pororo {

namespace {

constexpr auto busy_poll_interval = std::chrono::milliseconds(200);

std::string summary_for(const PhaseEnd &event, const Status &status)
{
  std::string ended = event.ended == Phase::work ? "Work done" : "Break over";
  if (!event.next)
    return ended + " \xe2\x80\x94 " + std::to_string(status.completed_work)
           + (status.completed_work == 1 ? " session" : " sessions")
           + " finished";
  return ended + " \xe2\x80\x94 " + std::string(phase_title(*event.next))
         + " (" + format_duration(event.next_length) + ")";
}

std::string body_for(const Status &status, bool waiting)
{
  std::string body = status.label;
  if (waiting)
    {
      if (!body.empty())
        body += "\n";
      body += "Press space or send SIGUSR1 to start.";
    }
  return body;
}

class App
{
public:
  App(const Settings &settings, SignalPipe &signals,
      std::unique_ptr<Frontend> frontend, std::unique_ptr<Notifier> notifier)
    : settings_(settings), signals_(signals), frontend_(std::move(frontend)),
      notifier_(std::move(notifier)),
      controller_(settings.schedule, settings.wait_between_phases,
                  settings.label, Clock::now())
  {
  }

  int run();
  std::string warning() const
  {
    std::string notifier_warning = notifier_->warning();
    if (exec_warning_.empty())
      return notifier_warning;
    if (notifier_warning.empty())
      return exec_warning_;
    return notifier_warning + "; " + exec_warning_;
  }

private:
  void phase_ended(const PhaseEnd &event, Clock::time_point now);
  void handle_signals(Clock::time_point now);
  void handle_commands(Clock::time_point now);
  int poll_timeout(Clock::time_point now) const;

  const Settings &settings_;
  SignalPipe &signals_;
  std::unique_ptr<Frontend> frontend_;
  std::unique_ptr<Notifier> notifier_;
  Controller controller_;
  bool quit_ = false;
  std::string exec_warning_;
};

void App::phase_ended(const PhaseEnd &event, Clock::time_point now)
{
  if (event.skipped)
    return;
  Status status = controller_.status(now);
  if (settings_.bell)
    frontend_->ring_bell();
  notifier_->notify(summary_for(event, status),
                    body_for(status, status.state == RunState::waiting));
  if (!settings_.exec_command.empty()
      && !spawn_detached(settings_.exec_command,
                   { { "PORORO_PHASE", std::string(phase_name(event.ended)) },
                     { "PORORO_NEXT",
                       event.next ? std::string(phase_name(*event.next)) : "" },
                     { "PORORO_LABEL", settings_.label },
                     { "PORORO_SESSION",
                       std::to_string(status.completed_work) } })
      && exec_warning_.empty())
    exec_warning_ = "cannot run '" + settings_.exec_command.front() + "'";
}

void App::handle_signals(Clock::time_point now)
{
  for (int signal_number : signals_.drain())
    {
      switch (signal_number)
        {
        case SIGUSR1:
          controller_.toggle(now);
          break;
        case SIGUSR2:
          if (auto event = controller_.skip(now))
            phase_ended(*event, now);
          break;
        case SIGCHLD:
          reap_children();
          break;
        default:
          quit_ = true;
          break;
        }
    }
}

void App::handle_commands(Clock::time_point now)
{
  for (Command command : frontend_->read_input())
    {
      switch (command)
        {
        case Command::toggle:
          controller_.toggle(now);
          break;
        case Command::skip:
          if (auto event = controller_.skip(now))
            phase_ended(*event, now);
          break;
        case Command::quit:
          quit_ = true;
          break;
        }
    }
}

int App::poll_timeout(Clock::time_point now) const
{
  Clock::duration until_deadline = controller_.until_deadline(now);
  std::optional<Clock::time_point> wakeup
      = frontend_->next_wakeup(now, until_deadline);
  if (until_deadline != Clock::duration::max())
    wakeup = std::min(wakeup.value_or(Clock::time_point::max()),
                      now + until_deadline);
  if (notifier_->busy())
    wakeup = std::min(wakeup.value_or(Clock::time_point::max()),
                      now + busy_poll_interval);
  if (!wakeup)
    return -1;
  auto milliseconds
      = std::chrono::ceil<std::chrono::milliseconds>(*wakeup - now).count();
  return static_cast<int>(std::clamp<long long>(milliseconds, 0, 60000));
}

int App::run()
{
  std::vector<pollfd> descriptors;
  descriptors.push_back({ signals_.descriptor(), POLLIN, 0 });
  if (frontend_->input_descriptor() >= 0)
    descriptors.push_back({ frontend_->input_descriptor(), POLLIN, 0 });

  while (true)
    {
      Clock::time_point now = Clock::now();
      if (auto event = controller_.tick(now))
        phase_ended(*event, now);
      if (controller_.finished() || quit_)
        break;
      if (!frontend_->render(controller_.status(now), now))
        break;
      notifier_->pump();

      int ready = poll(descriptors.data(), descriptors.size(),
                       poll_timeout(Clock::now()));
      if (ready < 0 && errno != EINTR)
        throw std::runtime_error(std::string("poll failed: ")
                                 + std::strerror(errno));
      if (descriptors.size() > 1
          && (descriptors[1].revents & (POLLHUP | POLLERR | POLLNVAL)) != 0)
        quit_ = true;
      now = Clock::now();
      handle_signals(now);
      handle_commands(now);
    }

  notifier_->flush();
  return exit_success;
}

std::unique_ptr<Frontend> make_frontend(const Settings &settings)
{
  if (settings.plain)
    return std::make_unique<PlainFrontend>(settings);
  if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
    throw std::runtime_error(
        "standard input and output must be a terminal; try --plain");
  return std::make_unique<TuiFrontend>(settings);
}

}

int run_app(const Settings &settings, const char *program_name)
{
  std::string warning;
  int status = exit_success;
  try
    {
      std::unique_ptr<WindowFocus> focus;
      if (settings.notify && settings.focus_action && !settings.plain)
        focus = open_window_focus();
      SignalPipe signals;
      std::unique_ptr<Notifier> notifier
          = make_notifier(settings, std::move(focus));
      std::unique_ptr<Frontend> frontend = make_frontend(settings);
      App app(settings, signals, std::move(frontend), std::move(notifier));
      status = app.run();
      warning = app.warning();
    }
  catch (const std::exception &error)
    {
      std::cerr << program_name << ": " << error.what() << '\n';
      return exit_failure;
    }
  if (!warning.empty())
    std::cerr << program_name << ": warning: " << warning << '\n';
  return status;
}

}
