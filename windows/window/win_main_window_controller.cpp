#include "win_main_window_controller.h"

namespace xue_hua_navite_system_tray {

WinMainWindowController::WinMainWindowController(
    flutter::PluginRegistrarWindows *registrar)
    : registrar_(registrar) {}

HWND WinMainWindowController::GetMainFlutterWindow(HWND exclude_hwnd) const {
  if (registrar_ != nullptr && registrar_->GetView() != nullptr) {
    HWND view_hwnd = registrar_->GetView()->GetNativeWindow();
    if (view_hwnd != nullptr && IsWindow(view_hwnd)) {
      HWND root = GetAncestor(view_hwnd, GA_ROOT);
      HWND candidate = root != nullptr ? root : view_hwnd;
      if (candidate != nullptr && IsWindow(candidate) &&
          candidate != exclude_hwnd) {
        return candidate;
      }
    }
  }
  return nullptr;
}

void WinMainWindowController::HideMainWindow(HWND exclude_hwnd) const {
  HWND hwnd = GetMainFlutterWindow(exclude_hwnd);
  if (hwnd == nullptr || !IsWindow(hwnd)) {
    return;
  }
  ShowWindow(hwnd, SW_HIDE);
}

void WinMainWindowController::ShowMainWindow(bool focus,
                                             HWND exclude_hwnd) const {
  HWND hwnd = GetMainFlutterWindow(exclude_hwnd);
  if (hwnd == nullptr || !IsWindow(hwnd)) {
    return;
  }
  if (IsIconic(hwnd)) {
    ShowWindow(hwnd, SW_RESTORE);
  } else {
    ShowWindow(hwnd, SW_SHOW);
  }
  if (focus) {
    HWND foreground = GetForegroundWindow();
    DWORD foreground_tid = 0;
    if (foreground != nullptr) {
      foreground_tid = GetWindowThreadProcessId(foreground, nullptr);
    }
    DWORD target_tid = GetWindowThreadProcessId(hwnd, nullptr);
    bool attached = false;
    if (foreground_tid != 0 && target_tid != 0 &&
        foreground_tid != target_tid) {
      attached = AttachThreadInput(foreground_tid, target_tid, TRUE) == TRUE;
    }
    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);
    if (attached) {
      AttachThreadInput(foreground_tid, target_tid, FALSE);
    }
  }
}

bool WinMainWindowController::IsMainWindowVisible(HWND exclude_hwnd) const {
  HWND hwnd = GetMainFlutterWindow(exclude_hwnd);
  return hwnd != nullptr && IsWindowVisible(hwnd) && !IsIconic(hwnd);
}

}  // namespace xue_hua_navite_system_tray
