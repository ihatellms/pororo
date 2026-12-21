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

#include "format.hpp"

namespace pororo {

namespace {

constexpr std::string_view directives = "pPrelnciNs%";

std::string cycles_text(unsigned cycles)
{
  return cycles == 0 ? std::string("-") : std::to_string(cycles);
}

std::string expand_directive(char directive, const Status &status)
{
  switch (directive)
    {
    case 'p':
      return std::string(phase_name(status.phase));
    case 'P':
      return std::string(phase_title(status.phase));
    case 'r':
      return format_clock(status.remaining);
    case 'e':
      return format_clock(status.elapsed);
    case 'l':
      return status.label;
    case 'n':
      return std::to_string(status.session);
    case 'c':
      return std::to_string(status.completed_work);
    case 'i':
      return std::to_string(status.interval);
    case 'N':
      return cycles_text(status.cycles);
    case 's':
      return std::string(run_state_name(status.state));
    default:
      return "%";
    }
}

}

std::optional<char> invalid_format_directive(std::string_view format)
{
  for (std::size_t cursor = 0; cursor < format.size(); ++cursor)
    {
      if (format[cursor] != '%')
        continue;
      if (cursor + 1 == format.size())
        return '%';
      char directive = format[++cursor];
      if (directives.find(directive) == std::string_view::npos)
        return directive;
    }
  return std::nullopt;
}

std::string expand_format(std::string_view format, const Status &status)
{
  std::string line;
  for (std::size_t cursor = 0; cursor < format.size(); ++cursor)
    {
      if (format[cursor] != '%' || cursor + 1 == format.size())
        {
          line += format[cursor];
          continue;
        }
      line += expand_directive(format[++cursor], status);
    }
  return line;
}

}
