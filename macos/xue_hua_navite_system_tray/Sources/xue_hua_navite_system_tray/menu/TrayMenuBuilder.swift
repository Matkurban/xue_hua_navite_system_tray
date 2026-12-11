import Cocoa

/// Builds, updates, and handles selection events for the macOS `NSMenu` context menu.
final class TrayMenuBuilder: NSObject, NSMenuDelegate {
    private let iconLoader: TrayIconLoader
    private let onMenuItemSelected: ([String: Any]) -> Void
    private let boundsProvider: () -> [String: Double]?

    private(set) var contextMenu: NSMenu?

    /// Maps menu item IDs to their live `NSMenuItem` instances for fast in-place updates.
    private var menuItemMap: [String: NSMenuItem] = [:]

    /// Stores raw metadata for each menu item ID (type, groupId, checked state).
    private var menuItemMeta: [String: [String: Any]] = [:]

    init(
        iconLoader: TrayIconLoader,
        boundsProvider: @escaping () -> [String: Double]?,
        onMenuItemSelected: @escaping ([String: Any]) -> Void
    ) {
        self.iconLoader = iconLoader
        self.boundsProvider = boundsProvider
        self.onMenuItemSelected = onMenuItemSelected
        super.init()
    }

    func rebuildContextMenu(from rawItems: [[String: Any]]) {
        menuItemMap.removeAll()
        menuItemMeta.removeAll()
        let menu = buildNSMenu(from: rawItems)
        menu.delegate = self
        contextMenu = menu
    }

    func updateMenuItem(args: [String: Any]) {
        guard let id = args["id"] as? String,
              let item = menuItemMap[id]
        else {
            return
        }

        if let label = args["label"] as? String {
            item.title = label
            if (menuItemMeta[id]?["type"] as? String) == "header",
               item.attributedTitle != nil
            {
                let attributes: [NSAttributedString.Key: Any] = [
                    .font: NSFont.boldSystemFont(ofSize: NSFont.smallSystemFontSize),
                ]
                item.attributedTitle = NSAttributedString(string: label, attributes: attributes)
            }
        }
        if let toolTip = args["toolTip"] as? String {
            item.toolTip = toolTip.isEmpty ? nil : toolTip
        }
        if args["enabled"] != nil {
            item.isEnabled = MethodChannelCodec.asBool(args["enabled"], default: item.isEnabled)
        }
        if args["checked"] != nil {
            let checked = MethodChannelCodec.asBool(args["checked"], default: item.state == .on)
            item.state = checked ? .on : .off
            menuItemMeta[id]?["checked"] = checked

            if checked,
               (menuItemMeta[id]?["type"] as? String) == "radio",
               let group = menuItemMeta[id]?["groupId"] as? String,
               !group.isEmpty
            {
                for (otherId, otherMeta) in menuItemMeta where otherId != id {
                    if (otherMeta["type"] as? String) == "radio",
                       (otherMeta["groupId"] as? String) == group
                    {
                        menuItemMap[otherId]?.state = .off
                        menuItemMeta[otherId]?["checked"] = false
                    }
                }
            }
        }
        if let iconMap = MethodChannelCodec.asDictionary(args["icon"]),
           let image = iconLoader.loadNSImage(from: iconMap, defaultSize: 16.0)
        {
            item.image = image
            ensureMenuItemImageVisible(item)
        }
    }

    func clear() {
        contextMenu = nil
        menuItemMap.removeAll()
        menuItemMeta.removeAll()
    }

