#include "include/xue_hua_navite_system_tray/xue_hua_navite_system_tray_plugin.h"

#include <flutter_linux/flutter_linux.h>
#include <gtk/gtk.h>

#include <chrono>
#include <cstring>
#include <string>

#include "icon/linux_tray_icon_loader.h"
#include "menu/linux_tray_menu_manager.h"
#include "models/app_indicator_category.h"
#include "models/app_indicator_status.h"
#include "state/linux_tray_state.h"
#include "window/linux_main_window_controller.h"
#include "xue_hua_navite_system_tray_plugin_private.h"

#define XUE_HUA_NAVITE_SYSTEM_TRAY_PLUGIN(obj)                              \
  (G_TYPE_CHECK_INSTANCE_CAST((obj),                                        \
                              xue_hua_navite_system_tray_plugin_get_type(), \
                              XueHuaNaviteSystemTrayPlugin))

namespace {

int64_t CurrentTimestampMs() {
  using namespace std::chrono;
  return duration_cast<milliseconds>(system_clock::now().time_since_epoch())
      .count();
}

const gchar *GetFlMapString(FlValue *map, const char *key,
                            const gchar *default_val = "") {
  if (!map || fl_value_get_type(map) != FL_VALUE_TYPE_MAP) {
    return default_val;
  }
  FlValue *v = fl_value_lookup_string(map, key);
  if (v && fl_value_get_type(v) == FL_VALUE_TYPE_STRING) {
    return fl_value_get_string(v);
  }
  return default_val;
}

bool GetFlMapBool(FlValue *map, const char *key, bool default_val = false) {
  if (!map || fl_value_get_type(map) != FL_VALUE_TYPE_MAP) {
    return default_val;
  }
  FlValue *v = fl_value_lookup_string(map, key);
  if (v && fl_value_get_type(v) == FL_VALUE_TYPE_BOOL) {
    return fl_value_get_bool(v);
  }
  return default_val;
}

}  // namespace

struct _XueHuaNaviteSystemTrayPlugin {
  GObject parent_instance;
  FlPluginRegistrar *registrar;
  FlMethodChannel *channel;

  gboolean using_app_indicator;
  void *app_indicator;

  G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  GtkStatusIcon *status_icon;
  G_GNUC_END_IGNORE_DEPRECATIONS

  GtkWidget *context_menu;
  LinuxTrayState *state;
};

G_DEFINE_TYPE(XueHuaNaviteSystemTrayPlugin, xue_hua_navite_system_tray_plugin,
              g_object_get_type())

static void EmitTrayEvent(XueHuaNaviteSystemTrayPlugin *self,
                          const char *event_type, const char *mouse_button,
                          const char *menu_item_id = nullptr,
                          const bool *checked = nullptr) {
  if (self->channel == nullptr) {
    return;
  }
  g_autoptr(FlValue) payload = fl_value_new_map();
  fl_value_set_string_take(payload, "type", fl_value_new_string(event_type));
  fl_value_set_string_take(payload, "mouseButton",
                           fl_value_new_string(mouse_button));
  fl_value_set_string_take(payload, "timestamp",
                           fl_value_new_int(CurrentTimestampMs()));

  if (menu_item_id != nullptr) {
    fl_value_set_string_take(payload, "menuItemId",
                             fl_value_new_string(menu_item_id));
  }
  if (checked != nullptr) {
    fl_value_set_string_take(payload, "checked", fl_value_new_bool(*checked));
  }

  fl_method_channel_invoke_method(self->channel, "onTrayEvent", payload,
                                  nullptr, nullptr, nullptr);
}

