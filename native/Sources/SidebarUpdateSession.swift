// SPDX-License-Identifier: MPL-2.0
import Foundation

/// One update transaction shared by every window. Replies are consumed before
/// invoking Sparkle, which may synchronously advance to the next stage.
final class SidebarUpdateSession {
    enum Phase { case hidden, available, downloading, preparing, ready, installing, awaitingRestart, restartCancelled }
    static let changed = Notification.Name("BrowserSidebarUpdateChanged")
    static let focus = Notification.Name("BrowserSidebarUpdateFocus")
    private(set) var phase: Phase = .hidden
    private(set) var progress: Double?
    private var reply: (() -> Void)?
    private var installRequested = false
    private let restartGracePeriod: TimeInterval
    private var restartRetry: (() -> Void)?
    private var restartTimer: DispatchWorkItem?
    var actionable: Bool { reply != nil }

    init(restartGracePeriod: TimeInterval = 3) { self.restartGracePeriod = restartGracePeriod }

    func offer(ready: Bool, reply: @escaping () -> Void) {
        clearRestart()
        installRequested = false
        self.reply = reply
        set(ready ? .ready : .available)
    }
    func activate() {
        guard let action = reply else { return }
        if phase == .awaitingRestart || phase == .restartCancelled {
            installing(retry:restartRetry)
            action()
            return
        }
        reply = nil
        installRequested = true
        set(phase == .ready ? .installing : .downloading)
        action()
    }
    func downloading(_ progress: Double? = nil) { reply = nil; set(.downloading, progress:progress) }
    func preparing(_ progress: Double? = nil) { reply = nil; set(.preparing, progress:progress) }
    func ready(reply: @escaping () -> Void) {
        self.reply = reply
        set(.ready)
        // The explicit "Restart and Update" press authorizes the complete flow.
        if installRequested { activate() }
    }
    func installing(retry: (() -> Void)? = nil) {
        clearRestart()
        reply = nil
        restartRetry = retry
        set(.installing)
        guard restartRetry != nil else { return }
        let timer = DispatchWorkItem { [weak self] in
            guard let self, self.phase == .installing, let retry = self.restartRetry else { return }
            self.reply = retry
            self.set(.awaitingRestart)
        }
        restartTimer = timer
        DispatchQueue.main.asyncAfter(deadline:.now()+restartGracePeriod,execute:timer)
    }
    func restartCancelled() {
        guard let retry = restartRetry, phase == .installing || phase == .awaitingRestart else { return }
        restartTimer?.cancel()
        reply = retry
        set(.restartCancelled)
    }
    func finish() { clearRestart(); reply = nil; installRequested = false; set(.hidden) }
    private func clearRestart() {
        restartTimer?.cancel()
        restartTimer = nil
        restartRetry = nil
    }
    private func set(_ phase: Phase, progress: Double? = nil) {
        let previousProgress = self.progress
        let continuing = self.phase == phase && (phase == .downloading || phase == .preparing)
        self.phase = phase
        self.progress = progress.flatMap { $0.isFinite ? min(1,max(0,$0)) : nil }
        // Sparkle may deliver hundreds of chunks per second. Repaint each
        // sidebar when its displayed percentage changes.
        if continuing, previousProgress.map({ Int($0 * 100) }) == self.progress.map({ Int($0 * 100) }) { return }
        NotificationCenter.default.post(name:Self.changed,object:self)
    }
}
