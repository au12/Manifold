import AVFAudio
import Foundation
import MachO
import MetricKit
import UIKit

/// One step of the app's job and how it stands.
struct Finding { let title: String; let good: Bool?; let text: String; var fix: String? = nil }

/// "Check everything", and the report: one file that already says what is wrong. As Report.kt.
enum Report {
    /// What the checks look at, as plain numbers, so the verdicts can be tested without a phone.
    struct Facts { var speaker = Speaker.State.playing, rate = 48000.0, reopened = 0, lastError = "", moving = true, load = 0.2, volume = 0.8, media = 0.5, fps = 60.0, picture = "Apple GPU", pictureTrouble = "", quality = 1.0, vibrates = true, haptics = true, free = 9_000_000_000 as Int64 }

    @MainActor static func facts(_ m: Machine) async -> Facts {
        let was = m.speaker.made; try? await Task.sleep(nanoseconds: 260_000_000); let s = m.speaker
        let free = (try? URL(fileURLWithPath: NSHomeDirectory()).resourceValues(forKeys: [.volumeAvailableCapacityForImportantUsageKey]))?.volumeAvailableCapacityForImportantUsage ?? 0
        return Facts(speaker: s.state, rate: s.rate, reopened: s.reopened, lastError: s.lastError, moving: s.made != was, load: Double(m[MF_LOAD]), volume: m.store.volume, media: mediaVolume(), fps: Double(m[MF_FPS]), picture: Screen.name, pictureTrouble: Screen.trouble, quality: Double(m[MF_QUALITY]), vibrates: m.buzz.works, haptics: m.buzz.on, free: free)
    }

    static func check(_ f: Facts) -> [Finding] {
        let sound: Finding, simulation: Finding, picture: Finding
        if f.speaker == .silent { sound = Finding(title: "Sound", good: false, text: "This device gave the app no loudspeaker, so the engine runs in silence. Close other apps that play or record sound, then open Manifold again." + (f.lastError.isEmpty ? "" : " The system said: \(f.lastError)")) }
        else if f.speaker == .off || !f.moving { sound = Finding(title: "Sound", good: false, text: "The sound has stopped. Leave the app and come back to start it again.") }
        else if f.volume < 0.02 { sound = Finding(title: "Sound", good: false, text: "Manifold's own volume is all the way down.", fix: "Turn it up") }
        else if f.media < 0.01 { sound = Finding(title: "Sound", good: false, text: "The device's volume is off. Press volume up while the app is open.") }
        else { sound = Finding(title: "Sound", good: true, text: "Playing at \(Int(f.rate / 1000)) kHz." + (f.reopened > 0 ? " The sound path changed \(f.reopened) times since the start." : "")) }
        if f.load > 0.85 { simulation = Finding(title: "Simulation", good: false, text: "This engine is almost too much for the device: \(pct(f.load)) of the time there is. Slow motion and smaller engines are lighter.") }
        else if f.load > 0.55 { simulation = Finding(title: "Simulation", good: nil, text: "Keeping up, using \(pct(f.load)) of the time there is.") }
        else { simulation = Finding(title: "Simulation", good: true, text: "Keeping up easily, using \(pct(f.load)) of the time there is.") }
        if f.picture.isEmpty || !f.pictureTrouble.isEmpty { picture = Finding(title: "Picture", good: false, text: "The graphics chip refused the drawing. \(f.pictureTrouble.prefix(200))") }
        else if f.fps > 0.1, f.fps < 24, f.quality <= 0.61 { picture = Finding(title: "Picture", good: nil, text: "Drawing \(Int(f.fps)) times a second, at the lowest detail. The device may be hot or saving its battery.") }
        else if f.fps > 0.1, f.fps < 24 { picture = Finding(title: "Picture", good: nil, text: "Drawing \(Int(f.fps)) times a second. Choosing low detail makes it smoother.", fix: "Use low detail") }
        else { picture = Finding(title: "Picture", good: true, text: "Drawing \(Int(f.fps)) times a second at \(pct(f.quality)) detail.") }
        let vibration = !f.vibrates ? Finding(title: "Vibration", good: nil, text: "This device can't vibrate.") : !f.haptics ? Finding(title: "Vibration", good: nil, text: "Switched off in the app.", fix: "Switch it on") : Finding(title: "Vibration", good: true, text: "On. Hold a pedal to feel the engine.")
        let storage = f.free < 60 << 20 ? Finding(title: "Storage", good: false, text: "The device is nearly full, so a recording may stop early.") : Finding(title: "Storage", good: true, text: "Room for \(min(9999, f.free / 192_000 / 60)) minutes of recording.")
        return [sound, simulation, picture, vibration, storage]
    }