static void OnGtkMenuItemActivated(GtkMenuItem *menu_item, gpointer user_data) {
  auto *self = XUE_HUA_NAVITE_SYSTEM_TRAY_PLUGIN(user_data);
  if (self->state == nullptr || self->state->suppress_menu_signals) {
    return;
  }
  const char *item_id = static_cast<const char *>(
      g_object_get_data(G_OBJECT(menu_item), "xue_hua_item_id"));
  if (item_id == nullptr) {
    return;
  }

  auto it = self->state->menu_items.find(item_id);
  if (it == self->state->menu_items.end()) {
    return;
  }
  LinuxMenuItemEntry &entry = it->second;

  if (entry.type == "checkbox" && GTK_IS_CHECK_MENU_ITEM(menu_item)) {
    bool active =
        gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(menu_item));
    entry.checked = active;
    EmitTrayEvent(self, "menuItemClick", "left", item_id, &active);
  } else if (entry.type == "radio" && GTK_IS_CHECK_MENU_ITEM(menu_item)) {
    self->state->suppress_menu_signals = true;
    if (!entry.group_id.empty()) {
      LinuxTrayMenuManager::SyncRadioGroupSelection(self->state, entry.id,
                                                    entry.group_id);
    } else {
      entry.checked = true;
      gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(menu_item), TRUE);
    }
    self->state->suppress_menu_signals = false;
    bool checked_val = true;
    EmitTrayEvent(self, "menuItemClick", "left", item_id, &checked_val);
  } else {
    EmitTrayEvent(self, "menuItemClick", "left", item_id, nullptr);
  }
}

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
static void OnStatusIconActivate(GtkStatusIcon *status_icon,
                                 gpointer user_data) {
  auto *self = XUE_HUA_NAVITE_SYSTEM_TRAY_PLUGIN(user_data);
  EmitTrayEvent(self, "leftClick", "left");
  if (self->state != nullptr &&
      (self->state->menu_trigger == "leftClick" ||
       self->state->menu_trigger == "anyClick") &&
      self->context_menu != nullptr) {
    gtk_menu_popup_at_pointer(GTK_MENU(self->context_menu), nullptr);
  }
}

static void OnStatusIconPopupMenu(GtkStatusIcon *status_icon, guint button,
                                  guint activate_time, gpointer user_data) {
  auto *self = XUE_HUA_NAVITE_SYSTEM_TRAY_PLUGIN(user_data);
  EmitTrayEvent(self, "rightClick", "right");
  if (self->state != nullptr &&
      (self->state->menu_trigger == "rightClick" ||
       self->state->menu_trigger == "anyClick") &&
      self->context_menu != nullptr) {
    gtk_menu_popup(GTK_MENU(self->context_menu), nullptr, nullptr,
                   gtk_status_icon_position_menu, status_icon, button,
                   activate_time);
  }
}
G_GNUC_END_IGNORE_DEPRECATIONS

static void EnsureTrayBackend(XueHuaNaviteSystemTrayPlugin *self) {
  if (self->state == nullptr || self->app_indicator != nullptr ||
      self->status_icon != nullptr) {
    return;
  }

  if (self->state->indicator_api.Load()) {
    self->using_app_indicator = TRUE;
    self->app_indicator = self->state->indicator_api.app_indicator_new(
        "xue_hua_navite_system_tray", "application-x-executable",
        APP_INDICATOR_CATEGORY_APPLICATION_STATUS);
    self->state->indicator_api.app_indicator_set_status(
        self->app_indicator, APP_INDICATOR_STATUS_ACTIVE);
    if (self->context_menu == nullptr) {
      self->context_menu = gtk_menu_new();
      g_object_ref_sink(self->context_menu);
    }
    self->state->indicator_api.app_indicator_set_menu(
        self->app_indicator, GTK_MENU(self->context_menu));
  } else {
    self->using_app_indicator = FALSE;
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    self->status_icon =
        gtk_status_icon_new_from_icon_name("application-x-executable");
    g_signal_connect(self->status_icon, "activate",
                     G_CALLBACK(OnStatusIconActivate), self);
    g_signal_connect(self->status_icon, "popup-menu",
                     G_CALLBACK(OnStatusIconPopupMenu), self);
    G_GNUC_END_IGNORE_DEPRECATIONS
  }
}

