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

#include "digits.hpp"

#include <array>

namespace pororo {

namespace {

using Glyph = std::array<std::string_view, big_text_height>;

constexpr int cell_width = 2;

constexpr std::array<Glyph, 10> digit_glyphs = { {
    { "###", "# #", "# #", "# #", "###" },
    { "  #", "  #", "  #", "  #", "  #" },
    { "###", "  #", "###", "#  ", "###" },
    { "###", "  #", "###", "  #", "###" },
    { "# #", "# #", "###", "  #", "  #" },
    { "###", "#  ", "###", "  #", "###" },
    { "###", "#  ", "###", "# #", "###" },
    { "###", "  #", "  #", "  #", "  #" },
    { "###", "# #", "###", "# #", "###" },
    { "###", "# #", "###", "  #", "###" },
} };

constexpr Glyph colon_glyph = { " ", "#", " ", "#", " " };
constexpr Glyph blank_glyph = { " ", " ", " ", " ", " " };

const Glyph &glyph_for(char character)
{
  if (character >= '0' && character <= '9')
    return digit_glyphs[static_cast<std::size_t>(character - '0')];
  if (character == ':')
    return colon_glyph;
  return blank_glyph;
}

}

std::vector<std::string> render_big_text(std::string_view text)
{
  std::vector<std::string> rows(big_text_height);
  for (std::size_t index = 0; index < text.size(); ++index)
    {
      const Glyph &glyph = glyph_for(text[index]);
      for (int row = 0; row < big_text_height; ++row)
        {
          if (index > 0)
            rows[row].append(cell_width, ' ');
          for (char cell : glyph[row])
            rows[row].append(cell_width, cell);
        }
    }
  return rows;
}

}
