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

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "options.hpp"
#include "format.hpp"
#include "spawn.hpp"

#include <charconv>
#include <climits>
#include <getopt.h>

namespace pororo {

namespace {

enum LongOnly
{
  option_once = CHAR_MAX + 1,
  option_wait,
  option_auto_start,
  option_notify,
  option_no_notify,
  option_urgency,
  option_notify_timeout,
  option_no_focus_action,
  option_bell,
  option_no_bell,
  option_plain,
  option_format,
  option_tick,
  option_color,
  option_compact,
  option_help,
  option_version
};

constexpr const char *short_options = "w:s:l:i:c:p:L:x:";

const struct option long_options[] = {
  { "work", required_argument, nullptr, 'w' },
  { "short-break", required_argument, nullptr, 's' },
  { "long-break", required_argument, nullptr, 'l' },
  { "interval", required_argument, nullptr, 'i' },
  { "cycles", required_argument, nullptr, 'c' },
  { "once", no_argument, nullptr, option_once },
  { "start-with", required_argument, nullptr, 'p' },
  { "label", required_argument, nullptr, 'L' },
  { "wait", no_argument, nullptr, option_wait },
  { "auto-start", no_argument, nullptr, option_auto_start },
  { "notify", no_argument, nullptr, option_notify },
  { "no-notify", no_argument, nullptr, option_no_notify },
  { "urgency", required_argument, nullptr, option_urgency },
  { "notify-timeout", required_argument, nullptr, option_notify_timeout },
  { "no-focus-action", no_argument, nullptr, option_no_focus_action },
  { "bell", no_argument, nullptr, option_bell },
  { "no-bell", no_argument, nullptr, option_no_bell },
  { "exec", required_argument, nullptr, 'x' },
  { "plain", no_argument, nullptr, option_plain },
  { "format", required_argument, nullptr, option_format },
  { "tick", required_argument, nullptr, option_tick },
  { "color", required_argument, nullptr, option_color },
  { "colour", required_argument, nullptr, option_color },
  { "compact", no_argument, nullptr, option_compact },
  { "help", no_argument, nullptr, option_help },
  { "version", no_argument, nullptr, option_version },
  { nullptr, 0, nullptr, 0 },
};

std::optional<unsigned> parse_count(std::string_view text, unsigned maximum)
{
  unsigned value = 0;
  auto [end, error] = std::from_chars(text.data(), text.data() + text.size(),
                                      value);
  if (text.empty() || error != std::errc() || end != text.data() + text.size()
      || value > maximum)
    return std::nullopt;
  return value;
}

std::optional<Urgency> parse_urgency(std::string_view text)
{
  if (text == "low")
    return Urgency::low;
  if (text == "normal")
    return Urgency::normal;
  if (text == "critical")
    return Urgency::critical;
  return std::nullopt;
}

std::optional<ColorMode> parse_color(std::string_view text)
{
  if (text == "auto")
    return ColorMode::automatic;
  if (text == "always")
    return ColorMode::always;
  if (text == "never")
    return ColorMode::never;
  return std::nullopt;
}

std::string quoted(std::string_view text)
{
  return "'" + std::string(text) + "'";
}

class Parser
{
public:
  explicit Parser(bool notifications_available)
    : notifications_available_(notifications_available)
  {
    result_.settings.notify = notifications_available;
    result_.settings.format = std::string(default_plain_format);
  }

  ParseResult run(int argument_count, char **arguments);

private:
  bool apply(int option, std::string_view argument);
  bool fail(std::string message);
  bool set_duration(Seconds &target, std::string_view argument);
  bool finish(int argument_count, char **arguments);

