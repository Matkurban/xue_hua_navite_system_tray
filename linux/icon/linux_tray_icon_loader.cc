#include "linux_tray_icon_loader.h"

#include <limits.h>
#include <unistd.h>

#include <cstring>

namespace {

const gchar *GetFlMapString(FlValue *map, const char *key,
                            const gchar *default_val = "") {
  if (!map || fl_value_get_type(map) != FL_VALUE_TYPE_MAP) {
    return default_val;
  }
  FlValue *v = fl_value_lookup_string(map, key);
  if (v && fl_value_get_type(v) == FL_VALUE_TYPE_STRING) {
    return fl_value_get_string(v);
  }
  return default_val;
}

}  // namespace

std::string LinuxTrayIconLoader::ResolveExecutableDir() {
  char buf[PATH_MAX] = {0};
  ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
  if (len <= 0) {
    return ".";
  }
  buf[len] = '\0';
  std::string full(buf);
  auto slash = full.find_last_of('/');
  return (slash != std::string::npos) ? full.substr(0, slash) : ".";
}

std::string LinuxTrayIconLoader::ResolveFlutterAssetPath(
    const std::string &asset_path) {
  std::string candidate =
      ResolveExecutableDir() + "/data/flutter_assets/" + asset_path;
  if (g_file_test(candidate.c_str(), G_FILE_TEST_EXISTS)) {
    return candidate;
  }
  return asset_path;
}

std::string LinuxTrayIconLoader::ResolveIconPathOrName(
    LinuxTrayState *state, FlValue *icon_map, bool *out_is_theme_name,
    std::string *out_created_temp_path) {
  *out_is_theme_name = false;
  out_created_temp_path->clear();

  if (!icon_map || fl_value_get_type(icon_map) != FL_VALUE_TYPE_MAP) {
    *out_is_theme_name = true;
    return "application-x-executable";
  }

  std::string type = GetFlMapString(icon_map, "type", "asset");
  if (type == "system") {
    *out_is_theme_name = true;
    return GetFlMapString(icon_map, "systemName", "dialog-information");
  }

  if (type == "bytes" && state != nullptr) {
    FlValue *bytes_val = fl_value_lookup_string(icon_map, "bytes");
    if (bytes_val &&
        fl_value_get_type(bytes_val) == FL_VALUE_TYPE_UINT8_LIST) {
      const uint8_t *data = fl_value_get_uint8_list(bytes_val);
      size_t len = fl_value_get_length(bytes_val);
      g_mkdir_with_parents("/tmp/xue_hua_system_tray", 0700);
      g_autofree gchar *tmp_path =
          g_strdup_printf("/tmp/xue_hua_system_tray/tray_icon_%d.png",
                          ++state->temp_icon_counter);
      if (g_file_set_contents(tmp_path, reinterpret_cast<const gchar *>(data),
                              static_cast<gssize>(len), nullptr)) {
        std::string path_str(tmp_path);
        state->temp_icon_files.push_back(path_str);
        *out_created_temp_path = path_str;
        return path_str;
      }
    }
    *out_is_theme_name = true;
    return "application-x-executable";
  }

  std::string raw_path = GetFlMapString(icon_map, "path");
  return (type == "asset") ? ResolveFlutterAssetPath(raw_path) : raw_path;
}

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
void LinuxTrayIconLoader::ApplyTrayIcon(LinuxTrayState *state,
                                        bool using_app_indicator,
                                        void *app_indicator,
                                        GtkStatusIcon *status_icon,
                                        FlValue *icon_map) {
  if (state == nullptr) {
    return;
  }

  bool is_theme = false;
  std::string created_temp_path;
  std::string icon_ref = ResolveIconPathOrName(state, icon_map, &is_theme,
                                               &created_temp_path);

  if (using_app_indicator && app_indicator != nullptr) {
    std::string icon_name = icon_ref;
    if (!is_theme && !icon_ref.empty() && icon_ref[0] == '/') {
      g_autofree gchar *dir = g_path_get_dirname(icon_ref.c_str());
      g_autofree gchar *base = g_path_get_basename(icon_ref.c_str());
      g_autofree gchar *dot = g_strdup(base);
      gchar *ext = strrchr(dot, '.');
      if (ext != nullptr) {
        *ext = '\0';
      }
      if (state->indicator_api.app_indicator_set_icon_theme_path != nullptr &&
          dir != nullptr) {
        state->indicator_api.app_indicator_set_icon_theme_path(app_indicator,
                                                               dir);
      }
      icon_name = (dot != nullptr) ? std::string(dot) : icon_ref;
    }
    state->indicator_api.app_indicator_set_icon_full(
        app_indicator, icon_name.c_str(), "System Tray Icon");
  } else if (status_icon != nullptr) {
    if (is_theme) {
      gtk_status_icon_set_from_icon_name(status_icon, icon_ref.c_str());
    } else {
      gtk_status_icon_set_from_file(status_icon, icon_ref.c_str());
    }
  }

  // Delete superseded temporary PNG files after the new icon has been applied.
  state->CleanupTempIconFiles(created_temp_path);
}
G_GNUC_END_IGNORE_DEPRECATIONS
