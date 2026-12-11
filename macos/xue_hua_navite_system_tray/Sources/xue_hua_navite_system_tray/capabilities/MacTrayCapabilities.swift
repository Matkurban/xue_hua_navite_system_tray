import Foundation

/// Builds the macOS system tray capabilities payload returned to Flutter.
enum MacTrayCapabilities {
    static func build() -> [String: Any] {
        return [
            "platform": "macos",
            "backendName": "NSStatusItem",
            "supportsInlineTitle": true,
            "supportsTemplateIcon": true,
            "supportsSystemSymbol": true,
            "supportsIconBounds": true,
            "supportsLeftRightClickDistinction": true,
            "supportsDoubleClick": true,
            "supportsMiddleClick": true,
            "supportsMenuIcons": true,
            "supportsMenuShortcuts": true,
            "supportsMenuTooltips": true,
            "supportsProgrammaticMenuPopup": true,
            "supportsDockVisibilityToggle": true,
            "supportsTrayNotification": true,
        ]
    }
}
