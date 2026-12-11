#include "win_tray_icon_controller.h"

#include <cstring>
#include <utility>

#include "../utils/win_encoding_utils.h"

namespace xue_hua_navite_system_tray {

namespace {

constexpr wchar_t kMessageWindowClassName[] =
    L"XueHuaNaviteSystemTrayMessageWindow";

}  // namespace

WinTrayIconController::WinTrayIconController(
    const WinTrayIconLoader *icon_loader, WinTrayMenuManager *menu_manager,
    WinMainWindowController *window_controller, EventCallback on_tray_event)
    : icon_loader_(icon_loader),
      menu_manager_(menu_manager),
      window_controller_(window_controller),
      on_tray_event_(std::move(on_tray_event)) {}

WinTrayIconController::~WinTrayIconController() {
  DestroyTray();
  if (message_hwnd_ != nullptr) {
    DestroyWindow(message_hwnd_);
    message_hwnd_ = nullptr;
  }
}

bool WinTrayIconController::EnsureMessageWindow() {
  if (message_hwnd_ != nullptr) {
    return true;
  }

  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(WNDCLASSEXW);
  wc.lpfnWndProc = MessageWindowProc;
  wc.hInstance = GetModuleHandleW(nullptr);
  wc.lpszClassName = kMessageWindowClassName;
  RegisterClassExW(&wc);

  message_hwnd_ = CreateWindowExW(
      WS_EX_TOOLWINDOW, kMessageWindowClassName,
      L"XueHuaSystemTrayHiddenWindow", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr,
      wc.hInstance, this);
  return message_hwnd_ != nullptr;
}

// static
LRESULT CALLBACK WinTrayIconController::MessageWindowProc(HWND hwnd,
                                                          UINT message,
                                                          WPARAM wparam,
                                                          LPARAM lparam) {
  if (message == WM_NCCREATE) {
    auto *create_struct = reinterpret_cast<CREATESTRUCTW *>(lparam);
    auto *self = static_cast<WinTrayIconController *>(
        create_struct->lpCreateParams);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    return DefWindowProcW(hwnd, message, wparam, lparam);
  }

  auto *self = reinterpret_cast<WinTrayIconController *>(
      GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  if (self != nullptr) {
    return self->HandleWindowMessage(hwnd, message, wparam, lparam);
  }
  return DefWindowProcW(hwnd, message, wparam, lparam);
}

LRESULT WinTrayIconController::HandleWindowMessage(HWND hwnd, UINT message,
                                                   WPARAM wparam,
                                                   LPARAM lparam) {
  if (message == kHideMainWindowMessage) {
    if (window_controller_ != nullptr) {
      window_controller_->HideMainWindow(message_hwnd_);
    }
    return 0;
  }
  if (message == kShowMainWindowMessage) {
    if (window_controller_ != nullptr) {
      window_controller_->ShowMainWindow(wparam != 0, message_hwnd_);
    }
    return 0;
  }
  if (message == kPopUpContextMenuMessage) {
    const UINT auto_dismiss_ms = static_cast<UINT>(wparam);
    if (auto_dismiss_ms > 0) {
      SetTimer(hwnd, kPopUpAutoDismissTimerId, auto_dismiss_ms, nullptr);
    }
    if (menu_manager_ != nullptr) {
      menu_manager_->PopUpContextMenu(message_hwnd_);
    }
    if (auto_dismiss_ms > 0) {
      KillTimer(hwnd, kPopUpAutoDismissTimerId);
    }
    return 0;
  }
  if (message == WM_TIMER && wparam == kPopUpAutoDismissTimerId) {
    KillTimer(hwnd, kPopUpAutoDismissTimerId);
    EndMenu();
    return 0;
  }

  if (message == kTrayCallbackMessage) {
    UINT event_msg = LOWORD(lparam);
    switch (event_msg) {
      case WM_LBUTTONUP:
        EmitTrayClickEvent("leftClick", "left");
        if ((menu_trigger_ == "leftClick" || menu_trigger_ == "anyClick") &&
            menu_manager_ != nullptr) {
          menu_manager_->PopUpContextMenu(message_hwnd_);
        }
        return 0;
      case WM_LBUTTONDBLCLK:
        EmitTrayClickEvent("leftDoubleClick", "left");
        return 0;
      case WM_RBUTTONUP:
      case WM_CONTEXTMENU:
        EmitTrayClickEvent("rightClick", "right");
        if ((menu_trigger_ == "rightClick" || menu_trigger_ == "anyClick") &&
            menu_manager_ != nullptr) {
          menu_manager_->PopUpContextMenu(message_hwnd_);
        }
        return 0;
      case WM_RBUTTONDBLCLK:
        EmitTrayClickEvent("rightDoubleClick", "right");
        return 0;
      case WM_MBUTTONUP:
        EmitTrayClickEvent("middleClick", "middle");
        return 0;
      case NIN_BALLOONUSERCLICK:
        EmitTrayClickEvent("notificationClick", "none");
        return 0;
      default:
        break;
    }
  } else if (message == WM_COMMAND) {
    UINT cmd_id = LOWORD(wparam);
    if (menu_manager_ != nullptr) {
      menu_manager_->HandleMenuCommand(cmd_id);
    }
    return 0;
  }

  return DefWindowProcW(hwnd, message, wparam, lparam);
}

bool WinTrayIconController::EnsureBaseTrayAdded(HICON initial_icon,
                                                bool owns_initial_icon) {
  if (!EnsureMessageWindow()) {
    return false;
  }

  std::memset(&nid_, 0, sizeof(NOTIFYICONDATAW));
  nid_.cbSize = sizeof(NOTIFYICONDATAW);
  nid_.hWnd = message_hwnd_;
  nid_.uID = kTrayIconId;
  nid_.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_STATE;
  nid_.uCallbackMessage = kTrayCallbackMessage;

  if (initial_icon != nullptr) {
    if (owns_current_hicon_ && current_hicon_ != nullptr) {
      DestroyIcon(current_hicon_);
    }
    current_hicon_ = initial_icon;
    owns_current_hicon_ = owns_initial_icon;
  }
  if (current_hicon_ == nullptr) {
    current_hicon_ = LoadIconW(nullptr, IDI_APPLICATION);
    owns_current_hicon_ = false;
  }
  nid_.hIcon = current_hicon_;

  std::string effective_tip =
      !current_tooltip_.empty() ? current_tooltip_ : current_title_;
  std::wstring wide_tip = WinEncodingUtils::Utf8ToWide(effective_tip);
  wcsncpy_s(nid_.szTip, wide_tip.c_str(), _TRUNCATE);

  nid_.dwState = tray_visible_ ? 0 : NIS_HIDDEN;
  nid_.dwStateMask = NIS_HIDDEN;

  BOOL ok = Shell_NotifyIconW(tray_added_ ? NIM_MODIFY : NIM_ADD, &nid_);
  if (ok) {
    tray_added_ = true;
  }
  return ok == TRUE;
}

bool WinTrayIconController::InitSystemTray(const flutter::EncodableMap &args) {
  menu_trigger_ =
      WinEncodingUtils::GetStringOrDefault(args, "menuTrigger", "rightClick");
  current_title_ = WinEncodingUtils::GetStringOrDefault(args, "title");
  current_tooltip_ = WinEncodingUtils::GetStringOrDefault(args, "toolTip");
  tray_visible_ = WinEncodingUtils::GetBoolOrDefault(args, "visible", true);

  HICON loaded = nullptr;
  const auto *icon_val = WinEncodingUtils::FindMapValue(args, "icon");
  if (icon_loader_ != nullptr && icon_val &&
      std::holds_alternative<flutter::EncodableMap>(*icon_val)) {
    int target_size = GetSystemMetrics(SM_CXSMICON);
    loaded = icon_loader_->LoadHIconFromMap(
        std::get<flutter::EncodableMap>(*icon_val), target_size);
  }

  bool ok = EnsureBaseTrayAdded(loaded, loaded != nullptr);

  const auto *items_val = WinEncodingUtils::FindMapValue(args, "menuItems");
  if (menu_manager_ != nullptr && items_val &&
      std::holds_alternative<flutter::EncodableList>(*items_val)) {
    menu_manager_->RebuildContextMenu(
        std::get<flutter::EncodableList>(*items_val));
  }

  return ok;
}

void WinTrayIconController::SetIconFromMap(
    const flutter::EncodableMap &icon_map) {
  int target_size = GetSystemMetrics(SM_CXSMICON);
  HICON loaded = icon_loader_ != nullptr
                     ? icon_loader_->LoadHIconFromMap(icon_map, target_size)
                     : nullptr;

  if (!tray_added_) {
    EnsureBaseTrayAdded(loaded, loaded != nullptr);
    return;
  }

  if (loaded != nullptr) {
    if (owns_current_hicon_ && current_hicon_ != nullptr) {
      DestroyIcon(current_hicon_);
    }
    current_hicon_ = loaded;
    owns_current_hicon_ = true;
    nid_.uFlags = NIF_ICON;
    nid_.hIcon = current_hicon_;
    Shell_NotifyIconW(NIM_MODIFY, &nid_);
  }
}

void WinTrayIconController::SetTitleText(const std::string &title) {
  current_title_ = title;
  if (current_tooltip_.empty() && tray_added_) {
    std::wstring wide_tip = WinEncodingUtils::Utf8ToWide(current_title_);
    wcsncpy_s(nid_.szTip, wide_tip.c_str(), _TRUNCATE);
    nid_.uFlags = NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY, &nid_);
  }
}

void WinTrayIconController::SetToolTipText(const std::string &tooltip) {
  current_tooltip_ = tooltip;
  if (tray_added_) {
    std::string effective_tip =
        !current_tooltip_.empty() ? current_tooltip_ : current_title_;
    std::wstring wide_tip = WinEncodingUtils::Utf8ToWide(effective_tip);
    wcsncpy_s(nid_.szTip, wide_tip.c_str(), _TRUNCATE);
    nid_.uFlags = NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY, &nid_);
  }
}

