import AppKit
import ManifoldCore
import WebKit

/// Hands the web view the files inside the app.
final class Files: NSObject, WKURLSchemeHandler {
    let assets: Assets
    init(_ a: Assets) { assets = a }
    func webView(_ v: WKWebView, start task: WKURLSchemeTask) {
        guard let url = task.request.url, let file = assets.file(for: url), let data = try? Data(contentsOf: file) else {
            task.didReceive(HTTPURLResponse(url: task.request.url ?? Assets.start, statusCode: 404, httpVersion: "HTTP/1.1", headerFields: nil)!)
            task.didFinish(); return
        }
        task.didReceive(HTTPURLResponse(url: url, statusCode: 200, httpVersion: "HTTP/1.1",
                                        headerFields: ["Content-Type": Assets.kind(file.lastPathComponent), "Content-Length": "\(data.count)"])!)
        task.didReceive(data); task.didFinish()
    }
    func webView(_ v: WKWebView, stop task: WKURLSchemeTask) {}
}

final class App: NSObject, NSApplicationDelegate, WKNavigationDelegate, WKUIDelegate, WKScriptMessageHandler, NSMenuItemValidation {
    var window: NSWindow!
    var web: WKWebView!
    let testFile: String? = { let a = CommandLine.arguments; return a.firstIndex(of: "--self-test").flatMap { $0 + 1 < a.count ? a[$0 + 1] : nil } }()

    func applicationDidFinishLaunching(_ n: Notification) {
        let root = Bundle.main.resourceURL!.appendingPathComponent("web")
        let c = WKWebViewConfiguration()
        c.setURLSchemeHandler(Files(Assets(root: root)), forURLScheme: Assets.scheme)
        c.mediaTypesRequiringUserActionForPlayback = []
        c.userContentController.addUserScript(WKUserScript(source: "window.__SHELL__ = 'Mac'", injectionTime: .atDocumentStart, forMainFrameOnly: true))
        c.userContentController.add(self, name: "save")
        c.userContentController.add(self, name: "test")
        web = WKWebView(frame: .zero, configuration: c)
        web.navigationDelegate = self; web.uiDelegate = self
        web.setValue(false, forKey: "drawsBackground")

        // A MacBook set to larger text has less room than 1320 by 840, and the red button would open beside the screen.
        let room = NSScreen.main?.visibleFrame.size ?? NSSize(width: 1320, height: 900)
        window = NSWindow(contentRect: NSRect(x: 0, y: 0, width: min(1320, room.width), height: min(840, room.height - 32)), styleMask: [.titled, .closable, .miniaturizable, .resizable], backing: .buffered, defer: false)
        window.title = "Manifold"
        window.appearance = NSAppearance(named: .darkAqua)
        window.backgroundColor = NSColor(red: 0.059, green: 0.075, blue: 0.082, alpha: 1)
        window.contentMinSize = NSSize(width: 860, height: 420)        // as on Windows. A window opened lower than this would come back taller than the screen the next time
        window.collectionBehavior = .fullScreenPrimary
        window.isReleasedWhenClosed = false
        window.contentView = web
        window.center(); window.setFrameAutosaveName("main")
        window.makeKeyAndOrderFront(nil); window.makeFirstResponder(web)
        NSApp.activate(ignoringOtherApps: true)
        web.load(URLRequest(url: Assets.start))
        if testFile != nil { DispatchQueue.main.asyncAfter(deadline: .now() + 90) { self.finish("{\"ok\":false,\"why\":\"timed out\"}") } }
    }
    func applicationShouldTerminateAfterLastWindowClosed(_ a: NSApplication) -> Bool { true }

    // Only the app's own pages open here; everything else goes to the browser.
    func webView(_ v: WKWebView, decidePolicyFor a: WKNavigationAction, decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) {
        guard let url = a.request.url else { return decisionHandler(.cancel) }
        if url.scheme == Assets.scheme || url.scheme == "blob" || url.absoluteString == "about:blank" { return decisionHandler(.allow) }
        if url.scheme == "https" { NSWorkspace.shared.open(url) }
        decisionHandler(.cancel)
    }
    func webView(_ v: WKWebView, createWebViewWith c: WKWebViewConfiguration, for a: WKNavigationAction, windowFeatures: WKWindowFeatures) -> WKWebView? {
        if let url = a.request.url, url.scheme == "https" { NSWorkspace.shared.open(url) }
        return nil
    }
    func webView(_ v: WKWebView, didFinish n: WKNavigation!) { if testFile != nil { v.evaluateJavaScript(selfTest) } }
    func webViewWebContentProcessDidTerminate(_ v: WKWebView) { v.reload() }

