#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_TRAY_MENU_MANAGER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_TRAY_MENU_MANAGER_H_

#include <windows.h>

#include <flutter/encodable_value.h>

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "../icon/win_tray_icon_loader.h"
#include "../models/win_menu_item_record.h"

namespace xue_hua_navite_system_tray {

/// Manages the Win32 `HMENU` context menu hierarchy, in-place item updates,
/// GDI `HBITMAP` lifecycle, radio/checkbox state synchronization, and popups.
class WinTrayMenuManager {
 public:
  using EventCallback = std::function<void(const flutter::EncodableMap &)>;

  WinTrayMenuManager(const WinTrayIconLoader *icon_loader,
                     EventCallback on_menu_event);
  ~WinTrayMenuManager();

  WinTrayMenuManager(const WinTrayMenuManager &) = delete;
  WinTrayMenuManager &operator=(const WinTrayMenuManager &) = delete;

  void RebuildContextMenu(const flutter::EncodableList &items);
  void UpdateMenuItem(const flutter::EncodableMap &args);
  void PopUpContextMenu(HWND owner_hwnd);
  void HandleMenuCommand(UINT command_id);
  void FreeMenuResources();

 private:
  HMENU BuildSubMenu(const flutter::EncodableList &items);
  void SyncRadioGroupSelection(const WinMenuItemRecord &selected_rec);
  void ReleaseTrackedBitmap(HBITMAP bitmap);

  const WinTrayIconLoader *icon_loader_ = nullptr;
  EventCallback on_menu_event_;

  HMENU root_menu_ = nullptr;
  UINT next_command_id_ = 2000;
  std::map<UINT, WinMenuItemRecord> menu_by_cmd_;
  std::map<std::string, UINT> cmd_by_id_;
  std::vector<HBITMAP> allocated_bitmaps_;
};

}  // namespace xue_hua_navite_system_tray

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_TRAY_MENU_MANAGER_H_
