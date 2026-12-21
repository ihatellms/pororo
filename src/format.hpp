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

#ifndef PORORO_FORMAT_HPP
#define PORORO_FORMAT_HPP

#include "controller.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace pororo {

constexpr std::string_view default_plain_format = "%p %r %n/%i";

std::optional<char> invalid_format_directive(std::string_view format);
std::string expand_format(std::string_view format, const Status &status);

}

#endif