    func userContentController(_ u: WKUserContentController, didReceive m: WKScriptMessage) {
        if m.name == "test", let s = m.body as? String { return finish(s) }
        guard m.name == "save" else { return }
        guard let d = m.body as? [String: String], let name = d["name"], let data = d["data"].flatMap({ Data(base64Encoded: $0) }) else { return saved(false) }
        let p = NSSavePanel()
        p.nameFieldStringValue = Assets.safeName(name)
        p.beginSheetModal(for: window) { r in
            var kept = false
            if r == .OK, let url = p.url { do { try data.write(to: url); kept = true } catch { NSAlert(error: error).runModal() } }
            self.saved(kept)
        }
    }
    /// The page waits for this before it says that a recording is kept.
    func saved(_ kept: Bool) { web.evaluateJavaScript("window.saved && window.saved(\(kept)); 0") }
    func finish(_ s: String) {
        guard let f = testFile else { return }
        try? s.write(toFile: f, atomically: true, encoding: .utf8); print(s)
        exit(s.contains("\"ok\":true") ? 0 : 1)
    }

    /// The page knows what may happen now: in the quiz, in the walk or before the start. See menu() in app.js.
    func pick(_ what: String) { web.evaluateJavaScript("window.manifold && manifold.menu && manifold.menu('\(what)'); 0") }
    @objc func startStop() { pick("start") }
    @objc func nextEngine() { pick("next") }
    @objc func previousEngine() { pick("previous") }
    @objc func allEngines() { pick("engines") }
    @objc func garage() { pick("build") }
    @objc func quiz() { pick("quiz") }
    @objc func record() { pick("record") }
    @objc func settings() { pick("settings") }
    @objc func source() { NSWorkspace.shared.open(URL(string: "https://github.com/au12/Manifold")!) }
    /// Behind an open save panel the page stays as it is: a second recording could take the answer meant for the first.
    func validateMenuItem(_ i: NSMenuItem) -> Bool { i.action == #selector(source) || window?.attachedSheet == nil }
}

func menu(_ title: String, _ items: [NSMenuItem]) -> NSMenuItem { let m = NSMenu(title: title); items.forEach(m.addItem); let i = NSMenuItem(); i.submenu = m; return i }
func item(_ title: String, _ action: Selector?, _ key: String = "", _ mods: NSEvent.ModifierFlags = .command) -> NSMenuItem { let i = NSMenuItem(title: title, action: action, keyEquivalent: key); i.keyEquivalentModifierMask = mods; return i }

let app = NSApplication.shared
let delegate = App()
app.setActivationPolicy(.regular)
app.delegate = delegate
let main = NSMenu()
main.addItem(menu("Manifold", [item("About Manifold", #selector(NSApplication.orderFrontStandardAboutPanel(_:))), .separator(), item("Settings…", #selector(App.settings), ","), .separator(),
                                   item("Hide Manifold", #selector(NSApplication.hide(_:)), "h"), item("Hide Others", #selector(NSApplication.hideOtherApplications(_:)), "h", [.command, .option]), .separator(), item("Quit Manifold", #selector(NSApplication.terminate(_:)), "q")]))
main.addItem(menu("Edit", [item("Cut", #selector(NSText.cut(_:)), "x"), item("Copy", #selector(NSText.copy(_:)), "c"), item("Paste", #selector(NSText.paste(_:)), "v"), item("Select All", #selector(NSText.selectAll(_:)), "a")]))
main.addItem(menu("Engine", [item("Start or Stop", #selector(App.startStop), "\r"), .separator(), item("All Engines", #selector(App.allEngines), "k"), item("Next Engine", #selector(App.nextEngine), "]"), item("Previous Engine", #selector(App.previousEngine), "["), .separator(),
                             item("Build", #selector(App.garage), "e"), item("Guess the Engine", #selector(App.quiz), "g"), .separator(), item("Record or Stop Recording", #selector(App.record), "r")]))
let windows = menu("Window", [item("Minimize", #selector(NSWindow.performMiniaturize(_:)), "m"), item("Zoom", #selector(NSWindow.performZoom(_:))), item("Enter Full Screen", #selector(NSWindow.toggleFullScreen(_:)), "f", [.command, .control]), item("Close", #selector(NSWindow.performClose(_:)), "w")])
main.addItem(windows); app.windowsMenu = windows.submenu
main.addItem(menu("Help", [item("Manifold on GitHub", #selector(App.source))]))
app.mainMenu = main
app.run()
