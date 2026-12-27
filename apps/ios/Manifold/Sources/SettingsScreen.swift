import SwiftUI

private enum Sub: String { case home = "Settings", sound = "Sound", picture = "Picture", driving = "Driving", builds = "Your builds", help = "Help and support", activity = "Activity", about = "About" }
private let repo = "https://github.com/au12/Manifold"

struct SettingsScreen: View { let m: Machine, share: ([Any]) -> Void; @State private var at = Sub.home
    var body: some View { let _ = m.settings
        VStack(spacing: 0) {
            HStack(spacing: 12) { IconPress(icon: at == .home ? "xmark" : "chevron.left", name: at == .home ? "Back to the engine" : "Settings") { if at == .home { m.page = .drive } else { at = .home } }; Text(at.rawValue).title(); Spacer() }.frame(maxWidth: 640).padding(.horizontal, 14).padding(.vertical, 8)
            ScrollView { VStack(alignment: .leading, spacing: 12) { switch at {
                case .home: Home(m: m) { m.buzz.click(); at = $0 }
                case .sound: SoundPage(m: m)
                case .picture: PicturePage(m: m)
                case .driving: DrivingPage(m: m)
                case .builds: BuildsPage(m: m)
                case .help: HelpPage(m: m, share: share)
                case .activity: ActivityPage()
                case .about: AboutPage(m: m) } }.frame(maxWidth: 640).padding(.horizontal, 16).padding(.bottom, 20).frame(maxWidth: .infinity) }.id(at)
        }.background(C.floor.ignoresSafeArea()) }
}

