import Cocoa
import FlutterMacOS

/// Native macOS implementation of the `xue_hua_navite_system_tray` plugin.
///
/// Acts as the `FlutterPlugin` entry point and `FlutterMethodChannel` router,
/// delegating tray, menu, window, icon, and notification work to dedicated
/// single-responsibility controllers.
public class XueHuaNaviteSystemTrayPlugin: NSObject, FlutterPlugin {
    private let channel: FlutterMethodChannel
    private let iconLoader: TrayIconLoader
    private let windowController: MainWindowController
    private let statusItemController: StatusItemController
    private let menuBuilder: TrayMenuBuilder
    private let notificationManager: TrayNotificationManager

    public init(channel: FlutterMethodChannel, registrar: FlutterPluginRegistrar? = nil) {
        self.channel = channel
        let loader = TrayIconLoader(registrar: registrar)
        let winController = MainWindowController(registrar: registrar)
        let statusController = StatusItemController(
            iconLoader: loader,
            windowController: winController,
            onTrayEvent: { payload in
                channel.invokeMethod("onTrayEvent", arguments: payload)
            }
        )
        let builder = TrayMenuBuilder(
            iconLoader: loader,
            boundsProvider: { [weak statusController] in
                statusController?.computeStatusItemBounds()
            },
            onMenuItemSelected: { payload in
                channel.invokeMethod("onTrayEvent", arguments: payload)
            }
        )
        statusController.menuProvider = { [weak builder] in
            builder?.contextMenu
        }

        self.iconLoader = loader
        self.windowController = winController
        self.statusItemController = statusController
        self.menuBuilder = builder
        self.notificationManager = TrayNotificationManager()

        super.init()
        DispatchQueue.main.async { [weak winController] in
            _ = winController?.mainAppWindow()
            AppDelegateTerminationGuard.installIfNeeded()
        }
    }

    public static func register(with registrar: FlutterPluginRegistrar) {
        let channel = FlutterMethodChannel(
            name: "xue_hua_navite_system_tray",
            binaryMessenger: registrar.messenger
        )
        let instance = XueHuaNaviteSystemTrayPlugin(channel: channel, registrar: registrar)
        registrar.addMethodCallDelegate(instance, channel: channel)
    }

    public func handle(_ call: FlutterMethodCall, result: @escaping FlutterResult) {
        let args = MethodChannelCodec.asDictionary(call.arguments) ?? [:]

        switch call.method {
        case "initSystemTray":
            statusItemController.initSystemTray(args: args)
            let rawItems = MethodChannelCodec.asDictionaryArray(args["menuItems"])
            if !rawItems.isEmpty || args["menuItems"] != nil {
                menuBuilder.rebuildContextMenu(from: rawItems)
            }
            result(true)

        case "setIcon":
            statusItemController.setIcon(iconMap: args)
            result(nil)

        case "setTitle":
            let title = args["title"] as? String ?? ""
            statusItemController.setTitle(title)
            result(nil)

        case "setToolTip":
            let toolTip = args["toolTip"] as? String ?? ""
            statusItemController.setToolTip(toolTip)
            result(nil)

        case "setMenuTrigger":
            statusItemController.setMenuTrigger(args: args)
            result(nil)

        case "setVisible":
            let visible = MethodChannelCodec.asBool(args["visible"], default: true)
            statusItemController.setVisible(visible)
            result(nil)

        case "setContextMenu":
            let rawItems = MethodChannelCodec.asDictionaryArray(args["menuItems"])
            menuBuilder.rebuildContextMenu(from: rawItems)
            result(nil)

        case "updateMenuItem":
            menuBuilder.updateMenuItem(args: args)
            result(nil)

        case "popUpContextMenu":
            let autoDismissMs = MethodChannelCodec.asDouble(args["autoDismissMs"], default: 0)
            result(nil)
            statusItemController.popUpContextMenu(autoDismissMs: autoDismissMs)

        case "dismissContextMenu":
            statusItemController.dismissContextMenu()
            result(nil)

        case "getBounds":
            result(statusItemController.computeStatusItemBounds())

        case "showNotification":
            let title = args["title"] as? String ?? ""
            let message = args["message"] as? String ?? ""
            let playSound = MethodChannelCodec.asBool(args["playSound"], default: true)
            notificationManager.showNotification(
                title: title,
                message: message,
                playSound: playSound,
                completion: { ok in result(ok) }
            )

        case "setDockIconVisible":
            let visible = MethodChannelCodec.asBool(args["visible"], default: true)
            windowController.setDockIconVisible(visible) {
                result(nil)
            }

        case "showMainWindow":
            let focus = MethodChannelCodec.asBool(args["focus"], default: true)
            windowController.showMainWindow(focus: focus) {
                result(nil)
            }

        case "hideMainWindow":
            windowController.hideMainWindow {
                result(nil)
            }

        case "isMainWindowVisible":
            result(windowController.isMainWindowVisible())

        case "getCapabilities":
            result(MacTrayCapabilities.build())

        case "destroy":
            statusItemController.destroy()
            menuBuilder.clear()
            result(nil)

        default:
            result(FlutterMethodNotImplemented)
        }
    }
}
