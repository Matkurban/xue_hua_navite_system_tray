#include "win_encoding_utils.h"

#include <windows.h>

#include <chrono>

namespace xue_hua_navite_system_tray {

std::wstring WinEncodingUtils::Utf8ToWide(const std::string &utf8) {
  if (utf8.empty()) {
    return std::wstring();
  }
  int count = MultiByteToWideChar(CP_UTF8, 0, utf8.data(),
                                  static_cast<int>(utf8.size()), nullptr, 0);
  if (count <= 0) {
    return std::wstring();
  }
  std::wstring wide(static_cast<size_t>(count), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()),
                      wide.data(), count);
  return wide;
}

const flutter::EncodableValue *WinEncodingUtils::FindMapValue(
    const flutter::EncodableMap &map, const char *key) {
  auto it = map.find(flutter::EncodableValue(key));
  if (it == map.end() || it->second.IsNull()) {
    return nullptr;
  }
  return &it->second;
}

std::string WinEncodingUtils::GetStringOrDefault(
    const flutter::EncodableMap &map, const char *key,
    const std::string &default_val) {
  const auto *val = FindMapValue(map, key);
  if (val && std::holds_alternative<std::string>(*val)) {
    return std::get<std::string>(*val);
  }
  return default_val;
}

bool WinEncodingUtils::GetBoolOrDefault(const flutter::EncodableMap &map,
                                        const char *key, bool default_val) {
  const auto *val = FindMapValue(map, key);
  if (val && std::holds_alternative<bool>(*val)) {
    return std::get<bool>(*val);
  }
  return default_val;
}

double WinEncodingUtils::GetDoubleOrDefault(const flutter::EncodableMap &map,
                                            const char *key,
                                            double default_val) {
  const auto *val = FindMapValue(map, key);
  if (!val) {
    return default_val;
  }
  if (std::holds_alternative<double>(*val)) {
    return std::get<double>(*val);
  }
  if (std::holds_alternative<int32_t>(*val)) {
    return static_cast<double>(std::get<int32_t>(*val));
  }
  if (std::holds_alternative<int64_t>(*val)) {
    return static_cast<double>(std::get<int64_t>(*val));
  }
  return default_val;
}

int64_t WinEncodingUtils::CurrentTimestampMs() {
  using namespace std::chrono;
  return duration_cast<milliseconds>(system_clock::now().time_since_epoch())
      .count();
}

}  // namespace xue_hua_navite_system_tray