  ParseResult result_;
  bool notifications_available_;
  bool notify_requested_ = false;
};

bool Parser::fail(std::string message)
{
  result_.action = ParseAction::error;
  result_.error = std::move(message);
  return false;
}

bool Parser::set_duration(Seconds &target, std::string_view argument)
{
  auto parsed = parse_duration(argument);
  if (!parsed)
    return fail("invalid duration " + quoted(argument));
  if (*parsed == Seconds::zero())
    return fail("duration must be positive: " + quoted(argument));
  target = *parsed;
  return true;
}

bool Parser::apply(int option, std::string_view argument)
{
  Settings &settings = result_.settings;
  switch (option)
    {
    case 'w':
      return set_duration(settings.schedule.work, argument);
    case 's':
      return set_duration(settings.schedule.short_break, argument);
    case 'l':
      return set_duration(settings.schedule.long_break, argument);
    case 'i':
      {
        auto count = parse_count(argument, 1000);
        if (!count || *count == 0)
          return fail("invalid interval " + quoted(argument));
        settings.schedule.interval = *count;
        return true;
      }
    case 'c':
      {
        auto count = parse_count(argument, 100000);
        if (!count)
          return fail("invalid cycle count " + quoted(argument));
        settings.schedule.cycles = *count;
        return true;
      }
    case option_once:
      settings.schedule.cycles = 1;
      return true;
    case 'p':
      {
        auto phase = parse_phase(argument);
        if (!phase)
          return fail("invalid phase " + quoted(argument)
                      + " (expected work, short-break or long-break)");
        settings.schedule.start = *phase;
        return true;
      }
    case 'L':
      settings.label = std::string(argument);
      return true;
    case option_wait:
      settings.wait_between_phases = true;
      return true;
    case option_auto_start:
      settings.wait_between_phases = false;
      return true;
    case option_notify:
      settings.notify = true;
      notify_requested_ = true;
      return true;
    case option_no_notify:
      settings.notify = false;
      notify_requested_ = false;
      return true;
    case option_urgency:
      {
        auto urgency = parse_urgency(argument);
        if (!urgency)
          return fail("invalid urgency " + quoted(argument)
                      + " (expected low, normal or critical)");
        settings.urgency = *urgency;
        return true;
      }
    case option_notify_timeout:
      {
        auto timeout = parse_count(argument, INT_MAX);
        if (!timeout)
          return fail("invalid notification timeout " + quoted(argument));
        settings.notify_timeout_ms = static_cast<int>(*timeout);
        return true;
      }
    case option_no_focus_action:
      settings.focus_action = false;
      return true;
    case option_bell:
      settings.bell = true;
      return true;
    case option_no_bell:
      settings.bell = false;
      return true;
    case 'x':
      {
        auto command = split_command(argument);
        if (!command)
          return fail("invalid command " + quoted(argument));
        settings.exec_command = std::move(*command);
        return true;
      }
    case option_plain:
      settings.plain = true;
      return true;
    case option_format:
      {
        if (auto directive = invalid_format_directive(argument))
          return fail("invalid directive '%" + std::string(1, *directive)
                      + "' in format " + quoted(argument));
        settings.format = std::string(argument);
        return true;
      }
    case option_tick:
      return set_duration(settings.tick, argument);
    case option_color:
      {
        auto mode = parse_color(argument);
        if (!mode)
          return fail("invalid color mode " + quoted(argument)
                      + " (expected auto, always or never)");
        settings.color = *mode;
        return true;
      }
    case option_compact:
      settings.compact = true;
      return true;
    case option_help:
      result_.action = ParseAction::help;
      return true;
    case option_version:
      result_.action = ParseAction::version;
      return true;
    default:
      result_.action = ParseAction::error;
      return false;
    }
}

bool Parser::finish(int argument_count, char **arguments)
{
  if (optind < argument_count)
    return fail("extra operand " + quoted(arguments[optind]));
  if (notify_requested_ && !notifications_available_)
    return fail("built without desktop notification support");
  return true;
}

ParseResult Parser::run(int argument_count, char **arguments)
{
  optind = 0;
  int option = 0;
  while ((option = getopt_long(argument_count, arguments, short_options,
                               long_options, nullptr))
         != -1)
    {
      if (!apply(option, optarg != nullptr ? optarg : ""))
        return result_;
      if (result_.action != ParseAction::run)
        return result_;
    }
  finish(argument_count, arguments);
  return result_;
}

}

ParseResult parse_options(int argument_count, char **arguments,
                          bool notifications_available)
{
  return Parser(notifications_available).run(argument_count, arguments);
}

std::string usage_text(std::string_view program_name)
{
  std::string text = "Usage: " + std::string(program_name) + " [OPTION]...\n";
  text += R"(Run a pomodoro timer in the terminal: work sessions separated by
short breaks, with a long break after every few sessions.

Mandatory arguments to long options are mandatory for short options too.

Schedule:
  -w, --work=DURATION         length of a work session (default 25m)
  -s, --short-break=DURATION  length of a short break (default 5m)
  -l, --long-break=DURATION   length of a long break (default 15m)
  -i, --interval=N            work sessions before a long break (default 4)
  -c, --cycles=N              stop after N work sessions (default 0, endless)
      --once                  same as --cycles=1
  -p, --start-with=PHASE      first phase: work, short-break or long-break
  -L, --label=TEXT            name of the task, shown on screen and in
                                notifications
      --wait                  wait for space or SIGUSR1 before each new phase
      --auto-start            start each phase right away (default)

Notification:
      --notify                show a desktop notification when a phase ends
                                (default, if built with notification support)
      --no-notify             do not show desktop notifications
      --urgency=LEVEL         notification urgency: low, normal (default) or
                                critical
      --notify-timeout=MS     close the notification after MS milliseconds;
                                0 keeps it until dismissed (default 10000)
      --no-focus-action       do not offer the action that focuses the
                                terminal window
      --bell                  ring the terminal bell when a phase ends (default)
      --no-bell               do not ring the terminal bell
  -x, --exec=COMMAND          run COMMAND when a phase ends, without a shell

Output:
      --plain                 print a status line on standard output instead
                                of the full-screen display
      --format=FORMAT         status line format for --plain
                                (default '%p %r %n/%i')
      --tick=DURATION         interval between --plain status lines (default 1s)
      --color=WHEN            use colors: auto (default), always or never
      --compact               show a small clock instead of large digits

      --help                  display this help and exit
      --version               output version information and exit

DURATION is a number of minutes (25) or a number followed by a unit,
with the units h, m and s in that order (90s, 1h30m, 1h5m30s).

FORMAT directives: %p phase, %P phase title, %r remaining time,
%e elapsed time, %n session number, %c completed sessions, %i interval,
%N cycles, %l label, %s state (running, paused, waiting), %% a percent sign.

Keys: space pauses or resumes, q quits.
Signals: SIGUSR1 pauses or resumes (or starts the next phase with --wait),
SIGUSR2 skips to the next phase, SIGINT and SIGTERM quit.

Exit status is 0 on success, 1 for invalid usage, and 2 for other errors.

Report bugs to: )";
  text += PACKAGE_BUGREPORT;
  text += "\n";
  return text;
}

std::string version_text()
{
  std::string text = PACKAGE " (" PACKAGE_NAME ") " PACKAGE_VERSION "\n";
  text += R"(Copyright (C) 2026 mb6ockatf
License GPLv3+: GNU GPL version 3 or later <https://gnu.org/licenses/gpl.html>.
This is free software: you are free to change and redistribute it.
There is NO WARRANTY, to the extent permitted by law.
)";
  return text;
}

}