    /// Ensures that a menu item's image is explicitly visible on macOS 26 / macOS 27+.
    private func ensureMenuItemImageVisible(_ item: NSMenuItem) {
        #if compiler(>=6.3)
            if #available(macOS 27.0, *) {
                item.preferredImageVisibility = .visible
                return
            }
        #endif
        let selector = NSSelectorFromString("setPreferredImageVisibility:")
        if item.responds(to: selector) {
            item.setValue(1, forKey: "preferredImageVisibility")
        }
    }

    private func buildNSMenu(from items: [[String: Any]]) -> NSMenu {
        let menu = NSMenu()
        menu.autoenablesItems = false
        menu.showsStateColumn = true

        for itemData in items {
            let type = itemData["type"] as? String ?? "action"
            let id = itemData["id"] as? String ?? UUID().uuidString

            if type == "separator" {
                menu.addItem(NSMenuItem.separator())
                continue
            }

            let label = itemData["label"] as? String ?? ""

            if type == "header" {
                let headerItem: NSMenuItem
                if #available(macOS 14.0, *) {
                    headerItem = NSMenuItem.sectionHeader(title: label)
                } else {
                    headerItem = NSMenuItem(title: label, action: nil, keyEquivalent: "")
                    headerItem.isEnabled = false
                    let attributes: [NSAttributedString.Key: Any] = [
                        .font: NSFont.boldSystemFont(ofSize: NSFont.smallSystemFontSize),
                    ]
                    headerItem.attributedTitle = NSAttributedString(string: label, attributes: attributes)
                }
                menuItemMap[id] = headerItem
                menuItemMeta[id] = itemData
                menu.addItem(headerItem)
                continue
            }

            let nsItem = NSMenuItem(title: label, action: nil, keyEquivalent: "")
            nsItem.representedObject = id
            nsItem.isEnabled = MethodChannelCodec.asBool(itemData["enabled"], default: true)

            if let toolTip = itemData["toolTip"] as? String, !toolTip.isEmpty {
                nsItem.toolTip = toolTip
            }

            if let iconMap = MethodChannelCodec.asDictionary(itemData["icon"]),
               let iconImage = iconLoader.loadNSImage(from: iconMap, defaultSize: 16.0)
            {
                nsItem.image = iconImage
                ensureMenuItemImageVisible(nsItem)
            }

            if let shortcutMap = MethodChannelCodec.asDictionary(itemData["shortcut"]) {
                applyShortcut(shortcutMap, to: nsItem)
            }

            if type == "checkbox" || type == "radio" {
                let checked = MethodChannelCodec.asBool(itemData["checked"], default: false)
                nsItem.state = checked ? .on : .off
            }

            if type == "submenu" {
                let childrenData = MethodChannelCodec.asDictionaryArray(itemData["children"])
                let subMenu = buildNSMenu(from: childrenData)
                nsItem.submenu = subMenu
            } else {
                nsItem.target = self
                nsItem.action = #selector(handleMenuItemSelected(_:))
            }

            menuItemMap[id] = nsItem
            menuItemMeta[id] = itemData
            menu.addItem(nsItem)
        }

        return menu
    }

    private func applyShortcut(_ shortcutMap: [String: Any], to item: NSMenuItem) {
        let key = (shortcutMap["key"] as? String ?? "").lowercased()
        guard !key.isEmpty else { return }
        item.keyEquivalent = key

        var modifiers: NSEvent.ModifierFlags = []
        if MethodChannelCodec.asBool(shortcutMap["meta"], default: false) {
            modifiers.insert(.command)
        }
        if MethodChannelCodec.asBool(shortcutMap["control"], default: false) {
            modifiers.insert(.control)
        }
        if MethodChannelCodec.asBool(shortcutMap["alt"], default: false) {
            modifiers.insert(.option)
        }
        if MethodChannelCodec.asBool(shortcutMap["shift"], default: false) {
            modifiers.insert(.shift)
        }
        item.keyEquivalentModifierMask = modifiers
    }

    @objc private func handleMenuItemSelected(_ sender: NSMenuItem) {
        guard let id = sender.representedObject as? String else { return }
        var meta = menuItemMeta[id] ?? [:]
        let type = meta["type"] as? String ?? "action"
        var updatedChecked: Bool?

        if type == "checkbox" {
            let current = sender.state == .on
            let nextState = !current
            sender.state = nextState ? .on : .off
            meta["checked"] = nextState
            menuItemMeta[id] = meta
            updatedChecked = nextState
        } else if type == "radio" {
            let groupId = meta["groupId"] as? String
            if let group = groupId, !group.isEmpty {
                for (otherId, otherMeta) in menuItemMeta {
                    if (otherMeta["type"] as? String) == "radio",
                       (otherMeta["groupId"] as? String) == group
                    {
                        let isSelected = (otherId == id)
                        menuItemMap[otherId]?.state = isSelected ? .on : .off
                        menuItemMeta[otherId]?["checked"] = isSelected
                    }
                }
            } else {
                sender.state = .on
                meta["checked"] = true
                menuItemMeta[id] = meta
            }
            updatedChecked = true
        }

        var payload: [String: Any] = [
            "type": "menuItemClick",
            "mouseButton": "left",
            "menuItemId": id,
            "timestamp": Int(Date().timeIntervalSince1970 * 1000),
        ]
        if let checked = updatedChecked {
            payload["checked"] = checked
        }
        if let bounds = boundsProvider() {
            payload["bounds"] = bounds
        }
        onMenuItemSelected(payload)
    }
}
