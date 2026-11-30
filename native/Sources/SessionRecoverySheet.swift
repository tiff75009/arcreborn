// SPDX-License-Identifier: MPL-2.0
import AppKit

final class SessionRecoverySheet: NSObject {
    private let alert = NSAlert()
    private let versions = NSPopUpButton()
    private let preview = NSTextView()
    private let snapshots: [SessionRecoverySnapshot]
    private let french: Bool

    init(snapshots:[SessionRecoverySnapshot], language:String, syncEnabled:Bool) {
        self.snapshots = snapshots
        french = language == "fr"
        super.init()

        alert.alertStyle = .warning
        alert.messageText = text("Restaurer les onglets ?", "Restore tabs?")
        alert.informativeText = text(
            "Les espaces et les onglets ouverts seront remplacés. La session actuelle sera conservée comme point de retour. Enregistrez vos brouillons avant de continuer.",
            "Open spaces and tabs will be replaced. The current session will be kept as a return point. Save any drafts before continuing."
        )
        if syncEnabled {
            alert.informativeText += " " + text(
                "Arc Sync répercutera la restauration sur vos appareils.",
                "Arc Sync will carry the restoration to your devices."
            )
        }
        alert.addButton(withTitle:text("Annuler","Cancel")).keyEquivalent = "\u{1b}"
        alert.addButton(withTitle:text("Restaurer","Restore")).keyEquivalent = ""

        let container = NSView(frame:NSRect(x:0,y:0,width:420,height:206))
        versions.frame = NSRect(x:0,y:174,width:420,height:27)
        versions.setAccessibilityLabel(text("Sauvegarde de session","Session backup"))
        let formatter = DateFormatter()
        formatter.locale = Locale(identifier:french ? "fr_FR" : "en")
        formatter.dateStyle = .medium
        formatter.timeStyle = .short
        for snapshot in snapshots {
            let source = snapshot.source == .backup ?
                text("Sauvegarde automatique","Automatic backup") :
                text("Avant restauration","Before restore")
            versions.addItem(withTitle:source + " · " + formatter.string(from:snapshot.date))
        }
        versions.selectItem(at:0)
        versions.target = self
        versions.action = #selector(updatePreview)
        container.addSubview(versions)

        let scroll = NSScrollView(frame:NSRect(x:0,y:0,width:420,height:165))
        scroll.borderType = .bezelBorder
        scroll.hasVerticalScroller = true
        preview.frame.size = scroll.contentSize
        preview.font = .systemFont(ofSize:NSFont.systemFontSize)
        preview.isEditable = false
        preview.isVerticallyResizable = true
        preview.autoresizingMask = [.width]
        preview.textContainer?.widthTracksTextView = true
        preview.textContainerInset = NSSize(width:7,height:6)
        preview.setAccessibilityLabel(text("Aperçu des espaces et des onglets","Preview of spaces and tabs"))
        scroll.documentView = preview
        container.addSubview(scroll)
        alert.accessoryView = container
        updatePreview()
    }

    func show(in window:NSWindow, completion:@escaping (SessionRecoverySnapshot?) -> Void) {
        alert.beginSheetModal(for:window) { [self] response in
            let index = versions.indexOfSelectedItem
            completion(response == .alertSecondButtonReturn && snapshots.indices.contains(index) ? snapshots[index] : nil)
        }
    }

    @objc private func updatePreview() {
        let index = versions.indexOfSelectedItem
        guard snapshots.indices.contains(index) else { return }
        let session = snapshots[index].session
        let grouped = Dictionary(grouping:session.tabs,by:\.spaceID)
        preview.string = session.spaces.map { space in
            let tabs = grouped[space.id] ?? []
            let count = tabs.count == 1 ? text("1 onglet","1 tab") : text("\(tabs.count) onglets","\(tabs.count) tabs")
            var lines = [space.name + " · " + count]
            for tab in tabs.prefix(12) {
                let title = tab.displayTitle.trimmingCharacters(in:.whitespacesAndNewlines)
                lines.append("  • " + (title.isEmpty ? text("Sans titre","Untitled") : title))
            }
            if tabs.count > 12 { lines.append(text("  … et \(tabs.count-12) de plus","  … and \(tabs.count-12) more")) }
            return lines.joined(separator:"\n")
        }.joined(separator:"\n\n")
        preview.scrollRangeToVisible(NSRange(location:0,length:0))
    }

    private func text(_ fr:String,_ en:String) -> String { french ? fr : en }
}
