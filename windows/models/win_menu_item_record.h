#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_MENU_ITEM_RECORD_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_MENU_ITEM_RECORD_H_

#include <windows.h>

#include <string>

namespace xue_hua_navite_system_tray {

/// Internal representation of a context menu entry on Windows.
struct WinMenuItemRecord {
  UINT command_id = 0;
  std::string id;
  std::string type;
  std::string label;
  std::string shortcut_label;
  std::string group_id;
  bool enabled = true;
  bool checked = false;
  HMENU parent_menu = nullptr;
  HBITMAP bitmap = nullptr;
};

}  // namespace xue_hua_navite_system_tray

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_MENU_ITEM_RECORD_H_