private struct Home: View { let m: Machine, open: (Sub) -> Void
    var body: some View { let s = m.store, n = s.builds(m.garage.cars).count
        if let crash = Crash.name, crash != s.crashSeen { Notice(title: "Manifold closed by itself last time", text: "Make a report so it can be fixed.") { s.crashSeen = crash; open(.help) } }
        if s.volume < 0.02 { Notice(title: "The volume is all the way down", text: "Turn it up under Sound.") { open(.sound) } }
        SetGroup(name: "Hear and see") { NavRow(icon: "speaker.wave.2", title: "Sound", status: "Volume \(Int(s.volume * 100))%, vibration \(s.haptics ? "on" : "off")") { open(.sound) }; Rule(); NavRow(icon: "cube.transparent", title: "Picture", status: ["Detail adjusts itself", "High detail", "Low detail"][min(2, max(0, s.detail))]) { open(.picture) } }
        SetGroup(name: "Drive") { NavRow(icon: "gauge.with.needle", title: "Driving", status: "\(s.mph ? "Miles" : "Kilometers"), gas on the \(s.lefty ? "left" : "right")") { open(.driving) }; Rule(); NavRow(icon: "wrench.and.screwdriver", title: "Your builds", status: n == 0 ? "Every engine is stock" : n == 1 ? "One engine changed from stock" : "\(n) engines changed from stock") { open(.builds) } }
        SetGroup(name: "Help") { NavRow(icon: "waveform", title: "How the sound is made", status: m.store.tourAt > 1 ? "Go on where you left, or start over" : "From the four strokes to the note you hear") { m.openTour() }; Rule(); NavRow(icon: "tornado", title: "Turbos and superchargers", status: "How boost is made, and what you hear") { m.openTour(Machine.boost) }; Rule(); NavRow(icon: "questionmark.circle", title: "Help and support", status: Trace.on ? "Debug mode is on" : "Check everything, send a report", dot: Trace.on ? C.warn : nil) { open(.help) }; Rule(); NavRow(icon: "clock.arrow.circlepath", title: "Activity", status: "What the app has been doing") { open(.activity) }; Rule(); NavRow(icon: "info.circle", title: "About", status: "Version \(Report.version)") { open(.about) } }
        Link(destination: URL(string: repo)!) { Text("Manifold \(Report.version) · github.com/au12/Manifold").small().frame(maxWidth: .infinity).padding(12) }
    }
}
private struct SoundPage: View { let m: Machine
    var body: some View { let _ = m.settings; let s = m.store
        Text("Every sound is worked out as you listen: there are no recordings in the app.").words()
        Now(color: m.on ? C.good : C.quiet, title: m.on ? "Playing" : "The engine is off", text: "Built-in speakers can't play the lowest notes, which is where a V8 lives. Headphones or a speaker make the biggest difference of anything here.")
        Card { VStack(alignment: .leading, spacing: 0) { Text("Volume").item(); Slide(value: s.volume, name: "Volume") { v in m.setting { $0.volume = v } }; Text("On top of the device's own volume.").small() }.padding(.horizontal, 16).padding(.vertical, 11); Rule()
            SwitchRow(title: "Fuller phone speaker", text: "Lets you hear the low notes that the phone's own speaker can't play. Headphones, other speakers and recordings stay as they are.", on: s.fuller) { v in m.setting { $0.fuller = v } }; Rule()
            SwitchRow(title: "Vibration", text: m.buzz.works ? "Feel the engine through the pedal, and every pop, shift and limiter hit." : "This device can't vibrate.", on: s.haptics) { v in m.setting { $0.haptics = v }; m.say(v ? "Vibration on" : "Vibration off"); m.buzz.thump() } }
    }
}
private struct PicturePage: View { let m: Machine
    var body: some View { let _ = m.settings; let s = m.store
        Text("The engine is drawn from the same numbers the sound is made from.").words()
        Now(color: Screen.trouble.isEmpty ? C.good : C.red, title: Screen.trouble.isEmpty ? "Drawing \(Int(m[MF_FPS])) times a second" : "No picture", text: Screen.trouble.isEmpty ? "Left on automatic, detail drops when the device gets warm and comes back when it can." : Screen.trouble)
        Card { Picker_(title: "Detail", options: ["Automatic", "High", "Low"], chosen: s.detail) { v in m.setting { $0.detail = v }; m.say("Saved") }; Rule()
            SwitchRow(title: "Move with the phone", text: "The engine turns a little as you tilt your hand.", on: s.tilt) { v in m.setting { $0.tilt = v } }; Rule()
            SwitchRow(title: "Calm picture", text: "No shaking, no sparks and no flashing.", on: s.calm) { v in m.setting { $0.calm = v } }; Rule()
            SwitchRow(title: "Slowed picture", text: "Draws a fast engine slower than it turns, so your eye can follow the pistons. The sound stays real.", on: s.slowed) { v in m.setting { $0.slowed = v } } }
    }
}
private struct DrivingPage: View { let m: Machine
    var body: some View { let _ = m.settings; let s = m.store
        Text("Hold a pedal and slide up to press harder. N revs freely, D drives and shifts by itself, and M leaves the shifting to you. ESC, above the gas, eases the throttle so that the tires don't spin.").words()
        Card { Picker_(title: "Units", options: ["Kilometers, Nm, bar", "Miles, lb-ft, psi"], chosen: s.mph ? 1 : 0) { v in m.setting { $0.mph = v == 1 }; m.say("Saved") }; Rule(); Picker_(title: "Gas pedal", options: ["On the right", "On the left"], chosen: s.lefty ? 1 : 0) { v in m.setting { $0.lefty = v == 1 }; m.say("Saved") } }
    }
}
private struct BuildsPage: View { let m: Machine
    var body: some View { let _ = m.settings; let cars = m.store.builds(m.garage.cars).compactMap { m.garage[$0] }.sorted { $0.index < $1.index }
        Text("What you change on an engine is kept with that engine, on this device.").words()
        if cars.isEmpty { Now(color: C.quiet, title: "Every engine is stock", text: "Tap Build under the engine to change its exhaust, its tune or its cam.") }
        else { Card { ForEach(cars) { c in if c.id != cars[0].id { Rule() }; Button { m.choose(c) } label: { HStack(spacing: 14) { Portrait(id: c.id).frame(width: 60); VStack(alignment: .leading) { Text(c.short).item(); let k = c.changes(m.store.build(c)); Text(k == 1 ? "One change" : "\(k) changes").small() }; Spacer() }.padding(.horizontal, 16).padding(.vertical, 10) }.buttonStyle(Quiet()) } }
            Danger(title: "Put every engine back to stock", text: "This forgets the builds of \(cars.count) \(cars.count == 1 ? "engine" : "engines"). Favorites and quiz scores stay.", action: "Back to stock") { m.forgetBuilds(); m.say("Every engine is stock again") } }
    }
}
private struct HelpPage: View { let m: Machine, share: ([Any]) -> Void; @State private var found: [Finding]?; @State private var busy = false; @State private var debug = Trace.on; @State private var crash = Crash.last != nil; @State private var record = Trace.bytes() > 0
    var body: some View {
        Text("Most problems show up here in a few seconds.").words()
        Plain(text: busy ? "Checking" : "Check everything", on: true, icon: "checklist") { check() }
        if let found { Card { ForEach(Array(found.enumerated()), id: \.offset) { i, f in if i > 0 { Rule() }; HStack(alignment: .firstTextBaseline, spacing: 12) { Dot(color: f.good == true ? C.good : f.good == false ? C.red : C.warn); VStack(alignment: .leading, spacing: 1) { Text(f.title).item(); Text(f.text).small(C.soft); if let fix = f.fix { Plain(text: fix) { m.setting { if f.title == "Sound" { $0.volume = 0.8 } else if f.title == "Picture" { $0.detail = 2 } else { $0.haptics = true } }; check() }.padding(.top, 8) } } }.padding(.horizontal, 16).padding(.vertical, 12) } } }
        Card { VStack(alignment: .leading, spacing: 10) { Text("Report").strong(); Text((crash ? "The last crash is on record and will be in it. " : "") + "One file that says how the app is doing on this device. It holds no recording and nothing that says who or where you are, and it goes nowhere unless you send it.").small(C.soft)
            HStack(spacing: 8) { Plain(text: "Share the report") { Task { if let u = await Report.write(m) { share([u]) } else { m.say("The report could not be written") } } }; Plain(text: "Copy summary") { Task { UIPasteboard.general.string = await Report.text(m); m.say("Copied") } } }
            if crash { Button { Crash.forget(); crash = false } label: { Text("Forget the crash").small().padding(.vertical, 6) }.buttonStyle(Quiet()) } }.padding(16) }
        Card { SwitchRow(title: "Debug mode", text: "Keeps a detailed record on this device for the report. Switches itself off after a week.", on: debug) { v in debug = v; m.store.debugUntil = v ? Date().timeIntervalSince1970 + 7 * 86400 : 0; Trace.set(v); record = true; m.say(v ? "Debug mode on for a week" : "Debug mode off") }
            if debug || record { Rule(); HStack(spacing: 8) { if debug { Plain(text: "Mark this moment") { Trace.write("mark", "marked by hand, \(m.car.id) at \(m.rpm) rpm"); m.say("Marked") } }; Plain(text: "Delete the record") { Trace.clear(); record = false; m.say("Deleted") } }.padding(.horizontal, 16).padding(.vertical, 10) } }
    }
    private func check() { guard !busy else { return }; busy = true; Task { found = Report.check(await Report.facts(m)); busy = false } }
}
private struct ActivityPage: View {
    var body: some View { let all = Trace.recent().isEmpty ? Trace.troubles() : Trace.recent(), lines = Array(all.suffix(120).reversed())
        Text(Trace.on ? "The newest first, in UTC." : "Only problems are kept while debug mode is off.").words()
        if lines.isEmpty { Now(color: C.good, title: "Nothing to report", text: "No problems since the app started.") } else { Card { VStack(alignment: .leading, spacing: 6) { ForEach(Array(lines.enumerated()), id: \.offset) { _, l in Text(l.dropFirst(11).prefix(12) + l.dropFirst(24)).font(.system(size: 12, design: .monospaced)).foregroundStyle(C.soft) } }.padding(14) } }
    }
}
private struct AboutPage: View { let m: Machine
    var body: some View {
        Text("\(m.garage.cars.count) engines you can hear, see into, modify and drive. The app works without a connection, and never makes one.").words()
        Card { Fact(k: "Version", v: Report.version); Rule(); Fact(k: "Engines", v: "\(m.garage.cars.count)"); Rule(); Fact(k: "Graphics", v: Screen.name.isEmpty ? "none" : Screen.name); Rule(); Fact(k: "Sound", v: m.speaker.state == .playing ? "\(Int(m.speaker.rate / 1000)) kHz, \(Int(m.speaker.wait * 1000)) ms ahead" : "none") }
        Card { Out(icon: "chevron.left.forwardlash.chevron.right", title: "Source code", status: "github.com/au12/Manifold", to: repo); Rule(); Out(icon: "sparkles", title: "What's new", status: "Every release, with its notes", to: repo + "/releases"); Rule(); Out(icon: "ladybug", title: "Report a problem", status: "Opens GitHub", to: repo + "/issues") }
        Text("Built on Firing Order by Meenic, MIT license. The typeface is Barlow by The Barlow Project Authors, SIL Open Font License. Car names only say what was modeled; Manifold isn't connected with any maker.").small()
    }
}

