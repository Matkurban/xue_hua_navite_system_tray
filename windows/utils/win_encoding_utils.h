#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_ENCODING_UTILS_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_ENCODING_UTILS_H_

#include <flutter/encodable_value.h>

#include <cstdint>
#include <string>

namespace xue_hua_navite_system_tray {

/// UTF-8 / Wide string conversion, EncodableMap accessors, and timestamp helpers.
class WinEncodingUtils {
 public:
  static std::wstring Utf8ToWide(const std::string &utf8);

  static const flutter::EncodableValue *FindMapValue(
      const flutter::EncodableMap &map, const char *key);

  static std::string GetStringOrDefault(const flutter::EncodableMap &map,
                                        const char *key,
                                        const std::string &default_val = "");

  static bool GetBoolOrDefault(const flutter::EncodableMap &map,
                               const char *key, bool default_val = false);

  static double GetDoubleOrDefault(const flutter::EncodableMap &map,
                                   const char *key, double default_val = 0.0);

  static int64_t CurrentTimestampMs();
};

}  // namespace xue_hua_navite_system_tray

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_SYSTEM_TRAY_WIN_ENCODING_UTILS_H_
