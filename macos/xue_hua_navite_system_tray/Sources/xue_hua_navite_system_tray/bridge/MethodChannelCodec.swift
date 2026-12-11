import Foundation

/// Safe Objective-C / Swift collection and primitive bridging helpers for
/// `FlutterMethodChannel` arguments.
enum MethodChannelCodec {
    static func asDictionary(_ value: Any?) -> [String: Any]? {
        if let dict = value as? [String: Any] {
            return dict
        }
        if let nsDict = value as? NSDictionary {
            var result: [String: Any] = [:]
            for (key, val) in nsDict {
                if let keyStr = key as? String, !(val is NSNull) {
                    result[keyStr] = val
                }
            }
            return result
        }
        return nil
    }

    static func asDictionaryArray(_ value: Any?) -> [[String: Any]] {
        if let array = value as? [[String: Any]] {
            return array
        }
        if let nsArray = value as? NSArray {
            return nsArray.compactMap { asDictionary($0) }
        }
        return []
    }

    static func asBool(_ value: Any?, default defaultValue: Bool) -> Bool {
        if let b = value as? Bool {
            return b
        }
        if let num = value as? NSNumber {
            return num.boolValue
        }
        return defaultValue
    }

    static func asDouble(_ value: Any?, default defaultValue: Double) -> Double {
        if let d = value as? Double {
            return d
        }
        if let num = value as? NSNumber {
            return num.doubleValue
        }
        return defaultValue
    }
}