FlMethodResponse *build_linux_capabilities_response(const gchar *backend_name,
                                                    gboolean is_app_indicator) {
  g_autoptr(FlValue) map = fl_value_new_map();
  fl_value_set_string_take(map, "platform", fl_value_new_string("linux"));
  fl_value_set_string_take(map, "backendName",
                           fl_value_new_string(backend_name));
  fl_value_set_string_take(map, "supportsInlineTitle",
                           fl_value_new_bool(is_app_indicator));
  fl_value_set_string_take(map, "supportsTemplateIcon",
                           fl_value_new_bool(FALSE));
  fl_value_set_string_take(map, "supportsSystemSymbol",
                           fl_value_new_bool(TRUE));
  fl_value_set_string_take(map, "supportsIconBounds",
                           fl_value_new_bool(!is_app_indicator));
  fl_value_set_string_take(map, "supportsLeftRightClickDistinction",
                           fl_value_new_bool(!is_app_indicator));
  fl_value_set_string_take(map, "supportsDoubleClick",
                           fl_value_new_bool(FALSE));
  fl_value_set_string_take(map, "supportsMiddleClick",
                           fl_value_new_bool(is_app_indicator));
  fl_value_set_string_take(map, "supportsMenuIcons", fl_value_new_bool(FALSE));
  fl_value_set_string_take(map, "supportsMenuShortcuts",
                           fl_value_new_bool(TRUE));
  fl_value_set_string_take(map, "supportsMenuTooltips",
                           fl_value_new_bool(FALSE));
  fl_value_set_string_take(map, "supportsProgrammaticMenuPopup",
                           fl_value_new_bool(!is_app_indicator));
  fl_value_set_string_take(map, "supportsDockVisibilityToggle",
                           fl_value_new_bool(FALSE));
  g_autofree gchar *notify_send_path = g_find_program_in_path("notify-send");
  fl_value_set_string_take(map, "supportsTrayNotification",
                           fl_value_new_bool(notify_send_path != nullptr));
  return FL_METHOD_RESPONSE(fl_method_success_response_new(map));
}

