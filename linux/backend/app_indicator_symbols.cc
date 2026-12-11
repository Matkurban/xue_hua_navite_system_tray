#include "app_indicator_symbols.h"

#include <dlfcn.h>

AppIndicatorSymbols::~AppIndicatorSymbols() { Unload(); }

bool AppIndicatorSymbols::Load() {
  if (handle != nullptr) {
    return true;
  }
  const char *candidates[] = {
      "libayatana-appindicator3.so.1",
      "libappindicator3.so.1",
  };
  const char *names[] = {
      "AyatanaAppIndicator3",
      "AppIndicator3",
  };
  for (size_t i = 0; i < 2; ++i) {
    void *h = dlopen(candidates[i], RTLD_LAZY | RTLD_LOCAL);
    if (h != nullptr) {
      auto fn_new =
          reinterpret_cast<FnAppIndicatorNew>(dlsym(h, "app_indicator_new"));
      auto fn_status = reinterpret_cast<FnAppIndicatorSetStatus>(
          dlsym(h, "app_indicator_set_status"));
      auto fn_icon = reinterpret_cast<FnAppIndicatorSetIconFull>(
          dlsym(h, "app_indicator_set_icon_full"));
      auto fn_menu = reinterpret_cast<FnAppIndicatorSetMenu>(
          dlsym(h, "app_indicator_set_menu"));
      auto fn_label = reinterpret_cast<FnAppIndicatorSetLabel>(
          dlsym(h, "app_indicator_set_label"));
      auto fn_title = reinterpret_cast<FnAppIndicatorSetTitle>(
          dlsym(h, "app_indicator_set_title"));
      auto fn_secondary =
          reinterpret_cast<FnAppIndicatorSetSecondaryActivateTarget>(
              dlsym(h, "app_indicator_set_secondary_activate_target"));

      if (fn_new && fn_status && fn_icon && fn_menu) {
        handle = h;
        backend_name = names[i];
        app_indicator_new = fn_new;
        app_indicator_set_status = fn_status;
        app_indicator_set_icon_full = fn_icon;
        app_indicator_set_icon_theme_path =
            reinterpret_cast<FnAppIndicatorSetIconThemePath>(
                dlsym(h, "app_indicator_set_icon_theme_path"));
        app_indicator_set_menu = fn_menu;
        app_indicator_set_label = fn_label;
        app_indicator_set_title = fn_title;
        app_indicator_set_secondary_activate_target = fn_secondary;
        return true;
      }
      dlclose(h);
    }
  }
  return false;
}

void AppIndicatorSymbols::Unload() {
  if (handle != nullptr) {
    dlclose(handle);
    handle = nullptr;
  }
  backend_name = "GtkStatusIcon";
  app_indicator_new = nullptr;
  app_indicator_set_status = nullptr;
  app_indicator_set_icon_full = nullptr;
  app_indicator_set_icon_theme_path = nullptr;
  app_indicator_set_menu = nullptr;
  app_indicator_set_label = nullptr;
  app_indicator_set_title = nullptr;
  app_indicator_set_secondary_activate_target = nullptr;
}