void WinTrayIconController::SetMenuTrigger(const flutter::EncodableMap &args) {
  std::string trigger =
      WinEncodingUtils::GetStringOrDefault(args, "menuTrigger");
  if (!trigger.empty()) {
    menu_trigger_ = trigger;
  }
}

void WinTrayIconController::SetVisible(bool visible) {
  tray_visible_ = visible;
  if (tray_added_) {
    nid_.uFlags = NIF_STATE;
    nid_.dwState = visible ? 0 : NIS_HIDDEN;
    nid_.dwStateMask = NIS_HIDDEN;
    Shell_NotifyIconW(NIM_MODIFY, &nid_);
  }
}

void WinTrayIconController::PostPopUpContextMenu(UINT auto_dismiss_ms) {
  if (message_hwnd_ != nullptr) {
    PostMessageW(message_hwnd_, kPopUpContextMenuMessage, auto_dismiss_ms, 0);
  }
}

void WinTrayIconController::DismissContextMenu() { EndMenu(); }

bool WinTrayIconController::GetTrayBounds(RECT *out_rect) const {
  if (!tray_added_ || message_hwnd_ == nullptr || out_rect == nullptr) {
    return false;
  }
  NOTIFYICONIDENTIFIER ident{};
  ident.cbSize = sizeof(NOTIFYICONIDENTIFIER);
  ident.hWnd = message_hwnd_;
  ident.uID = kTrayIconId;
  HRESULT hr = Shell_NotifyIconGetRect(&ident, out_rect);
  if (SUCCEEDED(hr)) {
    return true;
  }
  POINT pt{};
  if (GetCursorPos(&pt)) {
    out_rect->left = pt.x;
    out_rect->top = pt.y;
    out_rect->right = pt.x + GetSystemMetrics(SM_CXSMICON);
    out_rect->bottom = pt.y + GetSystemMetrics(SM_CYSMICON);
    return true;
  }
  return false;
}

