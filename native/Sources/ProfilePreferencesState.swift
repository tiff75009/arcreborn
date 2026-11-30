import Foundation

extension BrowserSession {
    /// The compact utility's own navigation is transient. Its renderer uses
    /// the selected profile, including profiles without any regular space.
    func settingsUtilitySession(_ address:String,profileID:String) -> BrowserSession? {
        guard let profile = profiles.first(where:{ $0.id == profileID }),
              let url = settingsPageURL(address) else { return nil }
        var next = standaloneWindow(compact:true,initialAddress:url.absoluteString)
        next.profiles = [profile]
        next.spaces[0].profileID = profile.id
        next.spaces[0].name = profile.name
        next.tabPreviewsEnabled = false
        guard next.tabs.count == 1 else { return nil }
        next.tabs[0].title = language == "fr" ? "Réglages" : "Settings"
        return next.validated() ? next : nil
    }

    // The first-run import can relaunch the app. Its destination must survive
    // that handoff so Chromium can finish the import in the selected profile.
    mutating func stageImportSettings(_ address:String,profileID:String) -> Bool {
        guard let profile = profiles.first(where:{ $0.id == profileID }),
              let url = settingsPageURL(address), tabs.count < 5000 else { return false }
        let spaceID = spaces.first(where:{ $0.id == activeSpaceID && $0.profileID == profileID })?.id ??
            spaces.first(where:{ $0.profileID == profileID })?.id ??
            createSpace(name:profile.name,color:"#5747D8",icon:"sf:person",profileID:profileID)
        let tabID = createTab(url:url.absoluteString,spaceID:spaceID)
        guard let index = tabs.firstIndex(where:{ $0.id == tabID }) else { return false }
        tabs[index].title = language == "fr" ? "Paramètres" : "Settings"
        return true
    }
}
