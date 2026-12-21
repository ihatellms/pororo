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

#include "duration.hpp"

#include <charconv>
#include <cstdint>

namespace pororo {

namespace {

constexpr std::int64_t seconds_per_minute = 60;
constexpr std::int64_t seconds_per_hour = 3600;

bool is_digit(char character)
{
  return character >= '0' && character <= '9';
}

std::optional<std::int64_t> unit_seconds(char unit)
{
  switch (unit)
    {
    case 'h':
      return seconds_per_hour;
    case 'm':
      return seconds_per_minute;
    case 's':
      return 1;
    default:
      return std::nullopt;
    }
}

std::string two_digits(std::int64_t value)
{
  std::string text = std::to_string(value);
  return value < 10 ? "0" + text : text;
}

}

std::optional<Seconds> parse_duration(std::string_view text)
{
  if (text.empty())
    return std::nullopt;

  std::int64_t total = 0;
  std::int64_t previous_unit = seconds_per_hour + 1;
  std::size_t cursor = 0;
  bool bare_number = true;

  while (cursor < text.size())
    {
      std::size_t number_end = cursor;
      while (number_end < text.size() && is_digit(text[number_end]))
        ++number_end;
      if (number_end == cursor)
        return std::nullopt;

      std::int64_t amount = 0;
      auto [end, error] = std::from_chars(text.data() + cursor,
                                          text.data() + number_end, amount);
      if (error != std::errc() || end != text.data() + number_end)
        return std::nullopt;

      std::int64_t unit = seconds_per_minute;
      if (number_end < text.size())
        {
          auto parsed_unit = unit_seconds(text[number_end]);
          if (!parsed_unit || *parsed_unit >= previous_unit)
            return std::nullopt;
          unit = *parsed_unit;
          previous_unit = unit;
          bare_number = false;
          cursor = number_end + 1;
        }
      else
        {
          if (!bare_number)
            return std::nullopt;
          cursor = number_end;
        }

      if (amount > max_duration.count() / unit)
        return std::nullopt;
      total += amount * unit;
      if (total > max_duration.count())
        return std::nullopt;
    }

  return Seconds(total);
}

std::string format_clock(Seconds remaining)
{
  std::int64_t total = remaining.count() < 0 ? 0 : remaining.count();
  std::int64_t hours = total / seconds_per_hour;
  std::int64_t minutes = total % seconds_per_hour / seconds_per_minute;
  std::int64_t seconds = total % seconds_per_minute;
  if (hours > 0)
    return std::to_string(hours) + ":" + two_digits(minutes) + ":"
           + two_digits(seconds);
  return two_digits(minutes) + ":" + two_digits(seconds);
}

std::string format_duration(Seconds span)
{
  std::int64_t total = span.count() < 0 ? 0 : span.count();
  std::int64_t hours = total / seconds_per_hour;
  std::int64_t minutes = total % seconds_per_hour / seconds_per_minute;
  std::int64_t seconds = total % seconds_per_minute;
  std::string text;
  if (hours > 0)
    text += std::to_string(hours) + "h";
  if (minutes > 0)
    text += std::to_string(minutes) + "m";
  if (seconds > 0 || text.empty())
    text += std::to_string(seconds) + "s";
  return text;
}

}
