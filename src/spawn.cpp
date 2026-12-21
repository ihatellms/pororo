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

#include "spawn.hpp"

#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

namespace pororo {

namespace {

std::vector<std::string> build_environment(const Environment &extra_environment)
{
  std::vector<std::string> entries;
  for (char **entry = environ; *entry != nullptr; ++entry)
    {
      std::string_view existing(*entry);
      bool overridden = false;
      for (const auto &[name, value] : extra_environment)
        if (existing.starts_with(name + "="))
          overridden = true;
      if (!overridden)
        entries.emplace_back(existing);
    }
  for (const auto &[name, value] : extra_environment)
    entries.push_back(name + "=" + value);
  return entries;
}

std::vector<char *> pointer_array(std::vector<std::string> &strings)
{
  std::vector<char *> pointers;
  pointers.reserve(strings.size() + 1);
  for (std::string &text : strings)
    pointers.push_back(text.data());
  pointers.push_back(nullptr);
  return pointers;
}

}

std::optional<std::vector<std::string>> split_command(std::string_view command)
{
  std::vector<std::string> arguments;
  std::string current;
  bool in_word = false;
  char quote = '\0';

  for (std::size_t cursor = 0; cursor < command.size(); ++cursor)
    {
      char character = command[cursor];
      if (quote == '\'')
        {
          if (character == '\'')
            quote = '\0';
          else
            current += character;
          continue;
        }
      if (character == '\\')
        {
          if (++cursor == command.size())
            return std::nullopt;
          current += command[cursor];
          in_word = true;
          continue;
        }
      if (quote == '"')
        {
          if (character == '"')
            quote = '\0';
          else
            current += character;
          continue;
        }
      if (character == '\'' || character == '"')
        {
          quote = character;
          in_word = true;
          continue;
        }
      if (character == ' ' || character == '\t' || character == '\n')
        {
          if (in_word)
            arguments.push_back(std::move(current));
          current.clear();
          in_word = false;
          continue;
        }
      current += character;
      in_word = true;
    }

  if (quote != '\0')
    return std::nullopt;
  if (in_word)
    arguments.push_back(std::move(current));
  if (arguments.empty())
    return std::nullopt;
  return arguments;
}

bool spawn_detached(const std::vector<std::string> &arguments,
                    const Environment &extra_environment)
{
  if (arguments.empty())
    return false;

  std::vector<std::string> argument_copy = arguments;
  std::vector<std::string> environment = build_environment(extra_environment);
  std::vector<char *> argv = pointer_array(argument_copy);
  std::vector<char *> envp = pointer_array(environment);

  posix_spawn_file_actions_t file_actions;
  posix_spawnattr_t attributes;
  posix_spawn_file_actions_init(&file_actions);
  posix_spawnattr_init(&attributes);

  for (int descriptor : { STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO })
    posix_spawn_file_actions_addopen(&file_actions, descriptor, "/dev/null",
                                     descriptor == STDIN_FILENO ? O_RDONLY
                                                                : O_WRONLY,
                                     0);

  sigset_t default_signals;
  sigset_t empty_mask;
  sigfillset(&default_signals);
  sigemptyset(&empty_mask);
  posix_spawnattr_setsigdefault(&attributes, &default_signals);
  posix_spawnattr_setsigmask(&attributes, &empty_mask);
  posix_spawnattr_setpgroup(&attributes, 0);
  posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGDEF
                                            | POSIX_SPAWN_SETSIGMASK
                                            | POSIX_SPAWN_SETPGROUP);

  pid_t child = 0;
  int result = posix_spawnp(&child, argv[0], &file_actions, &attributes,
                            argv.data(), envp.data());

  posix_spawnattr_destroy(&attributes);
  posix_spawn_file_actions_destroy(&file_actions);
  return result == 0;
}

void reap_children()
{
  int saved_errno = errno;
  while (waitpid(-1, nullptr, WNOHANG) > 0)
    {
    }
  errno = saved_errno;
}

}
