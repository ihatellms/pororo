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
#include <config.h>
#endif

#include "notifier.hpp"

#ifdef HAVE_GIO
#include <gio/gio.h>
#endif

namespace pororo {

namespace {

class NullNotifier : public Notifier
{
public:
  void notify(const std::string &, const std::string &) override {}
};

#ifdef HAVE_GIO

constexpr const char *bus_name = "org.freedesktop.Notifications";
constexpr const char *object_path = "/org/freedesktop/Notifications";
constexpr const char *interface_name = "org.freedesktop.Notifications";
constexpr const char *open_action = "default";
constexpr int call_timeout_ms = 5000;
constexpr auto action_grace = std::chrono::seconds(2);

unsigned char urgency_byte(Urgency urgency)
{
  switch (urgency)
    {
    case Urgency::low:
      return 0;
    case Urgency::normal:
      return 1;
    case Urgency::critical:
      return 2;
    }
  return 1;
}

class DbusNotifier : public Notifier
{
public:
  DbusNotifier(const Settings &settings, std::unique_ptr<WindowFocus> focus)
    : urgency_(settings.urgency), timeout_ms_(settings.notify_timeout_ms),
      focus_(std::move(focus)), cancellable_(g_cancellable_new())
  {
    GError *error = nullptr;
    connection_ = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, &error);
    if (connection_ == nullptr)
      {
        record_error("cannot connect to the session bus", error);
        return;
      }
    if (focus_)
      subscription_ = g_dbus_connection_signal_subscribe(
          connection_, nullptr, interface_name, nullptr, object_path, nullptr,
          G_DBUS_SIGNAL_FLAGS_NONE, on_signal, this, nullptr);
  }

  ~DbusNotifier() override
  {
    g_cancellable_cancel(cancellable_);
    pump();
    if (subscription_ != 0)
      g_dbus_connection_signal_unsubscribe(connection_, subscription_);
    if (connection_ != nullptr)
      g_object_unref(connection_);
    g_object_unref(cancellable_);
  }

  void notify(const std::string &summary, const std::string &body) override
  {
    if (connection_ == nullptr)
      return;
    if (focus_ && focus_->is_active())
      return;

    GVariantBuilder actions;
    g_variant_builder_init(&actions, G_VARIANT_TYPE("as"));
    if (focus_)
      {
        g_variant_builder_add(&actions, "s", open_action);
        g_variant_builder_add(&actions, "s", "Open");
      }

    GVariantBuilder hints;
    g_variant_builder_init(&hints, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&hints, "{sv}", "urgency",
                          g_variant_new_byte(urgency_byte(urgency_)));
    g_variant_builder_add(&hints, "{sv}", "x-dunst-stack-tag",
                          g_variant_new_string(PACKAGE));
    g_variant_builder_add(&hints, "{sv}", "category",
                          g_variant_new_string("x-pororo.phase"));

    GVariant *parameters = g_variant_new(
        "(susssasa{sv}i)", PACKAGE, last_id_, "appointment-soon",
        summary.c_str(), body.c_str(), &actions, &hints, timeout_ms_);

    calls_in_flight_++;
    g_dbus_connection_call(connection_, bus_name, object_path, interface_name,
                           "Notify", parameters, G_VARIANT_TYPE("(u)"),
                           G_DBUS_CALL_FLAGS_NONE, call_timeout_ms,
                           cancellable_, on_notify_reply, this);
  }

  void pump() override
  {
    while (g_main_context_iteration(nullptr, FALSE))
      {
      }
  }

  void flush() override
  {
    if (connection_ != nullptr)
      g_dbus_connection_flush_sync(connection_, nullptr, nullptr);
    pump();
  }

  bool busy() const override
  {
    if (calls_in_flight_ > 0)
      return true;
    if (!awaiting_action_)
      return false;
    return timeout_ms_ == 0 || Clock::now() < awaiting_until_;
  }

  std::string warning() const override { return warning_; }

private:
  void record_error(const char *context, GError *error)
  {
    if (warning_.empty())
      warning_ = std::string(context) + ": "
                 + (error != nullptr ? error->message : "unknown error");
    if (error != nullptr)
      g_error_free(error);
  }

  static void on_notify_reply(GObject *source, GAsyncResult *result,
                              gpointer user_data)
  {
    GError *error = nullptr;
    GVariant *reply = g_dbus_connection_call_finish(G_DBUS_CONNECTION(source),
                                                    result, &error);
    if (error != nullptr && g_error_matches(error, G_IO_ERROR,
                                            G_IO_ERROR_CANCELLED))
      {
        g_error_free(error);
        return;
      }
    auto *self = static_cast<DbusNotifier *>(user_data);
    self->calls_in_flight_--;
    if (reply == nullptr)
      {
        self->record_error("cannot show a notification", error);
        return;
      }
    g_variant_get(reply, "(u)", &self->last_id_);
    g_variant_unref(reply);
    self->awaiting_action_ = self->focus_ != nullptr;
    self->awaiting_until_ = Clock::now()
                            + std::chrono::milliseconds(self->timeout_ms_)
                            + action_grace;
  }

  static void on_signal(GDBusConnection *, const gchar *, const gchar *,
                        const gchar *, const gchar *signal_name,
                        GVariant *parameters, gpointer user_data)
  {
    auto *self = static_cast<DbusNotifier *>(user_data);
    std::string_view name(signal_name);
    if (name == "ActionInvoked"
        && g_variant_is_of_type(parameters, G_VARIANT_TYPE("(us)")))
      {
        guint32 id = 0;
        const gchar *action = nullptr;
        g_variant_get(parameters, "(u&s)", &id, &action);
        if (id == self->last_id_ && std::string_view(action) == open_action)
          {
            self->focus_->activate();
            self->awaiting_action_ = false;
          }
      }
    else if (name == "NotificationClosed"
             && g_variant_is_of_type(parameters, G_VARIANT_TYPE("(uu)")))
      {
        guint32 id = 0;
        guint32 reason = 0;
        g_variant_get(parameters, "(uu)", &id, &reason);
        if (id == self->last_id_)
          self->awaiting_action_ = false;
      }
  }

  Urgency urgency_;
  int timeout_ms_;
  std::unique_ptr<WindowFocus> focus_;
  GCancellable *cancellable_;
  GDBusConnection *connection_ = nullptr;
  guint subscription_ = 0;
  guint32 last_id_ = 0;
  int calls_in_flight_ = 0;
  bool awaiting_action_ = false;
  Clock::time_point awaiting_until_{};
  std::string warning_;
};

#endif

}

bool notifications_supported()
{
#ifdef HAVE_GIO
  return true;
#else
  return false;
#endif
}

std::unique_ptr<Notifier> make_notifier(const Settings &settings,
                                        std::unique_ptr<WindowFocus> focus)
{
#ifdef HAVE_GIO
  if (settings.notify)
    return std::make_unique<DbusNotifier>(settings, std::move(focus));
#else
  static_cast<void>(settings);
  static_cast<void>(focus);
#endif
  return std::make_unique<NullNotifier>();
}

}
