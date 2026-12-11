#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_TRAY_MENU_MANAGER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_TRAY_MENU_MANAGER_H_

#include <flutter_linux/flutter_linux.h>
#include <gtk/gtk.h>

#include <string>

#include "../state/linux_tray_state.h"

/// Builds, updates, clears, and dispatches activation events for Linux `GtkMenu`.
class LinuxTrayMenuManager {
 public:
  static void RebuildContextMenu(GtkWidget **context_menu,
                                 LinuxTrayState *state,
                                 bool using_app_indicator, void *app_indicator,
                                 FlValue *items_list,
                                 GCallback activate_callback,
                                 gpointer callback_user_data);

  static void UpdateMenuItem(LinuxTrayState *state, FlValue *args);

  static void ClearContextMenu(GtkWidget **context_menu, LinuxTrayState *state,
                               bool using_app_indicator, void *app_indicator);

  static void SyncRadioGroupSelection(LinuxTrayState *state,
                                      const std::string &selected_id,
                                      const std::string &group_id);

  static std::string FormatDisplayLabel(const std::string &label,
                                        const std::string &shortcut_label);

 private:
  static GtkWidget *BuildMenuHierarchy(LinuxTrayState *state,
                                       FlValue *items_list,
                                       GCallback activate_callback,
                                       gpointer callback_user_data);
};

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_TRAY_MENU_MANAGER_H_
