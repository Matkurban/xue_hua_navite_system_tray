import Cocoa

/// Manages the macOS `NSStatusItem` lifecycle, click event dispatch, menu popup,
/// and status item screen geometry calculations.
final class StatusItemController: NSObject {
    private let iconLoader: TrayIconLoader
    private let windowController: MainWindowController
    private let onTrayEvent: ([String: Any]) -> Void

    private var statusItem: NSStatusItem?
    private var menuTrigger: String = "rightClick"
    private var imagePosition: String = "leading"
    private var isTrayVisible: Bool = true

    var menuProvider: (() -> NSMenu?)?

    init(
        iconLoader: TrayIconLoader,
        windowController: MainWindowController,
        onTrayEvent: @escaping ([String: Any]) -> Void
    ) {
        self.iconLoader = iconLoader
        self.windowController = windowController
        self.onTrayEvent = onTrayEvent
        super.init()
    }

    @discardableResult
    func ensureStatusItem() -> NSStatusItem {
        AppDelegateTerminationGuard.installIfNeeded()
        AppDelegateTerminationGuard.shouldPreventAppTerminationOnWindowHide = true
        _ = windowController.mainAppWindow()

        if let existing = statusItem {
            return existing
        }
        let item = NSStatusBar.system.statusItem(withLength: NSStatusItem.variableLength)
        if let button = item.button {
            button.target = self
            button.action = #selector(handleStatusBarButtonClick(_:))
            button.sendAction(on: [.leftMouseUp, .rightMouseUp, .otherMouseUp])
        }
        statusItem = item
        return item
    }

    func initSystemTray(args: [String: Any]) {
        let item = ensureStatusItem()

        if let trigger = args["menuTrigger"] as? String {
            menuTrigger = trigger
        }
        if let pos = args["imagePosition"] as? String {
            imagePosition = pos
        }

        if let iconMap = MethodChannelCodec.asDictionary(args["icon"]) {
            applyIcon(to: item, iconMap: iconMap)
        }

        if let title = args["title"] as? String {
            item.button?.title = title
        } else {
            item.button?.title = ""
        }

        applyImagePosition(to: item)

        if let toolTip = args["toolTip"] as? String {
            item.button?.toolTip = toolTip.isEmpty ? nil : toolTip
        }

        let visible = MethodChannelCodec.asBool(args["visible"], default: true)
        isTrayVisible = visible
        item.isVisible = visible
    }

    func setIcon(iconMap: [String: Any]) {
        let item = ensureStatusItem()
        applyIcon(to: item, iconMap: iconMap)
        applyImagePosition(to: item)
    }

    func setTitle(_ title: String) {
        let item = ensureStatusItem()
        item.button?.title = title
        applyImagePosition(to: item)
    }

    func setToolTip(_ toolTip: String) {
        let item = ensureStatusItem()
        item.button?.toolTip = toolTip.isEmpty ? nil : toolTip
    }

    func setMenuTrigger(args: [String: Any]) {
        if let trigger = args["menuTrigger"] as? String {
            menuTrigger = trigger
        }
        if let pos = args["imagePosition"] as? String {
            imagePosition = pos
            if let item = statusItem {
                applyImagePosition(to: item)
            }
        }
    }

    func setVisible(_ visible: Bool) {
        isTrayVisible = visible
        statusItem?.isVisible = visible
    }

    func popUpContextMenu(autoDismissMs: Double) {
        DispatchQueue.main.async { [weak self] in
            guard let self else { return }
            if autoDismissMs > 0 {
                DispatchQueue.main.asyncAfter(deadline: .now() + autoDismissMs / 1000.0) { [weak self] in
                    self?.menuProvider?()?.cancelTracking()
                    self?.statusItem?.menu = nil
                }
            }
            self.showContextMenuOnStatusItem()
        }
    }

    func dismissContextMenu() {
        menuProvider?()?.cancelTracking()
        statusItem?.menu = nil
    }

