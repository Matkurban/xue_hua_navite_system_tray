import Cocoa
import FlutterMacOS

/// Resolves, caches, shows, and hides the primary Flutter `NSWindow`, and controls
/// macOS Dock icon visibility.
final class MainWindowController {
    private let registrar: FlutterPluginRegistrar?
    private weak var cachedMainWindow: NSWindow?

    init(registrar: FlutterPluginRegistrar?) {
        self.registrar = registrar
    }

    /// Resolves and caches the primary Flutter `NSWindow`, carefully excluding
    /// internal AppKit status bar, menu, and popup windows.
    @discardableResult
    func mainAppWindow() -> NSWindow? {
        if let cached = cachedMainWindow {
            return cached
        }
        if let viewWindow = registrar?.view?.window {
            viewWindow.isReleasedWhenClosed = false
            cachedMainWindow = viewWindow
            return viewWindow
        }
        if let flutterWindow = NSApp.windows.first(where: { window in
            if window.contentViewController is FlutterViewController {
                return true
            }
            let className = NSStringFromClass(type(of: window))
            return className.contains("MainFlutterWindow") || className.contains("FlutterWindow")
        }) {
            flutterWindow.isReleasedWhenClosed = false
            cachedMainWindow = flutterWindow
            return flutterWindow
        }
        if let normalWindow = NSApp.windows.first(where: { window in
            let className = NSStringFromClass(type(of: window))
            let isSystemPopup = className.contains("NSStatusBar")
                || className.contains("NSPopup")
                || className.contains("NSMenu")
                || className.contains("NSCarbon")
                || className.contains("TUINS")
            return !isSystemPopup && window.canBecomeMain
        }) {
            normalWindow.isReleasedWhenClosed = false
            cachedMainWindow = normalWindow
            return normalWindow
        }
        return nil
    }

    func setDockIconVisible(_ visible: Bool, completion: @escaping () -> Void) {
        AppDelegateTerminationGuard.installIfNeeded()
        AppDelegateTerminationGuard.shouldPreventAppTerminationOnWindowHide = true

        DispatchQueue.main.async {
            let policy: NSApplication.ActivationPolicy = visible ? .regular : .accessory
            NSApp.setActivationPolicy(policy)
            if visible {
                NSApp.activate(ignoringOtherApps: true)
            }
            completion()
        }
    }

    func showMainWindow(focus: Bool, completion: @escaping () -> Void) {
        DispatchQueue.main.async { [weak self] in
            if let window = self?.mainAppWindow() {
                window.isReleasedWhenClosed = false
                if window.isMiniaturized {
                    window.deminiaturize(nil)
                }
                window.makeKeyAndOrderFront(nil)
                window.orderFrontRegardless()
                if focus {
                    NSApp.activate(ignoringOtherApps: true)
                }
            }
            completion()
        }
    }

    func hideMainWindow(completion: @escaping () -> Void) {
        AppDelegateTerminationGuard.installIfNeeded()
        AppDelegateTerminationGuard.shouldPreventAppTerminationOnWindowHide = true

        DispatchQueue.main.async { [weak self] in
            if let window = self?.mainAppWindow() {
                window.isReleasedWhenClosed = false
                window.orderOut(nil)
            }
            completion()
        }
    }

    func isMainWindowVisible() -> Bool {
        guard let window = mainAppWindow() else {
            return false
        }
        return window.isVisible && !window.isMiniaturized
    }
}