static void xue_hua_navite_system_tray_plugin_handle_method_call(
    XueHuaNaviteSystemTrayPlugin *self, FlMethodCall *method_call) {
  g_autoptr(FlMethodResponse) response = nullptr;
  const gchar *method = fl_method_call_get_name(method_call);
  FlValue *args = fl_method_call_get_args(method_call);

  if (self->state == nullptr) {
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
    fl_method_call_respond(method_call, response, nullptr);
    return;
  }

  if (strcmp(method, "initSystemTray") == 0) {
    EnsureTrayBackend(self);
    self->state->menu_trigger =
        GetFlMapString(args, "menuTrigger", "rightClick");

    FlValue *icon_map = (args && fl_value_get_type(args) == FL_VALUE_TYPE_MAP)
                            ? fl_value_lookup_string(args, "icon")
                            : nullptr;
    if (icon_map != nullptr) {
      LinuxTrayIconLoader::ApplyTrayIcon(
          self->state, self->using_app_indicator != FALSE, self->app_indicator,
          self->status_icon, icon_map);
    }

    const gchar *title = GetFlMapString(args, "title", "");
    const gchar *tooltip = GetFlMapString(args, "toolTip", "");
    if (self->using_app_indicator && self->app_indicator != nullptr) {
      if (self->state->indicator_api.app_indicator_set_label != nullptr) {
        self->state->indicator_api.app_indicator_set_label(self->app_indicator,
                                                           title, "");
      }
      if (self->state->indicator_api.app_indicator_set_title != nullptr) {
        self->state->indicator_api.app_indicator_set_title(
            self->app_indicator, strlen(tooltip) > 0 ? tooltip : title);
      }
    } else if (self->status_icon != nullptr) {
      G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      gtk_status_icon_set_tooltip_text(
          self->status_icon, strlen(tooltip) > 0 ? tooltip : title);
      G_GNUC_END_IGNORE_DEPRECATIONS
    }

    bool visible = GetFlMapBool(args, "visible", true);
    if (self->using_app_indicator && self->app_indicator != nullptr) {
      self->state->indicator_api.app_indicator_set_status(
          self->app_indicator,
          visible ? APP_INDICATOR_STATUS_ACTIVE : APP_INDICATOR_STATUS_PASSIVE);
    } else if (self->status_icon != nullptr) {
      G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      gtk_status_icon_set_visible(self->status_icon, visible);
      G_GNUC_END_IGNORE_DEPRECATIONS
    }

    FlValue *menu_items = (args && fl_value_get_type(args) == FL_VALUE_TYPE_MAP)
                              ? fl_value_lookup_string(args, "menuItems")
                              : nullptr;
    if (menu_items != nullptr) {
      LinuxTrayMenuManager::RebuildContextMenu(
          &self->context_menu, self->state, self->using_app_indicator != FALSE,
          self->app_indicator, menu_items, G_CALLBACK(OnGtkMenuItemActivated),
          self);
    }

    g_autoptr(FlValue) ok = fl_value_new_bool(TRUE);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(ok));
  } else if (strcmp(method, "setIcon") == 0) {
    EnsureTrayBackend(self);
    LinuxTrayIconLoader::ApplyTrayIcon(
        self->state, self->using_app_indicator != FALSE, self->app_indicator,
        self->status_icon, args);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "setTitle") == 0) {
    EnsureTrayBackend(self);
    const gchar *title = GetFlMapString(args, "title", "");
    if (self->using_app_indicator && self->app_indicator != nullptr &&
        self->state->indicator_api.app_indicator_set_label != nullptr) {
      self->state->indicator_api.app_indicator_set_label(self->app_indicator,
                                                         title, "");
    }
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "setToolTip") == 0) {
    EnsureTrayBackend(self);
    const gchar *tooltip = GetFlMapString(args, "toolTip", "");
    if (self->using_app_indicator && self->app_indicator != nullptr &&
        self->state->indicator_api.app_indicator_set_title != nullptr) {
      self->state->indicator_api.app_indicator_set_title(self->app_indicator,
                                                         tooltip);
    } else if (self->status_icon != nullptr) {
      G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      gtk_status_icon_set_tooltip_text(self->status_icon, tooltip);
      G_GNUC_END_IGNORE_DEPRECATIONS
    }
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "setMenuTrigger") == 0) {
    self->state->menu_trigger =
        GetFlMapString(args, "menuTrigger", "rightClick");
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "setVisible") == 0) {
    bool visible = GetFlMapBool(args, "visible", true);
    if (self->using_app_indicator && self->app_indicator != nullptr) {
      self->state->indicator_api.app_indicator_set_status(
          self->app_indicator,
          visible ? APP_INDICATOR_STATUS_ACTIVE : APP_INDICATOR_STATUS_PASSIVE);
    } else if (self->status_icon != nullptr) {
      G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      gtk_status_icon_set_visible(self->status_icon, visible);
      G_GNUC_END_IGNORE_DEPRECATIONS
    }
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "setContextMenu") == 0) {
    FlValue *menu_items = (args && fl_value_get_type(args) == FL_VALUE_TYPE_MAP)
                              ? fl_value_lookup_string(args, "menuItems")
                              : nullptr;
    LinuxTrayMenuManager::RebuildContextMenu(
        &self->context_menu, self->state, self->using_app_indicator != FALSE,
        self->app_indicator, menu_items, G_CALLBACK(OnGtkMenuItemActivated),
        self);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "updateMenuItem") == 0) {
    LinuxTrayMenuManager::UpdateMenuItem(self->state, args);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "popUpContextMenu") == 0) {
    if (!self->using_app_indicator && self->context_menu != nullptr) {
      gtk_menu_popup_at_pointer(GTK_MENU(self->context_menu), nullptr);
    }
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "dismissContextMenu") == 0) {
    if (self->context_menu != nullptr) {
      gtk_menu_popdown(GTK_MENU(self->context_menu));
    }
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "getBounds") == 0) {
    GdkRectangle area{};
    gboolean has_rect = FALSE;
    if (!self->using_app_indicator && self->status_icon != nullptr) {
      G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      has_rect = gtk_status_icon_get_geometry(self->status_icon, nullptr, &area,
                                              nullptr);
      G_GNUC_END_IGNORE_DEPRECATIONS
    }
    if (has_rect) {
      g_autoptr(FlValue) bounds = fl_value_new_map();
      fl_value_set_string_take(bounds, "x", fl_value_new_float(area.x));
      fl_value_set_string_take(bounds, "y", fl_value_new_float(area.y));
      fl_value_set_string_take(bounds, "width", fl_value_new_float(area.width));
      fl_value_set_string_take(bounds, "height",
                               fl_value_new_float(area.height));
      response = FL_METHOD_RESPONSE(fl_method_success_response_new(bounds));
    } else {
      response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
    }
  } else if (strcmp(method, "showNotification") == 0) {
    const gchar *title = GetFlMapString(args, "title", "");
    const gchar *message = GetFlMapString(args, "message", "");
    g_autofree gchar *notify_send_path = g_find_program_in_path("notify-send");
    gboolean spawned = FALSE;
    if (notify_send_path != nullptr) {
      gchar *argv[] = {
          notify_send_path,
          const_cast<gchar *>(title),
          const_cast<gchar *>(message),
          nullptr,
      };
      spawned = g_spawn_async(nullptr, argv, nullptr, G_SPAWN_DEFAULT, nullptr,
                              nullptr, nullptr, nullptr);
    }
    g_autoptr(FlValue) res = fl_value_new_bool(spawned);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(res));
  } else if (strcmp(method, "setDockIconVisible") == 0) {
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "showMainWindow") == 0) {
    LinuxMainWindowController::ShowMainWindow(
        self->registrar, GetFlMapBool(args, "focus", true));
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "hideMainWindow") == 0) {
    LinuxMainWindowController::HideMainWindow(self->registrar);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "isMainWindowVisible") == 0) {
    gboolean vis =
        LinuxMainWindowController::IsMainWindowVisible(self->registrar);
    g_autoptr(FlValue) val = fl_value_new_bool(vis);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(val));
  } else if (strcmp(method, "getCapabilities") == 0) {
    bool has_ai = self->state->indicator_api.Load();
    response = build_linux_capabilities_response(
        has_ai ? self->state->indicator_api.backend_name : "GtkStatusIcon",
        has_ai);
  } else if (strcmp(method, "destroy") == 0) {
    if (self->using_app_indicator && self->app_indicator != nullptr) {
      self->state->indicator_api.app_indicator_set_status(
          self->app_indicator, APP_INDICATOR_STATUS_PASSIVE);
    }
    if (self->status_icon != nullptr) {
      G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      gtk_status_icon_set_visible(self->status_icon, FALSE);
      G_GNUC_END_IGNORE_DEPRECATIONS
    }
    LinuxTrayMenuManager::ClearContextMenu(
        &self->context_menu, self->state, self->using_app_indicator != FALSE,
        self->app_indicator);
    self->state->CleanupTempIconFiles();
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else {
    response = FL_METHOD_RESPONSE(fl_method_not_implemented_response_new());
  }

  fl_method_call_respond(method_call, response, nullptr);
}

