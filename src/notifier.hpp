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

#ifndef PORORO_NOTIFIER_HPP
#define PORORO_NOTIFIER_HPP

#include "focus.hpp"
#include "options.hpp"
#include "timer.hpp"

#include <memory>
#include <string>

namespace pororo {

class Notifier
{
public:
  virtual ~Notifier() = default;
  virtual void notify(const std::string &summary, const std::string &body) = 0;
  virtual void pump() {}
  virtual void flush() {}
  virtual bool busy() const { return false; }
  virtual std::string warning() const { return {}; }
};

bool notifications_supported();
std::unique_ptr<Notifier> make_notifier(const Settings &settings,
                                        std::unique_ptr<WindowFocus> focus);

}

#endif
