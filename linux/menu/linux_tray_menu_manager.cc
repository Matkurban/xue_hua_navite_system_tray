#include "linux_tray_menu_manager.h"

namespace {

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

std::string LinuxTrayMenuManager::FormatDisplayLabel(
    const std::string &label, const std::string &shortcut_label) {
  return shortcut_label.empty() ? label : (label + "  (" + shortcut_label + ")");
}

void LinuxTrayMenuManager::SyncRadioGroupSelection(
    LinuxTrayState *state, const std::string &selected_id,
    const std::string &group_id) {
  if (state == nullptr || group_id.empty()) {
    return;
  }
  for (auto &pair : state->menu_items) {
    LinuxMenuItemEntry &other = pair.second;
    if (other.type == "radio" && other.group_id == group_id &&
        GTK_IS_CHECK_MENU_ITEM(other.widget)) {
      bool is_target = (other.id == selected_id);
      other.checked = is_target;
      gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(other.widget),
                                     is_target);
    }
  }
}

GtkWidget *LinuxTrayMenuManager::BuildMenuHierarchy(
    LinuxTrayState *state, FlValue *items_list, GCallback activate_callback,
    gpointer callback_user_data) {
  GtkWidget *menu = gtk_menu_new();
  if (state == nullptr || !items_list ||
      fl_value_get_type(items_list) != FL_VALUE_TYPE_LIST) {
    return menu;
  }

  size_t count = fl_value_get_length(items_list);
  for (size_t i = 0; i < count; ++i) {
    FlValue *item_map = fl_value_get_list_value(items_list, i);
    if (!item_map || fl_value_get_type(item_map) != FL_VALUE_TYPE_MAP) {
      continue;
    }

    std::string type = GetFlMapString(item_map, "type", "action");
    std::string id = GetFlMapString(item_map, "id");

    if (type == "separator") {
      GtkWidget *sep = gtk_separator_menu_item_new();
      gtk_widget_show(sep);
      gtk_menu_shell_append(GTK_MENU_SHELL(menu), sep);
      continue;
    }

    std::string label = GetFlMapString(item_map, "label");
    std::string shortcut_label = GetFlMapString(item_map, "shortcutLabel");
    std::string display_label = FormatDisplayLabel(label, shortcut_label);

    GtkWidget *item_widget = nullptr;
    bool checked = GetFlMapBool(item_map, "checked", false);

    if (type == "checkbox" || type == "radio") {
      item_widget = gtk_check_menu_item_new_with_label(display_label.c_str());
      if (type == "radio") {
        gtk_check_menu_item_set_draw_as_radio(GTK_CHECK_MENU_ITEM(item_widget),
                                              TRUE);
      }
      gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item_widget), checked);
    } else {
      item_widget = gtk_menu_item_new_with_label(display_label.c_str());
    }

    bool enabled =
        (type == "header") ? false : GetFlMapBool(item_map, "enabled", true);
    gtk_widget_set_sensitive(item_widget, enabled);

    if (type == "submenu") {
      FlValue *children = fl_value_lookup_string(item_map, "children");
      GtkWidget *sub_menu = BuildMenuHierarchy(state, children,
                                               activate_callback,
                                               callback_user_data);
      gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_widget), sub_menu);
    } else if (type != "header") {
      g_object_set_data_full(G_OBJECT(item_widget), "xue_hua_item_id",
                             g_strdup(id.c_str()), g_free);
      g_signal_connect(item_widget, "activate", activate_callback,
                       callback_user_data);
    }

    gtk_widget_show(item_widget);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_widget);

    LinuxMenuItemEntry entry;
    entry.id = id;
    entry.type = type;
    entry.group_id = GetFlMapString(item_map, "groupId");
    entry.shortcut_label = shortcut_label;
    entry.checked = checked;
    entry.widget = item_widget;
    state->menu_items[id] = entry;
  }

  return menu;
}

void LinuxTrayMenuManager::RebuildContextMenu(
    GtkWidget **context_menu, LinuxTrayState *state, bool using_app_indicator,
    void *app_indicator, FlValue *items_list, GCallback activate_callback,
    gpointer callback_user_data) {
  if (state == nullptr || context_menu == nullptr) {
    return;
  }

  state->menu_items.clear();
  if (*context_menu != nullptr) {
    gtk_widget_destroy(*context_menu);
    g_object_unref(*context_menu);
    *context_menu = nullptr;
  }

  *context_menu = BuildMenuHierarchy(state, items_list, activate_callback,
                                     callback_user_data);
  g_object_ref_sink(*context_menu);

  if (using_app_indicator && app_indicator != nullptr &&
      state->indicator_api.app_indicator_set_menu != nullptr) {
    state->indicator_api.app_indicator_set_menu(app_indicator,
                                                GTK_MENU(*context_menu));
  }
}

void LinuxTrayMenuManager::UpdateMenuItem(LinuxTrayState *state,
                                          FlValue *args) {
  if (state == nullptr || !args ||
      fl_value_get_type(args) != FL_VALUE_TYPE_MAP) {
    return;
  }

  std::string id = GetFlMapString(args, "id");
  auto it = state->menu_items.find(id);
  if (it == state->menu_items.end() || it->second.widget == nullptr) {
    return;
  }

  LinuxMenuItemEntry &entry = it->second;
  state->suppress_menu_signals = true;

  FlValue *label_val = fl_value_lookup_string(args, "label");
  if (label_val && fl_value_get_type(label_val) == FL_VALUE_TYPE_STRING) {
    std::string new_label = fl_value_get_string(label_val);
    std::string display_label =
        FormatDisplayLabel(new_label, entry.shortcut_label);
    gtk_menu_item_set_label(GTK_MENU_ITEM(entry.widget),
                            display_label.c_str());
  }

  FlValue *enabled_val = fl_value_lookup_string(args, "enabled");
  if (enabled_val && fl_value_get_type(enabled_val) == FL_VALUE_TYPE_BOOL) {
    gtk_widget_set_sensitive(entry.widget, fl_value_get_bool(enabled_val));
  }

  FlValue *checked_val = fl_value_lookup_string(args, "checked");
  if (checked_val && fl_value_get_type(checked_val) == FL_VALUE_TYPE_BOOL &&
      GTK_IS_CHECK_MENU_ITEM(entry.widget)) {
    bool checked = fl_value_get_bool(checked_val);
    entry.checked = checked;
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(entry.widget), checked);
    if (entry.type == "radio" && checked && !entry.group_id.empty()) {
      SyncRadioGroupSelection(state, entry.id, entry.group_id);
    }
  }

  state->suppress_menu_signals = false;
}

void LinuxTrayMenuManager::ClearContextMenu(GtkWidget **context_menu,
                                            LinuxTrayState *state,
                                            bool using_app_indicator,
                                            void *app_indicator) {
  if (state != nullptr) {
    state->menu_items.clear();
  }
  if (context_menu != nullptr && *context_menu != nullptr) {
    gtk_widget_destroy(*context_menu);
    g_object_unref(*context_menu);
    *context_menu = nullptr;
  }
  if (using_app_indicator && app_indicator != nullptr && state != nullptr &&
      state->indicator_api.app_indicator_set_menu != nullptr &&
      context_menu != nullptr) {
    *context_menu = gtk_menu_new();
    g_object_ref_sink(*context_menu);
    state->indicator_api.app_indicator_set_menu(app_indicator,
                                                GTK_MENU(*context_menu));
  }
}
