#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_MAIN_WINDOW_CONTROLLER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_MAIN_WINDOW_CONTROLLER_H_

#include <windows.h>

#include <flutter/plugin_registrar_windows.h>

namespace xue_hua_navite_system_tray {

/// Finds, shows, hides, and queries visibility of the primary Flutter `HWND`.
class WinMainWindowController {
 public:
  explicit WinMainWindowController(flutter::PluginRegistrarWindows *registrar);

  HWND GetMainFlutterWindow(HWND exclude_hwnd = nullptr) const;
  void HideMainWindow(HWND exclude_hwnd = nullptr) const;
  void ShowMainWindow(bool focus, HWND exclude_hwnd = nullptr) const;
  bool IsMainWindowVisible(HWND exclude_hwnd = nullptr) const;

 private:
  flutter::PluginRegistrarWindows *registrar_ = nullptr;
};

}  // namespace xue_hua_navite_system_tray

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_MAIN_WINDOW_CONTROLLER_H_
