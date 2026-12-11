import Foundation
import UserNotifications

/// Handles macOS `UNUserNotificationCenter` authorization and notification delivery.
final class TrayNotificationManager {
    func showNotification(
        title: String,
        message: String,
        playSound: Bool,
        completion: @escaping (Bool) -> Void
    ) {
        guard Bundle.main.bundleIdentifier != nil else {
            completion(false)
            return
        }

        let center = UNUserNotificationCenter.current()
        center.requestAuthorization(options: [.alert, .sound]) { granted, _ in
            guard granted else {
                DispatchQueue.main.async {
                    completion(false)
                }
                return
            }

            let content = UNMutableNotificationContent()
            content.title = title
            content.body = message
            if playSound {
                content.sound = .default
            }
            let request = UNNotificationRequest(
                identifier: UUID().uuidString,
                content: content,
                trigger: nil
            )
            center.add(request) { error in
                DispatchQueue.main.async {
                    completion(error == nil)
                }
            }
        }
    }
}