    /// The page at the front of the report.
    static func summary(_ findings: [Finding], _ facts: [(String, String)], crash: String?, troubles: [String], newest: [String]) -> String {
        let bad = findings.filter { $0.good == false }, meh = findings.filter { $0.good == nil }; func all(_ f: [Finding]) -> String { f.map { "\($0.title): \($0.text)" }.joined(separator: " ") }
        var t = "# Manifold report\n\n" + (crash != nil ? "The app crashed. The cause is below." : !bad.isEmpty ? all(bad) : !meh.isEmpty ? "Everything works, with something to note: " + all(meh) : "Everything checked is working.") + "\n\n## Step by step\n\n"
        for f in findings { t += "- \(f.good == true ? "Good" : f.good == false ? "PROBLEM" : "Note"): \(f.title). \(f.text)\n" }
        t += "\n## This device and this moment\n\n" + facts.map { "- \($0.0): \($0.1)\n" }.joined() + "\n## Last crash\n\n" + (crash.map { "```\n\($0.trimmingCharacters(in: .whitespacesAndNewlines))\n```" } ?? "None on record.") + "\n\n## Lines that look like trouble\n\n"
        let bits = ["fail", "error", "lost", "refused", "could not"], lines = troubles + newest.filter { l in !troubles.contains(l) && bits.contains { l.lowercased().contains($0) } }
        t += lines.isEmpty ? "None.\n" : "```\n" + lines.suffix(40).joined(separator: "\n") + "\n```\n"
        return t + "\n## Left out\n\nEmail addresses, network and device addresses, links, folders, keys and serial numbers are removed as each line is written. The report has no recording in it, and nobody gets it unless you send it.\n"
    }

    @MainActor static func about(_ m: Machine) -> [(String, String)] {
        let d = UIDevice.current, s = m.speaker
        return [("App", "\(version) (\(Bundle.main.infoDictionary?["CFBundleVersion"] as? String ?? "?"))"), (d.systemName, d.systemVersion), ("Device", model), ("Graphics", Screen.name.isEmpty ? "none" : Screen.name), ("Engine", "\(m.car.id), \(m.on ? "running at \(m.rpm) rpm" : "off")"), ("Build", m.buildText), ("Sound", "state \(s.state.rawValue), \(Int(s.rate)) Hz, \(Int(s.wait * 1000)) ms ahead, reopened \(s.reopened)\(s.lastError.isEmpty ? "" : ", error \(Trace.clean(s.lastError))")"),
                ("Simulation load", pct(Double(m[MF_LOAD]))), ("Picture", "\(Int(m[MF_FPS])) a second, detail \(pct(Double(m[MF_QUALITY])))"), ("Listening from", Machine.mics[m.mic].name), ("Debug mode", Trace.on ? "on" : "off")]
    }
    static var version: String { Bundle.main.infoDictionary?["CFBundleShortVersionString"] as? String ?? "0" }
    static var model: String { var u = utsname(); uname(&u); return withUnsafeBytes(of: &u.machine) { String(decoding: $0.prefix { $0 != 0 }, as: UTF8.self) } }

