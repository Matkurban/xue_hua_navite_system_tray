#include "linux_tray_state.h"

#include <unistd.h>

LinuxTrayState::~LinuxTrayState() {
  CleanupTempIconFiles();
  menu_items.clear();
  indicator_api.Unload();
}

void LinuxTrayState::CleanupTempIconFiles(const std::string &keep_path) {
  std::vector<std::string> remaining;
  for (const std::string &path : temp_icon_files) {
    if (!keep_path.empty() && path == keep_path) {
      remaining.push_back(path);
      continue;
    }
    if (!path.empty()) {
      unlink(path.c_str());
    }
  }
  temp_icon_files = std::move(remaining);
}
