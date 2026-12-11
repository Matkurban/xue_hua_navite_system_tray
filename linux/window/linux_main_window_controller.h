#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_MAIN_WINDOW_CONTROLLER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_MAIN_WINDOW_CONTROLLER_H_

#include <flutter_linux/flutter_linux.h>
#include <gtk/gtk.h>

/// Resolves, shows, hides, and queries visibility of the main Flutter `GtkWindow`.
class LinuxMainWindowController {
 public:
  static GtkWindow *GetMainGtkWindow(FlPluginRegistrar *registrar);
  static void ShowMainWindow(FlPluginRegistrar *registrar, bool focus);
  static void HideMainWindow(FlPluginRegistrar *registrar);
  static gboolean IsMainWindowVisible(FlPluginRegistrar *registrar);
};

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_LINUX_MAIN_WINDOW_CONTROLLER_H_