    @MainActor static func text(_ m: Machine) async -> String { summary(check(await facts(m)), about(m), crash: Crash.last, troubles: Trace.troubles(), newest: Trace.recent()) }
    @MainActor static func write(_ m: Machine) async -> URL? {
        Trace.flush(); let f = FileManager.default, dir = f.temporaryDirectory.appendingPathComponent("reports"), stamp = String(Trace.time().prefix(16)).replacingOccurrences(of: ":", with: "").replacingOccurrences(of: "-", with: ""), inside = dir.appendingPathComponent("manifold-report-\(stamp)")
        try? f.removeItem(at: dir); let front = await text(m)
        do {
            try f.createDirectory(at: inside, withIntermediateDirectories: true); try front.write(to: inside.appendingPathComponent("summary.md"), atomically: true, encoding: .utf8)
            let record = Trace.files().compactMap { try? String(contentsOf: $0, encoding: .utf8) }.joined(); try (record.isEmpty ? "Debug mode was off, so there is no record. The newest warnings:\n" + Trace.troubles().joined(separator: "\n") : record).write(to: inside.appendingPathComponent("timeline.txt"), atomically: true, encoding: .utf8)
            try m.now.enumerated().map { "\($0.offset) \($0.element)" }.joined(separator: "\n").write(to: inside.appendingPathComponent("state.txt"), atomically: true, encoding: .utf8)
            // The system zips a folder when it is asked for one to upload.
            var wrong: NSError?, out: URL?; NSFileCoordinator().coordinate(readingItemAt: inside, options: .forUploading, error: &wrong) { zip in let to = inside.appendingPathExtension("zip"); if (try? f.copyItem(at: zip, to: to)) != nil { out = to } }
            Trace.log("report", out == nil ? "could not be zipped" : "made"); return out ?? inside.appendingPathComponent("summary.md")
        } catch { Trace.trouble("report", "could not be written: \(error.localizedDescription)"); return nil }
    }
    private static func pct(_ v: Double) -> String { "\(Int((v * 100).rounded()))%" }
    @MainActor private static func mediaVolume() -> Double { Double(AVAudioSession.sharedInstance().outputVolume) }
}

/// Keeps the last crash. Apple hands over what it saw of it at the next start or soon after; with the names left in the app each frame says where it was.
final class Crash: NSObject, MXMetricManagerSubscriber {
    static let shared = Crash(); private static var file: URL { FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0].appendingPathComponent("last-crash.txt") }
    static var last: String? { try? String(contentsOf: file, encoding: .utf8) }
    /// Which crash it is: its first line has the time and the cause.
    static var name: String? { last?.components(separatedBy: "\n").first }
    static func forget() { try? FileManager.default.removeItem(at: file) }
    static func keep(_ t: String) { try? FileManager.default.createDirectory(at: file.deletingLastPathComponent(), withIntermediateDirectories: true); try? t.write(to: file, atomically: true, encoding: .utf8) }
    func watch() {
        MXMetricManager.shared.add(self)
        NSSetUncaughtExceptionHandler { e in Crash.keep("\(Trace.time()) \(e.name.rawValue): \(Trace.clean(e.reason ?? ""))\n" + e.callStackSymbols.prefix(40).joined(separator: "\n")); Trace.flush() }
    }
    func didReceive(_ payloads: [MXDiagnosticPayload]) {
        guard let p = payloads.last(where: { !($0.crashDiagnostics ?? []).isEmpty }), let c = p.crashDiagnostics?.last else { return }
        Crash.keep("\(Trace.time(p.timeStampEnd)) \(c.metaData.applicationBuildVersion), \(c.terminationReason ?? "no reason given"), signal \(c.signal?.intValue ?? 0), type \(c.exceptionType?.intValue ?? 0)\n" + Crash.frames(c.callStackTree.jsonRepresentation()))
    }
    /// The frames of the thread that crashed, as names where this build still has them at the same place.
    static func frames(_ json: Data) -> String {
        guard let o = try? JSONSerialization.jsonObject(with: json) as? [String: Any], let stacks = o["callStacks"] as? [[String: Any]], let s = stacks.first(where: { $0["threadAttributed"] as? Bool == true }) ?? stacks.first else { return "" }
        var out: [String] = [], at = (s["callStackRootFrames"] as? [[String: Any]])?.first
        while let f = at, out.count < 50 {
            let name = f["binaryName"] as? String ?? "?", off = (f["offsetIntoBinaryTextSegment"] as? NSNumber)?.uint64Value ?? 0; var line = "\(name) +\(off)"
            if name == "Manifold", let base = _dyld_get_image_header(0) { var i = Dl_info(); if dladdr(UnsafeRawPointer(base).advanced(by: Int(off)), &i) != 0, let n = i.dli_sname { line += " \(String(cString: n))" } }
            out.append(line); at = (f["subFrames"] as? [[String: Any]])?.first
        }
        return out.joined(separator: "\n")
    }
}
