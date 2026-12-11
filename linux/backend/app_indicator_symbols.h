#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_APP_INDICATOR_SYMBOLS_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_APP_INDICATOR_SYMBOLS_H_

#include <gtk/gtk.h>

#include "../models/app_indicator_category.h"
#include "../models/app_indicator_status.h"

typedef void *(*FnAppIndicatorNew)(const gchar *id, const gchar *icon_name,
                                   AppIndicatorCategory category);
typedef void (*FnAppIndicatorSetStatus)(void *indicator,
                                        AppIndicatorStatus status);
typedef void (*FnAppIndicatorSetIconFull)(void *indicator,
                                          const gchar *icon_name,
                                          const gchar *icon_desc);
typedef void (*FnAppIndicatorSetIconThemePath)(void *indicator,
                                               const gchar *icon_theme_path);
typedef void (*FnAppIndicatorSetMenu)(void *indicator, GtkMenu *menu);
typedef void (*FnAppIndicatorSetLabel)(void *indicator, const gchar *label,
                                       const gchar *guide);
typedef void (*FnAppIndicatorSetTitle)(void *indicator, const gchar *title);
typedef void (*FnAppIndicatorSetSecondaryActivateTarget)(void *indicator,
                                                         GtkWidget *menuitem);

/// Dynamically loads AppIndicator3 / AyatanaAppIndicator3 symbols via `dlopen`
/// and releases the shared library handle via `dlclose` on teardown.
struct AppIndicatorSymbols {
  void *handle = nullptr;
  const char *backend_name = "GtkStatusIcon";
  FnAppIndicatorNew app_indicator_new = nullptr;
  FnAppIndicatorSetStatus app_indicator_set_status = nullptr;
  FnAppIndicatorSetIconFull app_indicator_set_icon_full = nullptr;
  FnAppIndicatorSetIconThemePath app_indicator_set_icon_theme_path = nullptr;
  FnAppIndicatorSetMenu app_indicator_set_menu = nullptr;
  FnAppIndicatorSetLabel app_indicator_set_label = nullptr;
  FnAppIndicatorSetTitle app_indicator_set_title = nullptr;
  FnAppIndicatorSetSecondaryActivateTarget
      app_indicator_set_secondary_activate_target = nullptr;

  ~AppIndicatorSymbols();

  bool Load();
  void Unload();
};

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_APP_INDICATOR_SYMBOLS_H_