// MARK: rows
private struct SetGroup<Inside: View>: View { let name: String; @ViewBuilder let inside: Inside; var body: some View { VStack(alignment: .leading, spacing: 7) { Text(name.uppercased()).label().kerning(0.8).padding(.leading, 6).padding(.top, 8); Card { inside } } } }
private struct Rule: View { var body: some View { C.line.frame(height: 1).padding(.leading, 16) } }
private struct Dot: View { let color: Color; var body: some View { Circle().fill(color).frame(width: 9, height: 9) } }
private struct Now: View { let color: Color, title: String, text: String; var body: some View { Card { HStack(alignment: .firstTextBaseline, spacing: 12) { Dot(color: color); VStack(alignment: .leading, spacing: 2) { Text(title).strong(); Text(text).small(C.soft) } }.padding(16) } } }
private struct Notice: View { let title: String, text: String; let go: () -> Void; var body: some View { Button(action: go) { HStack(spacing: 12) { Image(systemName: "exclamationmark.circle").font(.system(size: 20)).foregroundStyle(C.warn); VStack(alignment: .leading) { Text(title).item(); Text(text).small(C.soft) }; Spacer(); Image(systemName: "chevron.right").font(.system(size: 13, weight: .semibold)).foregroundStyle(C.quiet) }.multilineTextAlignment(.leading).padding(16).background(C.notice, in: RoundedRectangle(cornerRadius: 16)) }.buttonStyle(Quiet()) } }
private struct RowBody: View { let icon: String, title: String, status: String, dot: Color?, end: String
    var body: some View { HStack(spacing: 14) { Image(systemName: icon).font(.system(size: 17, weight: .medium)).foregroundStyle(C.chalk).frame(width: 38, height: 38).background(C.iron3, in: RoundedRectangle(cornerRadius: 10)); VStack(alignment: .leading, spacing: 1) { Text(title).item(); HStack(spacing: 7) { if let dot { Dot(color: dot) }; Text(status).small() } }.multilineTextAlignment(.leading); Spacer(minLength: 4); Image(systemName: end).font(.system(size: 13, weight: .semibold)).foregroundStyle(C.quiet) }.padding(.horizontal, 16).padding(.vertical, 10).frame(minHeight: 64) } }