void WinTrayIconController::EmitTrayClickEvent(
    const std::string &event_type, const std::string &mouse_button) {
  if (!on_tray_event_) {
    return;
  }
  POINT pt{};
  GetCursorPos(&pt);

  flutter::EncodableMap payload{
      {flutter::EncodableValue("type"), flutter::EncodableValue(event_type)},
      {flutter::EncodableValue("mouseButton"),
       flutter::EncodableValue(mouse_button)},
      {flutter::EncodableValue("cursorX"),
       flutter::EncodableValue(static_cast<double>(pt.x))},
      {flutter::EncodableValue("cursorY"),
       flutter::EncodableValue(static_cast<double>(pt.y))},
      {flutter::EncodableValue("timestamp"),
       flutter::EncodableValue(WinEncodingUtils::CurrentTimestampMs())},
  };

  RECT rc{};
  if (GetTrayBounds(&rc)) {
    flutter::EncodableMap bounds_map{
        {flutter::EncodableValue("x"),
         flutter::EncodableValue(static_cast<double>(rc.left))},
        {flutter::EncodableValue("y"),
         flutter::EncodableValue(static_cast<double>(rc.top))},
        {flutter::EncodableValue("width"),
         flutter::EncodableValue(static_cast<double>(rc.right - rc.left))},
        {flutter::EncodableValue("height"),
         flutter::EncodableValue(static_cast<double>(rc.bottom - rc.top))},
    };
    payload[flutter::EncodableValue("bounds")] =
        flutter::EncodableValue(bounds_map);
  }

  on_tray_event_(payload);
}

