#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_TRAY_ICON_LOADER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_TRAY_ICON_LOADER_H_

#include <flutter_linux/flutter_linux.h>
#include <gtk/gtk.h>

#include <string>

#include "../state/linux_tray_state.h"

/// Resolves Linux tray icon sources (theme names, Flutter assets, files, bytes),
/// writes temporary PNGs for `bytes`, and cleans up superseded temporary files.
class LinuxTrayIconLoader {
 public:
  static std::string ResolveExecutableDir();
  static std::string ResolveFlutterAssetPath(const std::string &asset_path);

  G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  static void ApplyTrayIcon(LinuxTrayState *state, bool using_app_indicator,
                            void *app_indicator, GtkStatusIcon *status_icon,
                            FlValue *icon_map);
  G_GNUC_END_IGNORE_DEPRECATIONS

 private:
  static std::string ResolveIconPathOrName(LinuxTrayState *state,
                                           FlValue *icon_map,
                                           bool *out_is_theme_name,
                                           std::string *out_created_temp_path);
};

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_TRAY_ICON_LOADER_H_