private struct NavRow: View { let icon: String, title: String, status: String; var dot: Color? = nil; let go: () -> Void; var body: some View { Button(action: go) { RowBody(icon: icon, title: title, status: status, dot: dot, end: "chevron.right") }.buttonStyle(Quiet()).accessibilityLabel("\(title). \(status)").accessibilityIdentifier(title) } }
private struct Out: View { let icon: String, title: String, status: String, to: String; var body: some View { Link(destination: URL(string: to)!) { RowBody(icon: icon, title: title, status: status, dot: nil, end: "arrow.up.right") } } }
private struct SwitchRow: View { let title: String, text: String, on: Bool; let change: (Bool) -> Void; var body: some View { HStack(spacing: 14) { VStack(alignment: .leading, spacing: 1) { Text(title).item(); Text(text).small() }.frame(maxWidth: .infinity, alignment: .leading); Flip(name: title, on: on, change: change) }.padding(.horizontal, 16).padding(.vertical, 11) } }
private struct Picker_: View { let title: String, options: [String], chosen: Int; let pick: (Int) -> Void
    var body: some View { SwiftUI.Menu { Picker(title, selection: Binding(get: { chosen }, set: pick)) { ForEach(options.indices, id: \.self) { Text(options[$0]).tag($0) } } } label: { HStack { VStack(alignment: .leading, spacing: 1) { Text(title).item(); Text(options[min(options.count - 1, max(0, chosen))]).small() }; Spacer(); Image(systemName: "chevron.up.chevron.down").font(.system(size: 13, weight: .semibold)).foregroundStyle(C.quiet) }.padding(.horizontal, 16).padding(.vertical, 10).frame(minHeight: 60).contentShape(Rectangle()) }.buttonStyle(Quiet()) }
}
private struct Danger: View { let title: String, text: String, action: String; let yes: () -> Void; @State private var ask = false
    var body: some View { Card { if !ask { Button { ask = true } label: { Text(title).item(C.danger).padding(16).frame(maxWidth: .infinity, alignment: .leading) }.buttonStyle(Quiet()) } else { VStack(alignment: .leading, spacing: 12) { Text(text).words(); HStack(spacing: 8) { Button { ask = false; yes() } label: { Text(action).strong().frame(maxWidth: .infinity).frame(height: 48).background(C.deep, in: RoundedRectangle(cornerRadius: 12)) }.buttonStyle(Quiet()); Plain(text: "Keep") { ask = false } } }.padding(16) } } }
}
private struct Fact: View { let k: String, v: String; var body: some View { HStack { Text(k).item(); Spacer(); Text(v).words().multilineTextAlignment(.trailing) }.padding(.horizontal, 16).padding(.vertical, 13) } }
