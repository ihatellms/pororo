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

#ifndef PORORO_SPAWN_HPP
#define PORORO_SPAWN_HPP

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace pororo {

using Environment = std::vector<std::pair<std::string, std::string>>;

std::optional<std::vector<std::string>> split_command(std::string_view command);
bool spawn_detached(const std::vector<std::string> &arguments,
                    const Environment &extra_environment);
void reap_children();

}

#endif
