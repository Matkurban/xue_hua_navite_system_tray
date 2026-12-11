#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_TRAY_STATE_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_TRAY_STATE_H_

#include <map>
#include <string>
#include <vector>

#include "../backend/app_indicator_symbols.h"
#include "../models/linux_menu_item_entry.h"

/// Heap-allocated C++ state owned by `_XueHuaNaviteSystemTrayPlugin`.
///
/// Storing all non-trivial C++ members here avoids GObject's `g_malloc0` /
/// `g_free` lifecycle bypassing C++ constructors and destructors.
struct LinuxTrayState {
  AppIndicatorSymbols indicator_api;
  std::string menu_trigger = "rightClick";
  bool suppress_menu_signals = false;
  int temp_icon_counter = 0;
  std::map<std::string, LinuxMenuItemEntry> menu_items;
  std::vector<std::string> temp_icon_files;

  ~LinuxTrayState();

  void CleanupTempIconFiles(const std::string &keep_path = "");
};

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_TRAY_STATE_H_