bool WinTrayIconController::ShowNotification(
    const flutter::EncodableMap &args) {
  if (!tray_added_) {
    return false;
  }
  std::wstring title = WinEncodingUtils::Utf8ToWide(
      WinEncodingUtils::GetStringOrDefault(args, "title"));
  std::wstring message = WinEncodingUtils::Utf8ToWide(
      WinEncodingUtils::GetStringOrDefault(args, "message"));
  std::string icon_type =
      WinEncodingUtils::GetStringOrDefault(args, "iconType", "info");
  bool play_sound =
      WinEncodingUtils::GetBoolOrDefault(args, "playSound", true);

  nid_.uFlags = NIF_INFO;
  wcsncpy_s(nid_.szInfoTitle, title.c_str(), _TRUNCATE);
  wcsncpy_s(nid_.szInfo, message.c_str(), _TRUNCATE);

  DWORD info_flags = NIIF_INFO;
  if (icon_type == "none") {
    info_flags = NIIF_NONE;
  } else if (icon_type == "warning") {
    info_flags = NIIF_WARNING;
  } else if (icon_type == "error") {
    info_flags = NIIF_ERROR;
  }
  if (!play_sound) {
    info_flags |= NIIF_NOSOUND;
  }
  nid_.dwInfoFlags = info_flags;

  return Shell_NotifyIconW(NIM_MODIFY, &nid_) == TRUE;
}

void WinTrayIconController::DestroyTray() {
  if (tray_added_) {
    Shell_NotifyIconW(NIM_DELETE, &nid_);
    tray_added_ = false;
  }
  if (owns_current_hicon_ && current_hicon_ != nullptr) {
    DestroyIcon(current_hicon_);
  }
  current_hicon_ = nullptr;
  owns_current_hicon_ = false;
  if (menu_manager_ != nullptr) {
    menu_manager_->FreeMenuResources();
  }
}

}  // namespace xue_hua_navite_system_tray
