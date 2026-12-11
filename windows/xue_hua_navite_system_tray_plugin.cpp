#include "xue_hua_navite_system_tray_plugin.h"

#include <windows.h>

#include <memory>
#include <string>

#include "utils/win_encoding_utils.h"

namespace xue_hua_navite_system_tray {

// static
void XueHuaNaviteSystemTrayPlugin::RegisterWithRegistrar(
    flutter::PluginRegistrarWindows *registrar) {
  auto channel =
      std::make_unique<flutter::MethodChannel<flutter::EncodableValue>>(
          registrar->messenger(), "xue_hua_navite_system_tray",
          &flutter::StandardMethodCodec::GetInstance());

  auto *channel_raw = channel.get();
  auto plugin = std::make_unique<XueHuaNaviteSystemTrayPlugin>(
      registrar, std::move(channel));

  channel_raw->SetMethodCallHandler(
      [plugin_pointer = plugin.get()](const auto &call, auto result) {
        plugin_pointer->HandleMethodCall(call, std::move(result));
      });

  registrar->AddPlugin(std::move(plugin));
}

XueHuaNaviteSystemTrayPlugin::XueHuaNaviteSystemTrayPlugin(
    flutter::PluginRegistrarWindows *registrar,
    std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel)
    : channel_(std::move(channel)),
      icon_loader_(),
      window_controller_(registrar),
      menu_manager_(&icon_loader_,
                    [this](const flutter::EncodableMap &payload) {
                      SendTrayEvent(payload);
                    }),
      tray_controller_(&icon_loader_, &menu_manager_, &window_controller_,
                       [this](const flutter::EncodableMap &payload) {
                         SendTrayEvent(payload);
                       }) {}

XueHuaNaviteSystemTrayPlugin::~XueHuaNaviteSystemTrayPlugin() = default;

void XueHuaNaviteSystemTrayPlugin::SendTrayEvent(
    const flutter::EncodableMap &payload) {
  if (channel_ != nullptr) {
    channel_->InvokeMethod("onTrayEvent",
                           std::make_unique<flutter::EncodableValue>(payload));
  }
}

void XueHuaNaviteSystemTrayPlugin::HandleMethodCall(
    const flutter::MethodCall<flutter::EncodableValue> &method_call,
    std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result) {
  const std::string &method = method_call.method_name();
  flutter::EncodableMap args;
  if (method_call.arguments() &&
      std::holds_alternative<flutter::EncodableMap>(*method_call.arguments())) {
    args = std::get<flutter::EncodableMap>(*method_call.arguments());
  }

  if (method == "initSystemTray") {
    bool ok = tray_controller_.InitSystemTray(args);
    result->Success(flutter::EncodableValue(ok));
  } else if (method == "setIcon") {
    tray_controller_.SetIconFromMap(args);
    result->Success();
  } else if (method == "setTitle") {
    tray_controller_.SetTitleText(
        WinEncodingUtils::GetStringOrDefault(args, "title"));
    result->Success();
  } else if (method == "setToolTip") {
    tray_controller_.SetToolTipText(
        WinEncodingUtils::GetStringOrDefault(args, "toolTip"));
    result->Success();
  } else if (method == "setMenuTrigger") {
    tray_controller_.SetMenuTrigger(args);
    result->Success();
  } else if (method == "setVisible") {
    tray_controller_.SetVisible(
        WinEncodingUtils::GetBoolOrDefault(args, "visible", true));
    result->Success();
  } else if (method == "setContextMenu") {
    const auto *items_val = WinEncodingUtils::FindMapValue(args, "menuItems");
    if (items_val &&
        std::holds_alternative<flutter::EncodableList>(*items_val)) {
      menu_manager_.RebuildContextMenu(
          std::get<flutter::EncodableList>(*items_val));
    }
    result->Success();
  } else if (method == "updateMenuItem") {
    menu_manager_.UpdateMenuItem(args);
    result->Success();
  } else if (method == "popUpContextMenu") {
    UINT auto_dismiss_ms = 0;
    const auto *dismiss_val =
        WinEncodingUtils::FindMapValue(args, "autoDismissMs");
    if (dismiss_val && std::holds_alternative<int32_t>(*dismiss_val)) {
      const int32_t raw = std::get<int32_t>(*dismiss_val);
      auto_dismiss_ms = static_cast<UINT>(raw > 0 ? raw : 0);
    } else if (dismiss_val && std::holds_alternative<int64_t>(*dismiss_val)) {
      const int64_t raw = std::get<int64_t>(*dismiss_val);
      auto_dismiss_ms = static_cast<UINT>(raw > 0 ? raw : 0);
    } else if (dismiss_val && std::holds_alternative<double>(*dismiss_val)) {
      const double raw = std::get<double>(*dismiss_val);
      auto_dismiss_ms = static_cast<UINT>(raw > 0.0 ? raw : 0.0);
    }
    result->Success();
    tray_controller_.PostPopUpContextMenu(auto_dismiss_ms);
  } else if (method == "dismissContextMenu") {
    tray_controller_.DismissContextMenu();
    result->Success();
  } else if (method == "getBounds") {
    RECT rc{};
    if (tray_controller_.GetTrayBounds(&rc)) {
      flutter::EncodableMap bounds_map{
          {flutter::EncodableValue("x"),
           flutter::EncodableValue(static_cast<double>(rc.left))},
          {flutter::EncodableValue("y"),
           flutter::EncodableValue(static_cast<double>(rc.top))},
          {flutter::EncodableValue("width"),
           flutter::EncodableValue(static_cast<double>(rc.right - rc.left))},
          {flutter::EncodableValue("height"),
           flutter::EncodableValue(static_cast<double>(rc.bottom - rc.top))},
      };
      result->Success(flutter::EncodableValue(bounds_map));
    } else {
      result->Success();
    }
  } else if (method == "showNotification") {
    bool shown = tray_controller_.ShowNotification(args);
    result->Success(flutter::EncodableValue(shown));
  } else if (method == "setDockIconVisible") {
    // No-op on Windows (macOS-specific Dock concept).
    result->Success();
  } else if (method == "showMainWindow") {
    bool focus = WinEncodingUtils::GetBoolOrDefault(args, "focus", true);
    result->Success();
    window_controller_.ShowMainWindow(focus, tray_controller_.message_hwnd());
  } else if (method == "hideMainWindow") {
    result->Success();
    window_controller_.HideMainWindow(tray_controller_.message_hwnd());
  } else if (method == "isMainWindowVisible") {
    bool visible = window_controller_.IsMainWindowVisible(
        tray_controller_.message_hwnd());
    result->Success(flutter::EncodableValue(visible));
  } else if (method == "getCapabilities") {
    flutter::EncodableMap caps{
        {flutter::EncodableValue("platform"),
         flutter::EncodableValue("windows")},
        {flutter::EncodableValue("backendName"),
         flutter::EncodableValue("Shell_NotifyIconW")},
        {flutter::EncodableValue("supportsInlineTitle"),
         flutter::EncodableValue(false)},
        {flutter::EncodableValue("supportsTemplateIcon"),
         flutter::EncodableValue(false)},
        {flutter::EncodableValue("supportsSystemSymbol"),
         flutter::EncodableValue(true)},
        {flutter::EncodableValue("supportsIconBounds"),
         flutter::EncodableValue(true)},
        {flutter::EncodableValue("supportsLeftRightClickDistinction"),
         flutter::EncodableValue(true)},
        {flutter::EncodableValue("supportsDoubleClick"),
         flutter::EncodableValue(true)},
        {flutter::EncodableValue("supportsMiddleClick"),
         flutter::EncodableValue(true)},
        {flutter::EncodableValue("supportsMenuIcons"),
         flutter::EncodableValue(true)},
        {flutter::EncodableValue("supportsMenuShortcuts"),
         flutter::EncodableValue(true)},
        {flutter::EncodableValue("supportsMenuTooltips"),
         flutter::EncodableValue(false)},
        {flutter::EncodableValue("supportsProgrammaticMenuPopup"),
         flutter::EncodableValue(true)},
        {flutter::EncodableValue("supportsDockVisibilityToggle"),
         flutter::EncodableValue(false)},
        {flutter::EncodableValue("supportsTrayNotification"),
         flutter::EncodableValue(true)},
    };
    result->Success(flutter::EncodableValue(caps));
  } else if (method == "destroy") {
    tray_controller_.DestroyTray();
    result->Success();
  } else {
    result->NotImplemented();
  }
}

}  // namespace xue_hua_navite_system_tray
