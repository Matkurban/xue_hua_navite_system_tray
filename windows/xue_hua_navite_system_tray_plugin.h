#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_PLUGIN_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_PLUGIN_H_

#include <flutter/method_channel.h>
#include <flutter/plugin_registrar_windows.h>
#include <flutter/standard_method_codec.h>

#include <memory>

#include "icon/win_tray_icon_loader.h"
#include "menu/win_tray_menu_manager.h"
#include "tray/win_tray_icon_controller.h"
#include "window/win_main_window_controller.h"

namespace xue_hua_navite_system_tray {

/// Native Windows implementation of the `xue_hua_navite_system_tray` plugin.
///
/// Acts as the `flutter::Plugin` entry point and MethodChannel router,
/// delegating tray, menu, icon, and window operations to dedicated controllers.
class XueHuaNaviteSystemTrayPlugin : public flutter::Plugin {
 public:
  static void RegisterWithRegistrar(flutter::PluginRegistrarWindows *registrar);

  explicit XueHuaNaviteSystemTrayPlugin(
      flutter::PluginRegistrarWindows *registrar = nullptr,
      std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel =
          nullptr);

  virtual ~XueHuaNaviteSystemTrayPlugin();

  // Disallow copy and assign.
  XueHuaNaviteSystemTrayPlugin(const XueHuaNaviteSystemTrayPlugin &) = delete;
  XueHuaNaviteSystemTrayPlugin &operator=(
      const XueHuaNaviteSystemTrayPlugin &) = delete;

  /// Called when a method is invoked on the `xue_hua_navite_system_tray` channel.
  void HandleMethodCall(
      const flutter::MethodCall<flutter::EncodableValue> &method_call,
      std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

 private:
  void SendTrayEvent(const flutter::EncodableMap &payload);

  std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel_;
  WinTrayIconLoader icon_loader_;
  WinMainWindowController window_controller_;
  WinTrayMenuManager menu_manager_;
  WinTrayIconController tray_controller_;
};

}  // namespace xue_hua_navite_system_tray

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_PLUGIN_H_