    func computeStatusItemBounds() -> [String: Double]? {
        guard let button = statusItem?.button,
              let window = button.window
        else {
            return nil
        }
        let rectInWindow = button.convert(button.bounds, to: nil)
        let screenRect = window.convertToScreen(rectInWindow)
        let primaryScreenHeight = NSScreen.screens.first?.frame.height ?? 0
        let topY = primaryScreenHeight > 0
            ? (primaryScreenHeight - screenRect.origin.y - screenRect.size.height)
            : screenRect.origin.y

        return [
            "x": Double(screenRect.origin.x),
            "y": Double(topY),
            "width": Double(screenRect.size.width),
            "height": Double(screenRect.size.height),
        ]
    }

    func destroy() {
        AppDelegateTerminationGuard.shouldPreventAppTerminationOnWindowHide = false
        if let item = statusItem {
            NSStatusBar.system.removeStatusItem(item)
            statusItem = nil
        }
    }

    private func applyImagePosition(to item: NSStatusItem) {
        guard let button = item.button else { return }
        let hasImage = button.image != nil
        let hasTitle = !button.title.isEmpty

        switch imagePosition {
        case "trailing":
            button.imagePosition = hasImage && hasTitle ? .imageTrailing : (hasImage ? .imageOnly : .noImage)
        case "onlyImage":
            button.imagePosition = .imageOnly
        case "onlyTitle":
            button.imagePosition = .noImage
        default:
            button.imagePosition = hasImage && hasTitle ? .imageLeading : (hasImage ? .imageOnly : .noImage)
        }
    }

    private func applyIcon(to item: NSStatusItem, iconMap: [String: Any]) {
        let defaultSize = MethodChannelCodec.asDouble(iconMap["iconSize"], default: 18.0)
        if let image = iconLoader.loadNSImage(from: iconMap, defaultSize: defaultSize) {
            item.button?.image = image
        }
    }

    private func showContextMenuOnStatusItem() {
        guard let item = statusItem,
              let menu = menuProvider?(),
              let button = item.button else { return }

        item.menu = menu
        button.performClick(nil)
        item.menu = nil
    }

    @objc private func handleStatusBarButtonClick(_: NSStatusBarButton) {
        guard let event = NSApp.currentEvent else {
            emitTrayClickEvent(type: "leftClick", mouseButton: "left")
            return
        }

        let isDouble = event.clickCount >= 2

        switch event.type {
        case .rightMouseUp, .rightMouseDown:
            let eventType = isDouble ? "rightDoubleClick" : "rightClick"
            emitTrayClickEvent(type: eventType, mouseButton: "right")
            if menuTrigger == "rightClick" || menuTrigger == "anyClick" {
                showContextMenuOnStatusItem()
            }
        case .otherMouseUp, .otherMouseDown:
            emitTrayClickEvent(type: "middleClick", mouseButton: "middle")
        default:
            let eventType = isDouble ? "leftDoubleClick" : "leftClick"
            emitTrayClickEvent(type: eventType, mouseButton: "left")
            if menuTrigger == "leftClick" || menuTrigger == "anyClick" {
                showContextMenuOnStatusItem()
            }
        }
    }

    private func emitTrayClickEvent(type: String, mouseButton: String) {
        let mouseLoc = NSEvent.mouseLocation
        let primaryScreenHeight = NSScreen.screens.first?.frame.height ?? 0
        let flippedCursorY = primaryScreenHeight > 0 ? (primaryScreenHeight - mouseLoc.y) : mouseLoc.y

        var payload: [String: Any] = [
            "type": type,
            "mouseButton": mouseButton,
            "cursorX": Double(mouseLoc.x),
            "cursorY": Double(flippedCursorY),
            "timestamp": Int(Date().timeIntervalSince1970 * 1000),
        ]
        if let bounds = computeStatusItemBounds() {
            payload["bounds"] = bounds
        }
        onTrayEvent(payload)
    }
}
