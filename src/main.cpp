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

#include "app.hpp"
#include "notifier.hpp"
#include "options.hpp"

#include <clocale>
#include <iostream>

int main(int argument_count, char **arguments)
{
  std::setlocale(LC_ALL, "");
  const char *program_name = PACKAGE;

  pororo::ParseResult parsed = pororo::parse_options(
      argument_count, arguments, pororo::notifications_supported());

  switch (parsed.action)
    {
    case pororo::ParseAction::help:
      std::cout << pororo::usage_text(program_name);
      return std::cout.flush() ? pororo::exit_success : pororo::exit_failure;
    case pororo::ParseAction::version:
      std::cout << pororo::version_text();
      return std::cout.flush() ? pororo::exit_success : pororo::exit_failure;
    case pororo::ParseAction::error:
      if (!parsed.error.empty())
        std::cerr << program_name << ": " << parsed.error << '\n';
      std::cerr << "Try '" << program_name
                << " --help' for more information.\n";
      return pororo::exit_usage;
    case pororo::ParseAction::run:
      break;
    }

  return pororo::run_app(parsed.settings, program_name);
}
