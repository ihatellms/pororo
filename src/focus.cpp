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

#include "focus.hpp"

#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string_view>
#include <vector>
#include <xcb/xcb.h>

namespace pororo {

namespace {

constexpr std::uint32_t source_indication_pager = 2;

xcb_atom_t intern_atom(xcb_connection_t *connection, std::string_view name)
{
  xcb_intern_atom_cookie_t cookie = xcb_intern_atom(
      connection, 0, static_cast<std::uint16_t>(name.size()), name.data());
  xcb_intern_atom_reply_t *reply
      = xcb_intern_atom_reply(connection, cookie, nullptr);
  if (reply == nullptr)
    return XCB_ATOM_NONE;
  xcb_atom_t atom = reply->atom;
  std::free(reply);
  return atom;
}

class XcbWindowFocus : public WindowFocus
{
public:
  XcbWindowFocus(xcb_connection_t *connection, xcb_window_t root,
                 xcb_window_t terminal)
    : connection_(connection), root_(root)
  {
    active_atom_ = intern_atom(connection_, "_NET_ACTIVE_WINDOW");
    wm_state_atom_ = intern_atom(connection_, "WM_STATE");
    ancestors_ = ancestry(terminal);
    target_ = client_window();
  }

  ~XcbWindowFocus() override { xcb_disconnect(connection_); }

  bool is_active() override
  {
    xcb_window_t active = active_window();
    for (xcb_window_t window : ancestors_)
      if (window == active)
        return true;
    return false;
  }

  bool usable() const
  {
    return active_atom_ != XCB_ATOM_NONE && target_ != XCB_WINDOW_NONE;
  }

  void activate() override
  {
    if (!usable())
      return;
    xcb_client_message_event_t event = {};
    event.response_type = XCB_CLIENT_MESSAGE;
    event.format = 32;
    event.window = target_;
    event.type = active_atom_;
    event.data.data32[0] = source_indication_pager;
    event.data.data32[1] = XCB_CURRENT_TIME;
    xcb_send_event(connection_, 0, root_,
                   XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT
                       | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY,
                   reinterpret_cast<const char *>(&event));
    xcb_flush(connection_);
  }

private:
  std::vector<xcb_window_t> ancestry(xcb_window_t window)
  {
    std::vector<xcb_window_t> chain;
    while (window != XCB_WINDOW_NONE && window != root_)
      {
        chain.push_back(window);
        xcb_query_tree_reply_t *tree = xcb_query_tree_reply(
            connection_, xcb_query_tree(connection_, window), nullptr);
        if (tree == nullptr)
          break;
        window = tree->parent;
        std::free(tree);
      }
    return chain;
  }

  bool has_wm_state(xcb_window_t window)
  {
    xcb_get_property_reply_t *reply = xcb_get_property_reply(
        connection_,
        xcb_get_property(connection_, 0, window, wm_state_atom_,
                         XCB_GET_PROPERTY_TYPE_ANY, 0, 0),
        nullptr);
    if (reply == nullptr)
      return false;
    bool present = reply->type != XCB_ATOM_NONE;
    std::free(reply);
    return present;
  }

  xcb_window_t client_window()
  {
    for (xcb_window_t window : ancestors_)
      if (has_wm_state(window))
        return window;
    if (ancestors_.empty())
      return XCB_WINDOW_NONE;
    return ancestors_.front();
  }

  xcb_window_t active_window()
  {
    xcb_get_property_reply_t *reply = xcb_get_property_reply(
        connection_,
        xcb_get_property(connection_, 0, root_, active_atom_,
                         XCB_ATOM_WINDOW, 0, 1),
        nullptr);
    if (reply == nullptr)
      return XCB_WINDOW_NONE;
    xcb_window_t active = XCB_WINDOW_NONE;
    if (xcb_get_property_value_length(reply)
        >= static_cast<int>(sizeof(xcb_window_t)))
      std::memcpy(&active, xcb_get_property_value(reply), sizeof active);
    std::free(reply);
    return active;
  }

  xcb_connection_t *connection_;
  xcb_window_t root_;
  xcb_atom_t active_atom_ = XCB_ATOM_NONE;
  xcb_atom_t wm_state_atom_ = XCB_ATOM_NONE;
  std::vector<xcb_window_t> ancestors_;
  xcb_window_t target_ = XCB_WINDOW_NONE;
};

}

std::unique_ptr<WindowFocus> open_window_focus()
{
  const char *window_text = std::getenv("WINDOWID");
  if (window_text == nullptr || *window_text == '\0')
    return nullptr;
  std::string_view text(window_text);
  std::uint32_t terminal = 0;
  auto [end, error]
      = std::from_chars(text.data(), text.data() + text.size(), terminal);
  if (error != std::errc() || end != text.data() + text.size() || terminal == 0)
    return nullptr;

  int screen_number = 0;
  xcb_connection_t *connection = xcb_connect(nullptr, &screen_number);
  if (xcb_connection_has_error(connection))
    {
      xcb_disconnect(connection);
      return nullptr;
    }
  xcb_screen_iterator_t screens
      = xcb_setup_roots_iterator(xcb_get_setup(connection));
  for (int index = 0; index < screen_number && screens.rem > 0; ++index)
    xcb_screen_next(&screens);
  if (screens.rem == 0)
    {
      xcb_disconnect(connection);
      return nullptr;
    }
  auto focus = std::make_unique<XcbWindowFocus>(connection,
                                                screens.data->root, terminal);
  if (!focus->usable())
    return nullptr;
  return focus;
}

}
