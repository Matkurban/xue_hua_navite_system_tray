import Cocoa
import ObjectiveC.runtime

/// Installs a runtime guard on `NSApp.delegate` so that ordering out the last
/// window via `hideMainWindow()` does not trigger AppKit's
/// `applicationShouldTerminateAfterLastWindowClosed` auto-exit behavior.
///
/// Saves the original `IMP` directly and invokes it via a C function pointer
/// when the guard is inactive, avoiding static-dispatch recursion.
final class AppDelegateTerminationGuard {
    static var shouldPreventAppTerminationOnWindowHide: Bool = false

    private static var didInstall: Bool = false

    static func installIfNeeded() {
        guard !didInstall,
              let delegate = NSApp.delegate,
              let delegateClass: AnyClass = object_getClass(delegate) else {
            return
        }

        let selector = #selector(
            NSApplicationDelegate.applicationShouldTerminateAfterLastWindowClosed(_:)
        )

        var savedOriginalIMP: (@convention(c) (AnyObject, Selector, NSApplication) -> Bool)?
        let existingMethod = class_getInstanceMethod(delegateClass, selector)
        if let existingMethod {
            let rawIMP = method_getImplementation(existingMethod)
            savedOriginalIMP = unsafeBitCast(
                rawIMP,
                to: (@convention(c) (AnyObject, Selector, NSApplication) -> Bool).self
            )
        }

        let block: @convention(block) (AnyObject, NSApplication) -> Bool = { target, sender in
            if AppDelegateTerminationGuard.shouldPreventAppTerminationOnWindowHide {
                return false
            }
            if let original = savedOriginalIMP {
                return original(target, selector, sender)
            }
            return false
        }

        let replacementIMP = imp_implementationWithBlock(block)
        if let existingMethod {
            let typeEncoding = method_getTypeEncoding(existingMethod)
            let added = class_addMethod(delegateClass, selector, replacementIMP, typeEncoding)
            if !added {
                method_setImplementation(existingMethod, replacementIMP)
            }
        } else {
            class_addMethod(delegateClass, selector, replacementIMP, "B@:@")
        }

        didInstall = true
    }
}