static void xue_hua_navite_system_tray_plugin_dispose(GObject *object) {
  auto *self = XUE_HUA_NAVITE_SYSTEM_TRAY_PLUGIN(object);
  if (self->context_menu != nullptr) {
    gtk_widget_destroy(self->context_menu);
    g_object_unref(self->context_menu);
    self->context_menu = nullptr;
  }
  if (self->status_icon != nullptr) {
    g_object_unref(self->status_icon);
    self->status_icon = nullptr;
  }
  if (self->app_indicator != nullptr) {
    g_object_unref(G_OBJECT(self->app_indicator));
    self->app_indicator = nullptr;
  }
  // Release C++ state (temp PNG cleanup + dlclose) only after GTK/AppIndicator
  // objects referencing the library have been unreffed.
  delete self->state;
  self->state = nullptr;

  g_clear_object(&self->channel);
  g_clear_object(&self->registrar);
  G_OBJECT_CLASS(xue_hua_navite_system_tray_plugin_parent_class)
      ->dispose(object);
}

static void xue_hua_navite_system_tray_plugin_class_init(
    XueHuaNaviteSystemTrayPluginClass *klass) {
  G_OBJECT_CLASS(klass)->dispose = xue_hua_navite_system_tray_plugin_dispose;
}

static void xue_hua_navite_system_tray_plugin_init(
    XueHuaNaviteSystemTrayPlugin *self) {
  self->state = new LinuxTrayState();
}

static void method_call_cb(FlMethodChannel *channel, FlMethodCall *method_call,
                           gpointer user_data) {
  XueHuaNaviteSystemTrayPlugin *plugin =
      XUE_HUA_NAVITE_SYSTEM_TRAY_PLUGIN(user_data);
  xue_hua_navite_system_tray_plugin_handle_method_call(plugin, method_call);
}

void xue_hua_navite_system_tray_plugin_register_with_registrar(
    FlPluginRegistrar *registrar) {
  XueHuaNaviteSystemTrayPlugin *plugin = XUE_HUA_NAVITE_SYSTEM_TRAY_PLUGIN(
      g_object_new(xue_hua_navite_system_tray_plugin_get_type(), nullptr));

  plugin->registrar = FL_PLUGIN_REGISTRAR(g_object_ref(registrar));

  g_autoptr(FlStandardMethodCodec) codec = fl_standard_method_codec_new();
  plugin->channel =
      fl_method_channel_new(fl_plugin_registrar_get_messenger(registrar),
                            "xue_hua_navite_system_tray",
                            FL_METHOD_CODEC(codec));
  fl_method_channel_set_method_call_handler(
      plugin->channel, method_call_cb, g_object_ref(plugin), g_object_unref);

  g_object_unref(plugin);
}
