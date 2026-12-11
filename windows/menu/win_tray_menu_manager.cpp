#include "win_tray_menu_manager.h"

#include <algorithm>
#include <utility>

#include "../utils/win_encoding_utils.h"

namespace xue_hua_navite_system_tray {

WinTrayMenuManager::WinTrayMenuManager(const WinTrayIconLoader *icon_loader,
                                       EventCallback on_menu_event)
    : icon_loader_(icon_loader), on_menu_event_(std::move(on_menu_event)) {}

WinTrayMenuManager::~WinTrayMenuManager() { FreeMenuResources(); }

void WinTrayMenuManager::FreeMenuResources() {
  if (root_menu_ != nullptr) {
    DestroyMenu(root_menu_);
    root_menu_ = nullptr;
  }
  for (HBITMAP bmp : allocated_bitmaps_) {
    if (bmp != nullptr) {
      DeleteObject(bmp);
    }
  }
  allocated_bitmaps_.clear();
  menu_by_cmd_.clear();
  cmd_by_id_.clear();
  next_command_id_ = 2000;
}

void WinTrayMenuManager::ReleaseTrackedBitmap(HBITMAP bitmap) {
  if (bitmap == nullptr) {
    return;
  }
  auto it = std::remove(allocated_bitmaps_.begin(), allocated_bitmaps_.end(),
                        bitmap);
  if (it != allocated_bitmaps_.end()) {
    allocated_bitmaps_.erase(it, allocated_bitmaps_.end());
  }
  DeleteObject(bitmap);
}

void WinTrayMenuManager::RebuildContextMenu(
    const flutter::EncodableList &items) {
  FreeMenuResources();
  root_menu_ = BuildSubMenu(items);
}

HMENU WinTrayMenuManager::BuildSubMenu(const flutter::EncodableList &items) {
  HMENU menu = CreatePopupMenu();
  UINT pos = 0;

  for (const auto &raw_val : items) {
    if (!std::holds_alternative<flutter::EncodableMap>(raw_val)) {
      continue;
    }
    const auto &item_map = std::get<flutter::EncodableMap>(raw_val);
    std::string type =
        WinEncodingUtils::GetStringOrDefault(item_map, "type", "action");
    std::string id = WinEncodingUtils::GetStringOrDefault(item_map, "id");

    if (type == "separator") {
      MENUITEMINFOW sep{};
      sep.cbSize = sizeof(MENUITEMINFOW);
      sep.fMask = MIIM_FTYPE;
      sep.fType = MFT_SEPARATOR;
      InsertMenuItemW(menu, pos++, TRUE, &sep);
      continue;
    }

    WinMenuItemRecord rec;
    rec.command_id = next_command_id_++;
    rec.id = id;
    rec.type = type;
    rec.label = WinEncodingUtils::GetStringOrDefault(item_map, "label");
    rec.shortcut_label =
        WinEncodingUtils::GetStringOrDefault(item_map, "shortcutLabel");
    rec.group_id = WinEncodingUtils::GetStringOrDefault(item_map, "groupId");
    rec.enabled = (type == "header")
                      ? false
                      : WinEncodingUtils::GetBoolOrDefault(item_map, "enabled",
                                                           true);
    rec.checked =
        WinEncodingUtils::GetBoolOrDefault(item_map, "checked", false);
    rec.parent_menu = menu;

    std::string full_label = rec.label;
    if (!rec.shortcut_label.empty()) {
      full_label += "\t" + rec.shortcut_label;
    }
    std::wstring wide_label = WinEncodingUtils::Utf8ToWide(full_label);

    MENUITEMINFOW mii{};
    mii.cbSize = sizeof(MENUITEMINFOW);
    mii.fMask = MIIM_ID | MIIM_STRING | MIIM_STATE | MIIM_FTYPE;
    mii.wID = rec.command_id;
    mii.dwTypeData = wide_label.data();
    mii.fType = (type == "radio") ? MFT_RADIOCHECK : MFT_STRING;
    mii.fState = (rec.enabled ? MFS_ENABLED : MFS_DISABLED) |
                 (rec.checked ? MFS_CHECKED : MFS_UNCHECKED);

    const auto *icon_val = WinEncodingUtils::FindMapValue(item_map, "icon");
    if (icon_loader_ != nullptr && icon_val &&
        std::holds_alternative<flutter::EncodableMap>(*icon_val)) {
      HBITMAP hbmp = icon_loader_->LoadHBitmapFromMap(
          std::get<flutter::EncodableMap>(*icon_val),
          GetSystemMetrics(SM_CXMENUCHECK));
      if (hbmp != nullptr) {
        allocated_bitmaps_.push_back(hbmp);
        mii.fMask |= MIIM_BITMAP;
        mii.hbmpItem = hbmp;
        rec.bitmap = hbmp;
      }
    }

    if (type == "submenu") {
      const auto *children_val =
          WinEncodingUtils::FindMapValue(item_map, "children");
      if (children_val &&
          std::holds_alternative<flutter::EncodableList>(*children_val)) {
        HMENU sub =
            BuildSubMenu(std::get<flutter::EncodableList>(*children_val));
        mii.fMask |= MIIM_SUBMENU;
        mii.hSubMenu = sub;
      }
    }

    InsertMenuItemW(menu, pos++, TRUE, &mii);
    menu_by_cmd_[rec.command_id] = rec;
    if (!rec.id.empty()) {
      cmd_by_id_[rec.id] = rec.command_id;
    }
  }

  return menu;
}

void WinTrayMenuManager::SyncRadioGroupSelection(
    const WinMenuItemRecord &selected_rec) {
  if (selected_rec.group_id.empty()) {
    return;
  }
  for (auto &pair : menu_by_cmd_) {
    WinMenuItemRecord &other = pair.second;
    if (other.type == "radio" && other.group_id == selected_rec.group_id &&
        other.command_id != selected_rec.command_id) {
      other.checked = false;
      if (other.parent_menu != nullptr) {
        MENUITEMINFOW mii{};
        mii.cbSize = sizeof(MENUITEMINFOW);
        mii.fMask = MIIM_STATE;
        mii.fState =
            (other.enabled ? MFS_ENABLED : MFS_DISABLED) | MFS_UNCHECKED;
        SetMenuItemInfoW(other.parent_menu, other.command_id, FALSE, &mii);
      }
    }
  }
}

void WinTrayMenuManager::UpdateMenuItem(const flutter::EncodableMap &args) {
  std::string id = WinEncodingUtils::GetStringOrDefault(args, "id");
  auto it = cmd_by_id_.find(id);
  if (it == cmd_by_id_.end()) {
    return;
  }
  auto rec_it = menu_by_cmd_.find(it->second);
  if (rec_it == menu_by_cmd_.end()) {
    return;
  }
  WinMenuItemRecord &rec = rec_it->second;

  MENUITEMINFOW mii{};
  mii.cbSize = sizeof(MENUITEMINFOW);

  std::wstring wide_label;
  if (WinEncodingUtils::FindMapValue(args, "label") != nullptr) {
    rec.label = WinEncodingUtils::GetStringOrDefault(args, "label");
    std::string full_label = rec.label;
    if (!rec.shortcut_label.empty()) {
      full_label += "\t" + rec.shortcut_label;
    }
    wide_label = WinEncodingUtils::Utf8ToWide(full_label);
    mii.fMask |= MIIM_STRING;
    mii.dwTypeData = wide_label.data();
  }

  bool checked_changed_to_true = false;
  if (WinEncodingUtils::FindMapValue(args, "enabled") != nullptr ||
      WinEncodingUtils::FindMapValue(args, "checked") != nullptr) {
    if (WinEncodingUtils::FindMapValue(args, "enabled") != nullptr) {
      rec.enabled =
          WinEncodingUtils::GetBoolOrDefault(args, "enabled", rec.enabled);
    }
    if (WinEncodingUtils::FindMapValue(args, "checked") != nullptr) {
      rec.checked =
          WinEncodingUtils::GetBoolOrDefault(args, "checked", rec.checked);
      checked_changed_to_true = rec.checked;
    }
    mii.fMask |= MIIM_STATE;
    mii.fState = (rec.enabled ? MFS_ENABLED : MFS_DISABLED) |
                 (rec.checked ? MFS_CHECKED : MFS_UNCHECKED);
  }

  HBITMAP old_bitmap = nullptr;
  HBITMAP new_bitmap = nullptr;
  const auto *icon_val = WinEncodingUtils::FindMapValue(args, "icon");
  if (icon_loader_ != nullptr && icon_val &&
      std::holds_alternative<flutter::EncodableMap>(*icon_val)) {
    new_bitmap = icon_loader_->LoadHBitmapFromMap(
        std::get<flutter::EncodableMap>(*icon_val),
        GetSystemMetrics(SM_CXMENUCHECK));
    if (new_bitmap != nullptr) {
      old_bitmap = rec.bitmap;
      allocated_bitmaps_.push_back(new_bitmap);
      mii.fMask |= MIIM_BITMAP;
      mii.hbmpItem = new_bitmap;
      rec.bitmap = new_bitmap;
    }
  }

  if (mii.fMask != 0 && rec.parent_menu != nullptr) {
    BOOL updated = SetMenuItemInfoW(rec.parent_menu, rec.command_id, FALSE, &mii);
    if (updated && old_bitmap != nullptr) {
      ReleaseTrackedBitmap(old_bitmap);
    } else if (!updated && new_bitmap != nullptr) {
      rec.bitmap = old_bitmap;
      ReleaseTrackedBitmap(new_bitmap);
    }
  } else if (old_bitmap != nullptr && new_bitmap != nullptr) {
    ReleaseTrackedBitmap(old_bitmap);
  }

  if (rec.type == "radio" && checked_changed_to_true && !rec.group_id.empty()) {
    SyncRadioGroupSelection(rec);
  }
}

void WinTrayMenuManager::PopUpContextMenu(HWND owner_hwnd) {
  if (root_menu_ == nullptr || owner_hwnd == nullptr) {
    return;
  }
  POINT pt{};
  GetCursorPos(&pt);

  // Required by Win32 Shell_NotifyIcon guidelines so clicking outside the popup
  // menu dismisses the menu cleanly.
  SetForegroundWindow(owner_hwnd);
  UINT selected_cmd = static_cast<UINT>(TrackPopupMenu(
      root_menu_, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0,
      owner_hwnd, nullptr));
  PostMessageW(owner_hwnd, WM_NULL, 0, 0);

  if (selected_cmd != 0) {
    HandleMenuCommand(selected_cmd);
  }
}

void WinTrayMenuManager::HandleMenuCommand(UINT command_id) {
  auto it = menu_by_cmd_.find(command_id);
  if (it == menu_by_cmd_.end()) {
    return;
  }
  WinMenuItemRecord &rec = it->second;

  bool has_checked_state = false;
  if (rec.type == "checkbox") {
    rec.checked = !rec.checked;
    has_checked_state = true;
    if (rec.parent_menu != nullptr) {
      MENUITEMINFOW mii{};
      mii.cbSize = sizeof(MENUITEMINFOW);
      mii.fMask = MIIM_STATE;
      mii.fState = (rec.enabled ? MFS_ENABLED : MFS_DISABLED) |
                   (rec.checked ? MFS_CHECKED : MFS_UNCHECKED);
      SetMenuItemInfoW(rec.parent_menu, rec.command_id, FALSE, &mii);
    }
  } else if (rec.type == "radio") {
    rec.checked = true;
    has_checked_state = true;
    if (rec.parent_menu != nullptr) {
      MENUITEMINFOW mii{};
      mii.cbSize = sizeof(MENUITEMINFOW);
      mii.fMask = MIIM_STATE;
      mii.fState =
          (rec.enabled ? MFS_ENABLED : MFS_DISABLED) | MFS_CHECKED;
      SetMenuItemInfoW(rec.parent_menu, rec.command_id, FALSE, &mii);
    }
    if (!rec.group_id.empty()) {
      SyncRadioGroupSelection(rec);
    }
  }

  if (on_menu_event_) {
    flutter::EncodableMap payload{
        {flutter::EncodableValue("type"),
         flutter::EncodableValue("menuItemClick")},
        {flutter::EncodableValue("mouseButton"),
         flutter::EncodableValue("left")},
        {flutter::EncodableValue("menuItemId"),
         flutter::EncodableValue(rec.id)},
        {flutter::EncodableValue("timestamp"),
         flutter::EncodableValue(WinEncodingUtils::CurrentTimestampMs())},
    };
    if (has_checked_state) {
      payload[flutter::EncodableValue("checked")] =
          flutter::EncodableValue(rec.checked);
    }
    on_menu_event_(payload);
  }
}

}  // namespace xue_hua_navite_system_tray
