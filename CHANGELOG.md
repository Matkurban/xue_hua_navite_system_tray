## 1.1.0

* macOS: fix fatal infinite recursion stack overflow in `AppDelegateTerminationGuard` by saving the original `IMP` and hooking `applicationShouldTerminateAfterLastWindowClosed(_:)` via `imp_implementationWithBlock`.
* macOS: remove redundant `macOS 11.0` availability checks below/at the plugin's minimum supported deployment target (`11.0`).
* macOS: return `false` immediately on the main thread when `UNUserNotificationCenter.requestAuthorization` is denied instead of submitting a notification request; sync `attributedTitle` when updating `header` menu items on macOS < 14.
* Windows: pass `LR_SHARED` (with `CopyIcon`) in `WinTrayIconLoader` for OEM system icons so `target_size` is respected; delete replaced `HBITMAP` handles on `UpdateMenuItem` to prevent GDI leaks; restrict `radio` mutual exclusion to non-empty `groupId` and sync it in `UpdateMenuItem`; auto-initialize the tray in `setIcon` when not yet added.
* Linux: move non-trivial C++ members out of the `g_malloc0`-allocated GObject struct into `LinuxTrayState` to eliminate undefined behavior/`SIGSEGV` crashes; clean up temporary PNG icon files on icon change, `destroy`, and `dispose`; validate `args` map type and preserve `shortcutLabel` on `updateMenuItem`; unify non-empty `groupId` radio mutual exclusion and release `context_menu` / `dlclose` handles cleanly.
* Native architecture: refactor `macos/`, `windows/`, and `linux/` native sources into modular layers adhering strictly to 1 type per file, and update `windows/CMakeLists.txt` and `linux/CMakeLists.txt`.
* Example: overhaul `example/` into a multi-page Chinese desktop demo built with `signal_wire`, `xue_hua_adaptive_sliding_layout`, and `xue_hua_file_operations` (with macOS user-selected file read-write entitlements).

## 1.0.9

* Example/tests: add gap coverage IT for file icon, `imagePosition`, Dock toggle, and high-level `popUpContextMenu`.
* Example: add Android stub project plus unsupported-platform driver test so analyze/driver harness stay clean without iOS/Android runtime.
* Example macOS: mark Flutter Assemble script `alwaysOutOfDate` to silence Xcode input/output dependency warning during IT builds.

## 1.0.8

* macOS: implement `dismissContextMenu` and honor optional `autoDismissMs` on `popUpContextMenu` (reply Success first, then show; cancel tracking on a timer so driver/IT cannot wedge AppKit's nested menu run loop).
* Linux: implement `dismissContextMenu` via `gtk_menu_popdown` for cross-platform driver parity.
* Example/tests: raise flutter_driver timeouts, scroll-into-view before UI taps, cover Dock toggle via requestData; full-API IT waits for async macOS window hide/show and pops the menu with `autoDismissMs`.

## 1.0.7

* Windows: `popUpContextMenu` no longer blocks the method-channel Future — reply Success first, then show the menu via `PostMessage` (TrackPopupMenu is modal). Optional `autoDismissMs` / `dismissContextMenu` support automated tests.
* Example/tests: make flutter_driver and full-API IT cross-platform (Windows/Linux/macOS); fix workbench Row overflows; asset icon IT uses platform system icons.

## 1.0.6

* Linux: AppIndicator asset/file/bytes tray icons now register the icon directory via `app_indicator_set_icon_theme_path` and pass the basename, so custom icons actually resolve under Ayatana/AppIndicator.
* Linux: `popUpContextMenu` is a safe no-op on AppIndicator backends (matches `supportsProgrammaticMenuPopup: false`) and no longer triggers `gtk_menu_popup_at_rect` critical assertions.
* Example: added `flutter_driver` harness (`test_driver/`) plus fuller Linux integration coverage for icons, menu callbacks, window hide/show, destroy/reinit; example UI uses `ValueKey`s for lifecycle controls.

## 1.0.5

* Windows: fixed `hideMainWindow` process teardown when invoked from the tray menu by completing the method-channel reply before ShowWindow, validating the Flutter root HWND, and deferring menu onTap/onChanged off the inbound onTrayEvent handler (shared Dart fix also helps Linux).

## 1.0.4

* Windows: scale tray context-menu item icons to `SM_CXMENUCHECK` so asset/system glyphs match menu text height.

## 1.0.3

* Replaced explicit null checks in map literals with null-aware elements (`'key': ?value`) so `use_null_aware_elements` static analysis passes.

## 1.0.2

* Fixed Linux CMake / gtest build issues that blocked CMake 4.x builds.
* Hardened Linux system tray integration tests and `notify-send` capability detection.

## 1.0.1

* Fixed Windows CMake / gtest build issues that blocked Visual Studio 2026 builds.
* Hardened Windows system tray integration tests (init, menu, tooltip, bounds, notification, main window show/hide).

## 1.0.0

* Initial stable release of `xue_hua_navite_system_tray` by Matkurban (`3496354336@qq.com`).
