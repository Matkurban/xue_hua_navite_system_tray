#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_TRAY_ICON_CONTROLLER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_TRAY_ICON_CONTROLLER_H_

#include <windows.h>
#include <shellapi.h>

#include <flutter/encodable_value.h>

#include <functional>
#include <string>

#include "../icon/win_tray_icon_loader.h"
#include "../menu/win_tray_menu_manager.h"
#include "../window/win_main_window_controller.h"

namespace xue_hua_navite_system_tray {

/// Manages the hidden Win32 message window, `Shell_NotifyIconW` lifecycle,
/// tray icon bounds queries, click event dispatch, and balloon notifications.
class WinTrayIconController {
 public:
  using EventCallback = std::function<void(const flutter::EncodableMap &)>;

  WinTrayIconController(const WinTrayIconLoader *icon_loader,
                        WinTrayMenuManager *menu_manager,
                        WinMainWindowController *window_controller,
                        EventCallback on_tray_event);
  ~WinTrayIconController();

  WinTrayIconController(const WinTrayIconController &) = delete;
  WinTrayIconController &operator=(const WinTrayIconController &) = delete;

  HWND message_hwnd() const { return message_hwnd_; }

  bool InitSystemTray(const flutter::EncodableMap &args);
  void SetIconFromMap(const flutter::EncodableMap &icon_map);
  void SetTitleText(const std::string &title);
  void SetToolTipText(const std::string &tooltip);
  void SetMenuTrigger(const flutter::EncodableMap &args);
  void SetVisible(bool visible);
  void PostPopUpContextMenu(UINT auto_dismiss_ms);
  void DismissContextMenu();
  bool GetTrayBounds(RECT *out_rect) const;
  bool ShowNotification(const flutter::EncodableMap &args);
  void DestroyTray();

 private:
  static constexpr UINT kTrayCallbackMessage = WM_APP + 0x241;
  static constexpr UINT kHideMainWindowMessage = WM_APP + 0x242;
  static constexpr UINT kShowMainWindowMessage = WM_APP + 0x243;
  static constexpr UINT kPopUpContextMenuMessage = WM_APP + 0x244;
  static constexpr UINT_PTR kPopUpAutoDismissTimerId = 0x245;
  static constexpr UINT kTrayIconId = 1001;

  static LRESULT CALLBACK MessageWindowProc(HWND hwnd, UINT message,
                                            WPARAM wparam, LPARAM lparam);

  LRESULT HandleWindowMessage(HWND hwnd, UINT message, WPARAM wparam,
                              LPARAM lparam);

  bool EnsureMessageWindow();
  bool EnsureBaseTrayAdded(HICON initial_icon, bool owns_initial_icon);
  void EmitTrayClickEvent(const std::string &event_type,
                          const std::string &mouse_button);

  const WinTrayIconLoader *icon_loader_ = nullptr;
  WinTrayMenuManager *menu_manager_ = nullptr;
  WinMainWindowController *window_controller_ = nullptr;
  EventCallback on_tray_event_;

  HWND message_hwnd_ = nullptr;
  NOTIFYICONDATAW nid_{};
  bool tray_added_ = false;
  bool tray_visible_ = true;
  HICON current_hicon_ = nullptr;
  bool owns_current_hicon_ = false;

  std::string current_title_;
  std::string current_tooltip_;
  std::string menu_trigger_ = "rightClick";
};

}  // namespace xue_hua_navite_system_tray

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_TRAY_ICON_CONTROLLER_H_
