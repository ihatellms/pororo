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

#include "tui.hpp"
#include "digits.hpp"

#include <algorithm>
#include <cstdlib>
#include <cwchar>
#include <unistd.h>

namespace pororo {

namespace {

constexpr int max_progress_width = 50;
constexpr int big_layout_rows = 13;
constexpr int compact_layout_rows = 8;
constexpr auto redraw_margin = std::chrono::milliseconds(5);

ColorPair phase_color(Phase phase)
{
  switch (phase)
    {
    case Phase::work:
      return pair_work;
    case Phase::short_break:
      return pair_short_break;
    case Phase::long_break:
      return pair_long_break;
    }
  return pair_work;
}

std::wstring widen(std::string_view text)
{
  std::string copy(text);
  std::size_t length = std::mbstowcs(nullptr, copy.c_str(), 0);
  if (length == static_cast<std::size_t>(-1))
    return std::wstring(text.begin(), text.end());
  std::wstring wide(length, L'\0');
  std::mbstowcs(wide.data(), copy.c_str(), length);
  return wide;
}

int cell_width(const std::wstring &text)
{
  int width = wcswidth(text.c_str(), text.size());
  return width < 0 ? static_cast<int>(text.size()) : width;
}

int display_width(std::string_view text)
{
  return cell_width(widen(text));
}

}

TuiFrontend::TuiFrontend(const Settings &settings)
  : screen_(settings.color), compact_(settings.compact)
{
}

int TuiFrontend::input_descriptor() const
{
  return STDIN_FILENO;
}

std::vector<Command> TuiFrontend::read_input()
{
  std::vector<Command> commands;
  int key = 0;
  while ((key = getch()) != ERR)
    {
      if (key == ' ')
        commands.push_back(Command::toggle);
      else if (key == 'q' || key == 'Q')
        commands.push_back(Command::quit);
    }
  return commands;
}

void TuiFrontend::draw_centered(int row, std::string_view text,
                                attr_t attributes)
{
  if (row < 0 || row >= LINES)
    return;
  std::wstring wide = widen(text);
  while (!wide.empty() && cell_width(wide) > COLS)
    wide.pop_back();
  int column = std::max(0, (COLS - cell_width(wide)) / 2);
  attron(attributes);
  mvaddnwstr(row, column, wide.c_str(), static_cast<int>(wide.size()));
  attroff(attributes);
}

void TuiFrontend::draw_clock(int row, const std::string &clock,
                             attr_t attributes, bool big)
{
  if (!big)
    {
      draw_centered(row, clock, attributes | A_BOLD);
      return;
    }
  std::vector<std::string> rows = render_big_text(clock);
  int width = display_width(rows.front());
  int column = std::max(0, (COLS - width) / 2);
  for (int offset = 0; offset < big_text_height; ++offset)
    for (int cell = 0; cell < width && column + cell < COLS; ++cell)
      if (rows[offset][cell] == '#')
        mvaddch(row + offset, column + cell, ' ' | attributes | A_REVERSE);
}

void TuiFrontend::draw_progress(int row, const Status &status,
                                attr_t attributes)
{
  int width = std::min(max_progress_width, COLS - 4);
  if (width <= 0 || status.length.count() <= 0)
    return;
  int filled = static_cast<int>(status.elapsed.count() * width
                                / status.length.count());
  int column = (COLS - width) / 2;
  for (int cell = 0; cell < width; ++cell)
    {
      if (cell < filled)
        mvaddch(row, column + cell, ' ' | attributes | A_REVERSE);
      else
        mvaddch(row, column + cell, '-' | screen_.color(pair_dim));
    }
}

std::string TuiFrontend::session_text(const Status &status) const
{
  std::string text = "Session " + std::to_string(std::max(1u, status.session));
  if (status.cycles > 0)
    text += " of " + std::to_string(status.cycles);
  text += "  \xc2\xb7  long break every " + std::to_string(status.interval);
  return text;
}

std::string TuiFrontend::state_text(const Status &status) const
{
  switch (status.state)
    {
    case RunState::paused:
      return "paused";
    case RunState::waiting:
      return "press space to start";
    case RunState::running:
    case RunState::finished:
      break;
    }
  return "";
}

bool TuiFrontend::render(const Status &status, Clock::time_point)
{
  erase();
  attr_t accent = screen_.color(phase_color(status.phase));
  std::string clock = format_clock(status.remaining);
  int big_width = display_width(render_big_text(clock).front());
  bool big = !compact_ && LINES >= big_layout_rows && COLS >= big_width + 2;
  int height = big ? big_layout_rows : compact_layout_rows;
  int row = std::max(0, (LINES - height) / 2);

  if (!status.label.empty())
    draw_centered(row, status.label, A_BOLD);
  ++row;
  draw_centered(row++, phase_title(status.phase), accent | A_BOLD);
  draw_centered(row++, state_text(status), screen_.color(pair_dim));
  draw_clock(row, clock, accent, big);
  row += big ? big_text_height + 1 : 2;
  draw_progress(row++, status, accent);
  ++row;
  draw_centered(row, session_text(status), screen_.color(pair_dim));
  draw_centered(LINES - 1, "space pause  \xc2\xb7  q quit",
                screen_.color(pair_dim));
  refresh();
  return true;
}

std::optional<Clock::time_point>
TuiFrontend::next_wakeup(Clock::time_point now,
                         Clock::duration until_deadline) const
{
  if (until_deadline == Clock::duration::max())
    return std::nullopt;
  auto fraction = until_deadline % std::chrono::seconds(1);
  return now + fraction + redraw_margin;
}

void TuiFrontend::ring_bell()
{
  beep();
}

}
