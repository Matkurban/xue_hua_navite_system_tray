import Cocoa
import FlutterMacOS

/// Loads `NSImage` assets for the macOS status bar button and context menu items
/// from SF Symbols, Flutter assets, local file paths, or raw bytes.
final class TrayIconLoader {
    private let registrar: FlutterPluginRegistrar?

    init(registrar: FlutterPluginRegistrar?) {
        self.registrar = registrar
    }

    /// Loads an `NSImage` from a serialized `TrayIconSource` dictionary.
    ///
    /// - For `system` SF Symbols: Applies `NSImage.SymbolConfiguration` directly
    ///   without overwriting `.size` so AppKit preserves the vector symbol's
    ///   aspect ratio and rendering metadata.
    /// - For `asset`, `file`, and `bytes` bitmap images: Sets `.size` to
    ///   `NSSize(width: targetSize, height: targetSize)` and `.isTemplate = isTemplate`.
    func loadNSImage(from iconMap: [String: Any], defaultSize: Double) -> NSImage? {
        let type = iconMap["type"] as? String ?? "asset"
        let isTemplate = MethodChannelCodec.asBool(iconMap["isTemplate"], default: false)
        let targetSize = CGFloat(MethodChannelCodec.asDouble(iconMap["iconSize"], default: defaultSize))

        switch type {
        case "system":
            guard let symbolName = iconMap["systemName"] as? String, !symbolName.isEmpty else {
                return nil
            }
            if let symbol = resolveSystemSymbolImage(named: symbolName) {
                let config = NSImage.SymbolConfiguration(
                    pointSize: max(13.0, targetSize - 2.0),
                    weight: .regular
                )
                let configured = symbol.withSymbolConfiguration(config) ?? symbol
                configured.isTemplate = isTemplate
                return configured
            }
            if let namedImg = NSImage(named: symbolName)?.copy() as? NSImage {
                namedImg.size = NSSize(width: targetSize, height: targetSize)
                namedImg.isTemplate = isTemplate
                return namedImg
            }
            return nil

        case "asset":
            if let assetPath = iconMap["path"] as? String,
               let resolvedPath = resolveFlutterAssetPath(assetPath),
               let image = NSImage(contentsOfFile: resolvedPath)
            {
                image.size = NSSize(width: targetSize, height: targetSize)
                image.isTemplate = isTemplate
                return image
            }
            return nil

        case "file":
            if let filePath = iconMap["path"] as? String,
               let image = NSImage(contentsOfFile: filePath)
            {
                image.size = NSSize(width: targetSize, height: targetSize)
                image.isTemplate = isTemplate
                return image
            }
            return nil

        case "bytes":
            var rawData: Data?
            if let typedData = iconMap["bytes"] as? FlutterStandardTypedData {
                rawData = typedData.data
            } else if let data = iconMap["bytes"] as? Data {
                rawData = data
            }
            if let data = rawData, let image = NSImage(data: data) {
                image.size = NSSize(width: targetSize, height: targetSize)
                image.isTemplate = isTemplate
                return image
            }
            return nil

        default:
            return nil
        }
    }

    private func resolveSystemSymbolImage(named symbolName: String) -> NSImage? {
        if let direct = NSImage(systemSymbolName: symbolName, accessibilityDescription: nil) {
            return direct
        }
        let fallbacks: [String: [String]] = [
            "arrow.triangle.2.circlepath": ["arrow.clockwise", "arrow.2.circlepath"],
            "macwindow": ["window.ceiling", "uiwindow.split.2x1", "rectangle"],
            "speedometer": ["gauge", "dial.medium", "slider.horizontal.3"],
            "eye.slash": ["eye", "minus.square"],
            "bell": ["bell.fill", "exclamationmark.bubble"],
            "trash": ["xmark.circle", "minus.circle"],
        ]
        if let candidates = fallbacks[symbolName] {
            for candidate in candidates {
                if let img = NSImage(systemSymbolName: candidate, accessibilityDescription: nil) {
                    return img
                }
            }
        }
        return nil
    }

    private func resolveFlutterAssetPath(_ assetPath: String) -> String? {
        let mainBundlePath = Bundle.main.bundlePath
        var candidates: [String] = []

        if let registrar = registrar {
            let lookupKey = registrar.lookupKey(forAsset: assetPath)
            if let bundlePath = Bundle.main.path(forResource: lookupKey, ofType: nil) {
                candidates.append(bundlePath)
            }
            candidates.append("\(mainBundlePath)/Contents/\(lookupKey)")
            candidates.append("\(mainBundlePath)/Contents/Frameworks/App.framework/Resources/\(lookupKey)")
        }

        candidates.append(contentsOf: [
            "\(mainBundlePath)/Contents/Frameworks/App.framework/Resources/flutter_assets/\(assetPath)",
            "\(mainBundlePath)/Contents/Frameworks/App.framework/Versions/A/Resources/flutter_assets/\(assetPath)",
            "\(mainBundlePath)/Contents/Resources/flutter_assets/\(assetPath)",
            assetPath,
        ])

        for candidate in candidates {
            if FileManager.default.fileExists(atPath: candidate) {
                return candidate
            }
        }
        return nil
    }
}
