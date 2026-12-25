import Foundation

/// Debug mode's record: one line per event, with the time in UTC to the millisecond, a category and what happened. Off,
/// the normal state, it costs one check of `on`. The newest warnings are kept whatever the switch says. As Trace.kt.
enum Trace {
    private(set) static var on = false
    private static let most = 2 * 1024 * 1024                      // bytes per file, and there are two
    private static var dir: URL?; private static let lock = NSRecursiveLock(); private static var waiting: [String] = [], newest: [String] = [], trouble_: [String] = []; private static var scheduled = false
    private static let writer = DispatchQueue(label: "trace", qos: .utility)
    private static let stamp: DateFormatter = { let f = DateFormatter(); f.locale = Locale(identifier: "en_US_POSIX"); f.timeZone = TimeZone(identifier: "UTC"); f.dateFormat = "yyyy-MM-dd'T'HH:mm:ss.SSS'Z'"; return f }()

    static func open(_ folder: URL, _ enabled: Bool) { dir = folder; on = enabled }
    static func set(_ enabled: Bool) { if enabled { on = true; write("debug", "switched on") } else if on { write("debug", "switched off"); on = false; flush() } }
    /// Notes an event. The text is only put together while debug mode is on.
    static func log(_ category: String, _ text: @autoclosure () -> String) { if on { write(category, text()) } }
    /// Something went wrong. Kept even while debug mode is off.
    static func trouble(_ category: String, _ text: String) { let line = "\(time()) \(category) \(clean(text))"; lock.lock(); trouble_.append(line); if trouble_.count > 40 { trouble_.removeFirst() }; lock.unlock(); if on { put(line) } }
    static func write(_ category: String, _ text: String) { put("\(time()) \(category) \(clean(text))") }
    static func time(_ at: Date = Date()) -> String { stamp.string(from: at) }

    private static func put(_ line: String) {
        lock.lock(); defer { lock.unlock() }; waiting.append(line); newest.append(line); if newest.count > 400 { newest.removeFirst() }
        if !scheduled { scheduled = true; writer.asyncAfter(deadline: .now() + 0.4) { flush() } }
    }
    static func flush() {
        lock.lock(); defer { lock.unlock() }; scheduled = false; let batch = waiting; waiting = []; guard let dir, !batch.isEmpty else { return }
        let m = FileManager.default, f = dir.appendingPathComponent("phone.log"), old = dir.appendingPathComponent("phone.log.1"); try? m.createDirectory(at: dir, withIntermediateDirectories: true)
        if size(f) > most { try? m.removeItem(at: old); try? m.moveItem(at: f, to: old) }
        if !m.fileExists(atPath: f.path) { m.createFile(atPath: f.path, contents: nil) }
        if let h = try? FileHandle(forWritingTo: f) { _ = try? h.seekToEnd(); try? h.write(contentsOf: Data((batch.joined(separator: "\n") + "\n").utf8)); try? h.close() }
    }
    private static func size(_ u: URL) -> Int { ((try? FileManager.default.attributesOfItem(atPath: u.path))?[.size] as? NSNumber)?.intValue ?? 0 }
    /// The record, oldest first.
    static func files() -> [URL] { guard let dir else { return [] }; return ["phone.log.1", "phone.log"].map { dir.appendingPathComponent($0) }.filter { FileManager.default.fileExists(atPath: $0.path) } }
    static func bytes() -> Int { files().reduce(0) { $0 + size($1) } }
    static func recent() -> [String] { lock.lock(); defer { lock.unlock() }; return newest }
    static func troubles() -> [String] { lock.lock(); defer { lock.unlock() }; return trouble_ }
    static func clear() { lock.lock(); waiting = []; newest = []; trouble_ = []; lock.unlock(); for f in files() { try? FileManager.default.removeItem(at: f) } }

    private static let rules: [(NSRegularExpression, String)] = [
        ("[\\w.+-]+@[\\w-]+(\\.[\\w-]+)+", "<email>"), ("\\b(?:[0-9A-Fa-f]{2}[:-]){5}[0-9A-Fa-f]{2}\\b", "<device address>"), ("\\b\\d{1,3}(?:\\.\\d{1,3}){3}\\b", "<address>"), ("(?i)\\b(?:https?|file|content)://\\S+", "<link>"),
        ("(?i)\\b(password|passcode|token|secret|serial|key)\\b\\s*[=:]\\s*\\S+", "$1=<left out>"), ("(/private)?/var/(mobile|containers)/\\S*|/Users/\\S+", "<folder>"),
    ].map { (try! NSRegularExpression(pattern: $0.0), $0.1) }
    /// Takes out what could say who or where someone is. The app has none of it; an error message from the system might.
    static func clean(_ text: String) -> String { rules.reduce(String(text.replacingOccurrences(of: "\n", with: " ").prefix(2000))) { t, r in r.0.stringByReplacingMatches(in: t, range: NSRange(t.startIndex..., in: t), withTemplate: r.1) } }
}
