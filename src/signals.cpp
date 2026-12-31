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
#include "config.h"
#endif

#include "signals.hpp"

#include <cerrno>
#include <fcntl.h>
#include <stdexcept>
#include <string>
#include <cstring>
#include <unistd.h>

namespace pororo {

namespace {

volatile sig_atomic_t signal_write_end = -1;

constexpr int handled_signals[]
    = { SIGUSR1, SIGUSR2, SIGINT, SIGTERM, SIGHUP, SIGCHLD };

int create_signal_pipe(int ends[2])
{
#if defined(HAVE_PIPE2) && !defined(__APPLE__)
  return pipe2(ends, O_CLOEXEC | O_NONBLOCK);
#else
  if (pipe(ends) != 0)
    return -1;
  for (int i = 0; i < 2; ++i)
    {
      int fd_flags = fcntl(ends[i], F_GETFD, 0);
      int fl_flags = fcntl(ends[i], F_GETFL, 0);
      if (fd_flags == -1 || fl_flags == -1
          || fcntl(ends[i], F_SETFD, fd_flags | FD_CLOEXEC) == -1
          || fcntl(ends[i], F_SETFL, fl_flags | O_NONBLOCK) == -1)
        {
          int saved_errno = errno;
          close(ends[0]);
          close(ends[1]);
          errno = saved_errno;
          return -1;
        }
    }
  return 0;
#endif
}

extern "C" void forward_signal(int signal_number)
{
  int saved_errno = errno;
  unsigned char byte = static_cast<unsigned char>(signal_number);
  if (signal_write_end >= 0)
    {
      ssize_t written = write(signal_write_end, &byte, 1);
      static_cast<void>(written);
    }
  errno = saved_errno;
}

}

SignalPipe::SignalPipe()
{
  int ends[2];
  if (create_signal_pipe(ends) != 0)
    throw std::runtime_error(std::string("cannot create pipe: ")
                             + std::strerror(errno));
  read_end_ = ends[0];
  write_end_ = ends[1];
  signal_write_end = write_end_;

  struct sigaction action = {};
  action.sa_handler = forward_signal;
  sigemptyset(&action.sa_mask);
  for (int signal_number : handled_signals)
    sigaddset(&action.sa_mask, signal_number);
  action.sa_flags = SA_RESTART;
  for (int signal_number : handled_signals)
    {
      struct sigaction previous = {};
      sigaction(signal_number, &action, &previous);
      previous_.emplace_back(signal_number, previous);
    }

  struct sigaction ignore = {};
  ignore.sa_handler = SIG_IGN;
  sigemptyset(&ignore.sa_mask);
  struct sigaction previous_pipe = {};
  sigaction(SIGPIPE, &ignore, &previous_pipe);
  previous_.emplace_back(SIGPIPE, previous_pipe);
}

SignalPipe::~SignalPipe()
{
  for (const auto &[signal_number, previous] : previous_)
    sigaction(signal_number, &previous, nullptr);
  signal_write_end = -1;
  close(read_end_);
  close(write_end_);
}

std::vector<int> SignalPipe::drain()
{
  std::vector<int> received;
  unsigned char buffer[64];
  ssize_t count = 0;
  while ((count = read(read_end_, buffer, sizeof buffer)) > 0)
    for (ssize_t index = 0; index < count; ++index)
      received.push_back(buffer[index]);
  return received;
}

}
