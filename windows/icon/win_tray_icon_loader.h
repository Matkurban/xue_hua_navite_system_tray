#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_TRAY_ICON_LOADER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_TRAY_ICON_LOADER_H_

#include <windows.h>

#include <flutter/encodable_value.h>

#include <string>

namespace xue_hua_navite_system_tray {

/// Manages GDI+ lifetime and loads/scales tray `HICON` and menu `HBITMAP` assets.
class WinTrayIconLoader {
 public:
  WinTrayIconLoader();
  ~WinTrayIconLoader();

  WinTrayIconLoader(const WinTrayIconLoader &) = delete;
  WinTrayIconLoader &operator=(const WinTrayIconLoader &) = delete;

  /// Loads a caller-owned `HICON` from a serialized `TrayIconSource` map.
  /// The caller must release non-null results via `DestroyIcon`.
  HICON LoadHIconFromMap(const flutter::EncodableMap &icon_map,
                         int target_size) const;

  /// Loads and scales a caller-owned `HBITMAP` for Win32 menu items.
  /// The caller must release non-null results via `DeleteObject`.
  HBITMAP LoadHBitmapFromMap(const flutter::EncodableMap &icon_map,
                             int target_size) const;

  std::wstring ResolveFlutterAssetPath(const std::string &asset_path) const;

 private:
  ULONG_PTR gdiplus_token_ = 0;
};

}  // namespace xue_hua_navite_system_tray

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_TRAY_ICON_LOADER_H_
