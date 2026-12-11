#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_MENU_ITEM_ENTRY_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_MENU_ITEM_ENTRY_H_

#include <gtk/gtk.h>

#include <string>

struct LinuxMenuItemEntry {
  std::string id;
  std::string type;
  std::string group_id;
  std::string shortcut_label;
  bool checked = false;
  GtkWidget *widget = nullptr;
};

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_MENU_ITEM_ENTRY_H_
