import Foundation

@main struct SiteSettingsTests {
    static var checks = 0
    static func require(_ condition:Bool,_ message:String) {
        precondition(condition,message); checks += 1
    }
    static func main() throws {
        let site = "https://example.com/club"
        let address = siteSettingsURL(for:site)!
        let origin = "https://example.com"
        require(address.absoluteString == "chrome://settings/content/siteDetails?site="+origin,"route to Chromium settings using only the origin")
        let displayed = browserDisplayAddress(address.absoluteString)
        require(displayed == "arc://settings/content/siteDetails?site="+origin,"display the Arc alias")
        require(browserURL(displayed) == address,"typing the displayed alias opens the same page")
        require(browserURL("browser://settings/")?.absoluteString == "chrome://settings/","browser alias")
        require(browserURL("arc://components")?.absoluteString == "chrome://components/","open the component updater")
        require(isAllowedBrowserURL("chrome://components/"),"restore the component updater")
        require(browserURL("arc://downloads")?.absoluteString == "chrome://downloads/" && isAllowedBrowserURL("chrome://downloads/"),"open Chromium download decisions in the profile")
        require(settingsPageURL("chrome://downloads/other") == nil && settingsPageURL("chrome://downloads/?q=x") == nil,"only allow the downloads root")
        for invalid in ["chrome://components/other","chrome://components/?q=update","arc://user@components/","arc://components/#x"] {
            require(settingsPageURL(invalid) == nil,"reject unsupported component routes")
        }
        let complexSite = "https://example.com:8443/a+b?x=1&y=a+b%26c#part"
        let complexAddress = siteSettingsURL(for:complexSite)!
        let parts = URLComponents(url:complexAddress,resolvingAgainstBaseURL:false)!
        require(parts.queryItems == [URLQueryItem(name:"site",value:"https://example.com:8443")],"preserve a non-default port and drop the path, query and fragment")
        require(webOrigin(for:"HTTP://EXAMPLE.COM:80/")?.absoluteString == "http://example.com","canonicalize scheme, host and default port")
        require(webOrigin(for:"https://[::1]:443/path")?.absoluteString == "https://[::1]","support IPv6 origins")
        require(settingsPageURL("chrome://settings/content/siteDetails?site=invalid&query=private#fragment")?.absoluteString == "chrome://settings/content/siteDetails","drop unusable site and query parameters")
        for invalid in ["file:///tmp/a","about:blank","javascript:alert(1)","https://user:password@example.com/"] {
            require(siteSettingsURL(for:invalid) == nil,"reject invalid site: "+invalid)
        }
        for invalid in ["chrome://settings.evil/","chrome://user@settings/","chrome://settings:80/","chrome://crash/","arc://settings\\@example.com/","chrome://settings/\n"] {
            require(!isAllowedBrowserURL(invalid),"reject unsupported internal page: "+invalid)
        }
        var session = BrowserSession.fresh()
        let sourceID = session.createTab(url:site)
        let source = session.tabs.first { $0.id == sourceID }!
        let original = session.siteActionTarget(for:sourceID)
        require(original == .init(tabID:sourceID,profileID:session.profiles[0].id,address:site),"bind an action to the tab, profile and exact address")
        session.tabs[0].url = origin+"/another-page"
        require(session.siteActionTarget(for:sourceID) != original,"a same-origin navigation changes the action target")
        let work = NativeProfile(id:UUID().uuidString,name:"Travail")
        session.profiles.append(work); session.spaces[0].profileID = work.id
        session.tabs[0].url = site
        require(session.siteActionTarget(for:sourceID) != original,"a profile switch changes the action target")

        let legacy = "chrome://settings/content/siteDetails?site="+site+"%3Faccount%3Dfixture%23private"
        let stillOpen = session.createTab(url:legacy,spaceID:source.spaceID)
        let nowClosed = session.createTab(url:legacy,spaceID:source.spaceID)
        session.closeTab(id:nowClosed)
        session.tabs[session.tabs.firstIndex(where:{ $0.id == stillOpen })!].archivedNavigation = .init(profileID:work.id,data:Data([42]))
        let dir = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try FileManager.default.createDirectory(at:dir,withIntermediateDirectories:true)
        defer { try? FileManager.default.removeItem(at:dir) }
        let store = SessionStore(directory:dir)
        // Exercise the reader with a snapshot written by the previous version.
        try JSONEncoder().encode(session).write(to:dir.appendingPathComponent("session.json"))
        let restored = try store.load()
        require(restored?.tabs.first(where:{ $0.id == stillOpen })?.url == address.absoluteString,"minimize the restored settings address")
        require(restored?.tabs.first(where:{ $0.id == stillOpen })?.archivedNavigation == nil,"discard the old settings navigation history")
        require(restored?.closedTabs.first(where:{ $0.id == nowClosed })?.url == address.absoluteString,"minimize the archived settings address")
        require(restored?.tabs.first(where:{ $0.id == sourceID })?.url == site,"preserve the original page")
        try store.save(session)
        let onDisk = try String(contentsOf:dir.appendingPathComponent("session.json"),encoding:.utf8)
        require(!onDisk.contains("account") && !onDisk.contains("fixture"),"omit the sensitive query in the next snapshot")
        print("Site settings: \(checks) checks passed")
    }
}
