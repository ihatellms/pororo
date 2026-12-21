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

#ifndef PORORO_TUI_HPP
#define PORORO_TUI_HPP

#include "frontend.hpp"
#include "options.hpp"
#include "screen.hpp"

namespace pororo {

class TuiFrontend : public Frontend
{
public:
  explicit TuiFrontend(const Settings &settings);

  int input_descriptor() const override;
  std::vector<Command> read_input() override;
  bool render(const Status &status, Clock::time_point now) override;
  std::optional<Clock::time_point>
  next_wakeup(Clock::time_point now,
              Clock::duration until_deadline) const override;
  void ring_bell() override;

private:
  void draw_centered(int row, std::string_view text, attr_t attributes);
  void draw_clock(int row, const std::string &clock, attr_t attributes,
                  bool big);
  void draw_progress(int row, const Status &status, attr_t attributes);
  std::string session_text(const Status &status) const;
  std::string state_text(const Status &status) const;

  Screen screen_;
  bool compact_;
};

}

#endif
