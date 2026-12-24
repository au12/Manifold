import Foundation

/// Finds the app's own files for the web view. Everything it shows comes from inside the app.
public struct Assets {
    public static let scheme = "firing-order"
    public static let start = URL(string: "firing-order://app/index.html")!
    let root: URL

    public init(root: URL) { self.root = root.standardizedFileURL }

    public static let kinds: [String: String] = [
        "html": "text/html", "js": "text/javascript", "css": "text/css", "json": "application/json", "wasm": "application/wasm",
        "svg": "image/svg+xml", "png": "image/png", "jpg": "image/jpeg", "woff2": "font/woff2", "txt": "text/plain", "webmanifest": "application/manifest+json",
    ]
    public static func kind(_ name: String) -> String { kinds[(name as NSString).pathExtension.lowercased()] ?? "application/octet-stream" }

    /// The file for an address, or nil when it is missing or points outside the folder.
    public func file(for url: URL) -> URL? {
        guard url.scheme == Assets.scheme, url.host == "app" else { return nil }
        var path = url.path
        if path.isEmpty || path == "/" { path = "/index.html" }
        let full = URL(fileURLWithPath: root.path + path).standardizedFileURL
        guard full.path.hasPrefix(root.path + "/") else { return nil }
        var folder: ObjCBool = false
        guard FileManager.default.fileExists(atPath: full.path, isDirectory: &folder), !folder.boolValue else { return nil }
        return full
    }

    /// A name that is safe to offer in a save panel.
    public static func safeName(_ name: String) -> String {
        let keep = name.unicodeScalars.map { CharacterSet.alphanumerics.contains($0) || " ._-".unicodeScalars.contains($0) ? Character($0) : "-" }
        let s = String(keep).trimmingCharacters(in: CharacterSet(charactersIn: ". "))
        return s.isEmpty ? "firing-order.wav" : String(s.prefix(120))
    }
}
