import Foundation
import Observation
import UIKit

enum Page { case drive, garage, quiz, settings, tour }
enum Panel { case none, build, listen, slow }

/// Everything the screens show and every button does. The work itself happens in the shared C++ (apps/phone). As Machine.kt.
@MainActor @Observable final class Machine {
    let core: OpaquePointer, garage: Garage, store: Store, buzz = Buzz(), speaker: Speaker
    private(set) var car: Car
    private(set) var build: [Double]
    /// The build Back to stock has just undone, to bring it back. Until you change something, leave Build or choose another engine.
    private(set) var before: [Double]?
    var page = Page.drive
    private(set) var panel = Panel.none
    private(set) var view = 0
    private(set) var mic = 0
    private(set) var tunnel = false
    private(set) var pace = 1.0
    private(set) var stock = false
    /// The first start: until then there is one button on the screen.
    private(set) var awake = false
    private(set) var favorites: Set<String>
    private(set) var toast: String?
    /// Counts up whenever a setting is changed, for screens that show settings.
    private(set) var settings = 0
    private(set) var quiz = [Int32](repeating: 0, count: Int(MQ_STATE))
    private(set) var best = false
    private(set) var paused = false
    /// The other app only borrowed the sound: when it gives it back, the engine goes on by itself.
    @ObservationIgnored private var borrowed = false
    /// What the numbers on the screen say. They change only when what they show changes.
    private(set) var rpm = 0
    private(set) var gear = 0
    private(set) var speed = 0
    private(set) var over = false
    /// The light on the ESC button.
    private(set) var escLit = false
    private(set) var on = false
    private(set) var lever = 0
    private(set) var demo = false
    private(set) var recording = false
    /// A recording that ended because you left, until it has been offered.
    private(set) var kept: URL?
    private(set) var tapeSeconds = 0
    private(set) var hint = ""
    private(set) var note = ""
    private(set) var dynoRuns = 0
    private(set) var power = ""
    private(set) var loud = ""
    private(set) var numbers: [String] = Array(repeating: "", count: 6)
    private(set) var peak = 0
    /// Counts the frames, for what is drawn again in every one of them.
    private(set) var beat = 0
    /// What the simulation is doing, copied once a frame.
    @ObservationIgnored private(set) var now = [Float](repeating: 0, count: Int(MF_STATE))
    @ObservationIgnored private var frames = 0
    @ObservationIgnored private var pops = -1
    @ObservationIgnored private var tooFast = -1
    @ObservationIgnored private var tape: URL?
    @ObservationIgnored private var tapes: URL
    @ObservationIgnored private var quizMode_ = 0
    @ObservationIgnored private var toastAt = 0
    @ObservationIgnored private var feet = [0.0, 0.0]

    subscript<T: BinaryInteger>(_ k: T) -> Float { now[Int(k)] }
    func flag(_ bit: Int) -> Bool { Int(self[MF_FLAGS]) & bit != 0 }

    init(garage: Garage, store: Store, tapes: URL) {
        self.garage = garage; self.store = store; self.tapes = tapes; core = mf_new()!; speaker = Speaker(core); let c = garage[store.last] ?? garage["vw-cc"] ?? garage.cars[0]; car = c; build = store.build(c); favorites = store.favorites
        applySettings(); mf_choose(core, Int32(c.index), build, 0); Trace.log("engine", "\(c.id), \(c.changes(build)) changes from stock")
        speaker.onPause = { [weak self] why, passing in MainActor.assumeIsolated { self?.pause(why, passing) } }; speaker.onResume = { [weak self] in MainActor.assumeIsolated { self?.returned() } }; speaker.onRoute = { [weak self] in MainActor.assumeIsolated { self?.applySettings() } }
    }

    /// Once a frame: reads the simulation and passes on what the hands should feel. `at` is the screen's own time in seconds: the instruments move by it.
    func frame(at: Double = CACurrentMediaTime()) {
        let was = now; mf_state(core, at, &now, Int32(MF_STATE)); frames += 1
        // With the engine off nothing on the instruments moves. A second later they are drawn only six times a second.
        quiet = page == .tour || now.indices.contains { now[$0] != was[$0] && $0 != Int(MF_FPS) && $0 != Int(MF_LOAD) } ? 0 : quiet + 1; if quiet < 60 || frames % 10 == 0 { beat += 1 }
        func set<V: Equatable>(_ k: ReferenceWritableKeyPath<Machine, V>, _ v: V) { if self[keyPath: k] != v { self[keyPath: k] = v } }
        let runs = self[MF_ON] > 0.5; if runs != on { on = runs; Trace.log("engine", runs ? "running" : "off") }
        set(\.rpm, Int((self[MF_RPM] / 10).rounded()) * 10); set(\.speed, Int(self[MF_SPEED].rounded())); set(\.over, flag(2) || self[MF_RPM] > self[MF_REDLINE] * 0.985); set(\.escLit, self[MF_ESC_LIT] > 0.5); set(\.lever, Int(self[MF_LEVER_NOW])); set(\.demo, self[MF_DEMO_NOW] > 0.5); set(\.mic, Int(self[MF_MIC_NOW])); set(\.tapeSeconds, Int(self[MF_RECORDING]))
        let d = Int(self[MF_DYNO]); if d != dynoRuns { dynoRuns = d; measured() }
        if frames % 6 == 0 { set(\.hint, text(MF_HINT)); set(\.note, text(MF_NOTE)); set(\.peak, Int(self[MF_PEAK].rounded())); set(\.numbers, sixNumbers()) }
        let feel = page != .tour, p = Int(self[MF_POPS]), fast = Int(self[MF_TOO_FAST]), g = Int(self[MF_GEAR]); if feel, pops >= 0, p > pops { buzz.pop(p - pops) }; pops = p
        if feel, tooFast >= 0, fast > tooFast { buzz.no(); say("Too fast for that gear") }; tooFast = fast
        if g != gear { if feel, g > 0, on { buzz.click(); Trace.log("gear", "\(gear) to \(g) at \(rpm) rpm") }; gear = g }
        if toast != nil, frames > toastAt + 140 { toast = nil }
        // Under the garage and the settings the engine isn't drawn, once they have faded in. That saves the battery.
        under = page == .garage || page == .settings ? under + 1 : 0; if (under > 20) != covered { covered.toggle(); mf_set(core, Int32(MF_COVERED), covered ? 1 : 0) }
        if feel || mf_show_pedal(Int32(tour)) == 1 { buzz.feel(self) }; if !feel { ripen() }
    }
    @ObservationIgnored private var under = 0
    @ObservationIgnored private var quiet = 0
    @ObservationIgnored private var covered = false
    func text<T: BinaryInteger>(_ what: T, _ v: Double = 0) -> String { String(cString: mf_text(core, Int32(what), v)) }
    private func measured() { power = text(MF_DYNO_POWER); loud = text(MF_DYNO_LOUD) }
    private func sixNumbers() -> [String] {
        let us = store.mph, b = Double(self[MF_BOOST]); func c(_ v: Double) -> String { commas(v) }
        return ["\(c(Double(self[MF_HP]))) hp", us ? "\(c(Double(self[MF_NM]) * 0.7376)) lb-ft" : "\(c(Double(self[MF_NM]))) Nm", car.turbo ? (us ? String(format: "%.1f psi", b * 14.5) : String(format: "%.2f bar", b)) : String(format: "%.2f bar", self[MF_MAP]),
                us ? "\(c(Double(self[MF_EGT]) * 1.8 + 32)) °F" : "\(c(Double(self[MF_EGT]))) °C", "\(Int((self[MF_THROTTLE] * 100).rounded()))%", "\(c(Double(self[MF_HZ]))) Hz"]
    }
    var numberNames: [String] { ["power", "torque", car.turbo ? "boost" : "manifold", "exhaust", "throttle", "firing"] }

    // MARK: the engine
    func choose(_ c: Car, start: Int32? = nil) {
        if stock { compare(false) }; before = nil; if c.id != car.id { car = c; build = store.build(c); store.last = c.id }
        page = .drive; pops = -1; mf_choose(core, Int32(c.index), build, start ?? (awake ? 1 : 0)); measured(); Trace.log("engine", "\(c.id), \(c.changes(build)) changes from stock")
    }
    func surprise() { if let c = garage.cars.filter({ $0.id != car.id }).randomElement() { buzz.thump(); choose(c) } }
    func favorite(_ c: Car) { if favorites.contains(c.id) { favorites.remove(c.id) } else { favorites.insert(c.id) }; store.favorites = favorites; buzz.click() }
    func ignition() { buzz.thump(); awake = true; mf_ignition(core) }
    /// In the demo and at the roadside the car drives and shifts, whatever the lever says. Touching the lever takes over.
    var byItself: Bool { demo || mic == 3 }
    func setLever(_ v: Int) { guard v != lever || byItself else { return }; buzz.click(); mf_set(core, Int32(MF_LEVER), Double(v)); lever = v }
    func shift(_ d: Int32) { buzz.click(); mf_shift(core, d) }
    /// ESC eases the throttle so that the tires don't spin. It is on until you want them to.
    func setEsc(_ v: Bool) { buzz.click(); setting { $0.traction = v }; say(v ? "ESC on: the tires keep their grip" : "ESC off: flat out, the tires can spin") }
    /// How far down a foot is: the gas is 0, the brake 1.
    func press(_ foot: Int, _ v: Double) { if v > 0, feet[foot] == 0 { buzz.tick() }; feet[foot] = v; let any = feet[0] > 0 || feet[1] > 0; if buzz.touching != any { buzz.touching = any }; mf_pedals(core, feet[0], feet[1]) }
    func lift() { press(0, 0); press(1, 0) }
    func setDemo(_ v: Bool) { buzz.click(); awake = true; mf_set(core, Int32(MF_DEMO), v ? 1 : 0) }

    // MARK: what you see and hear
    func open(_ p: Panel) {
        if stock { compare(false) }; before = nil; let was = panel; panel = panel == p ? .none : p; buzz.click()
        if panel == .build { mf_view(core, 1); mf_dyno(core); measured() } else if was == .build { mf_view(core, Int32(view)); mf_set(core, Int32(MF_POINT), 0) }      // only Build has a view of its own. Slow and Listen leave the engine as you turned it
        if was == .slow, panel != .slow, pace != 1 { setPace(1) }
        if panel == .slow, pace == 1 { setPace(self[MF_RPM] > 2500 ? 0.02 : 0.1) }      // one tap slows it: to a tenth, and at high revs, where that is still a blur, to a fiftieth
    }
    func turnView() { view = (view + 1) % 3; mf_view(core, Int32(view)); buzz.click() }
    func setMic(_ v: Int) { mic = v; mf_set(core, Int32(MF_MIC), Double(v)); buzz.click(); Trace.log("sound", "listening from \(Machine.mics[v].name)") }
    func setTunnel(_ v: Bool) { tunnel = v; mf_set(core, Int32(MF_TUNNEL), v ? 1 : 0); buzz.click() }
    func setPace(_ v: Double) { let at = Machine.detents.first { abs(log(v / $0)) < 0.09 } ?? v; if at != pace, Machine.detents.contains(at) { buzz.click() }; pace = at; mf_set(core, Int32(MF_PACE), at) }
    func point(_ bits: Int) { mf_set(core, Int32(MF_POINT), Double(bits)) }
    func look(_ v: Int32) { mf_view(core, v) }

    // MARK: the build
    func change(_ id: Int, _ v: Double) { guard build[id] != v else { return }; var b = build; b[id] = v; apply(b) }
    func fit(_ k: Kit) { buzz.click(); apply(k.onto(build)) }
    func reset() { buzz.click(); let was = build; apply(car.stock); before = was }
    func unreset() { guard let b = before else { return }; buzz.click(); apply(b) }
    private func apply(_ b: [Double]) { before = nil; build = b; mf_build(core, b); store.keep(car, b) }
    /// After a change has settled: measure it, and write it down.
    func settled() { mf_dyno(core); Trace.log("build", "\(car.id): \(buildText)") }
    var buildText: String { let t = (20...59).filter { abs(build[$0] - car.stock[$0]) > 1e-6 }.map { String(format: "%d=%.3g", $0, build[$0]) }.joined(separator: ", "); return t.isEmpty ? "stock" : t }
    func compare(_ v: Bool) { guard stock != v else { return }; stock = v; buzz.click(); mf_compare(core, v ? 1 : 0) }

    // MARK: recording
    /// Starts a recording, or ends it and returns the file to share.
    func record() -> URL? {
        if !recording {
            kept = nil
            try? FileManager.default.removeItem(at: tapes); try? FileManager.default.createDirectory(at: tapes, withIntermediateDirectories: true)      // the last one has been shared or not wanted
            let f = DateFormatter(); f.locale = Locale(identifier: "en_US_POSIX"); f.dateFormat = "yyyyMMdd-HHmmss"; let u = tapes.appendingPathComponent("manifold-\(car.id)-\(f.string(from: Date())).wav")
            if mf_record(core, u.path) != 0 { tape = u; recording = true; buzz.thump() } else { say("There is no room to record") }; return nil
        }
        recording = false; buzz.thump(); let s = mf_record_stop(core); Trace.log("record", String(format: "%.1f s", s)); if s > 0.3 { return tape }; say("That was too short to keep"); return nil
    }

    /// Hands over the recording that ended when you left, once.
    func collect() -> URL? { defer { kept = nil }; return kept }

    // MARK: quiz
    func ear<T: BinaryInteger>(_ q: T) -> Int { Int(quiz[Int(q)]) }
    /// 0 nothing yet, 1 asking, 2 answered, 3 finished.
    var asked: Int { ear(MQ_PHASE) }; var quizMode: Int { quizMode_ }
    @ObservationIgnored private var day = ""      // whose five they are, also when midnight comes before the last answer
    func today() -> String { let f = DateFormatter(); f.locale = Locale(identifier: "en_US_POSIX"); f.dateFormat = "yyyy-MM-dd"; return f.string(from: Date()) }
    private func heard() { var q = [Int32](repeating: 0, count: Int(MQ_STATE)); mf_quiz(core, &q); quiz = q }
    func openQuiz() { if panel != .none { open(panel) }; if pace != 1 { setPace(1) }; page = .quiz; buzz.click() }
    /// Two fingers can press Close and a round in one go: once the quiz is closed, none starts.
    func quizBegin(_ mode: Int) { guard page == .quiz else { return }; awake = true; quizMode_ = mode; best = false; day = today(); mf_quiz_begin(core, Int32(mode), day); heard(); buzz.thump() }
    func quizAnswer(_ e: Int) { mf_quiz_answer(core, Int32(e)); heard(); if ear(MQ_PICKED) == ear(MQ_ANSWER) { buzz.yes() } else { buzz.no() } }
    func quizHint() { mf_quiz_hint(core); heard(); buzz.click() }
    func quizReplay() { mf_quiz_replay(core); buzz.click() }
    func quizRev(_ v: Double) { buzz.touching = v > 0; if asked == 2 { mf_pedals(core, v, 0) } else { mf_quiz_rev(core, v > 0 ? 1 : 0) } }
    func quizNext() {
        mf_quiz_next(core); heard(); buzz.click(); guard asked == 3 else { return }
        best = store.score(quizMode, quizMode == 3 ? ear(MQ_RIGHT) : ear(MQ_SCORE)); if quizMode == 0 { store.daily = (day, text(MF_QUIZ_MARKS)) }; Trace.log("quiz", "finished, \(ear(MQ_RIGHT)) of \(ear(MQ_SIZE))")
    }
    /// Back to the quiz's first page, or out of it.
    func quizLeave(_ all: Bool) { if asked != 0 { mf_quiz_end(core, Int32(car.index), build); heard() }; if all { page = .drive }; pops = -1 }

    // MARK: the walk through the simulation, core/show.hpp
    private(set) var tour = 0
    /// How many pages, the one you can leave from, and the first about turbos and superchargers.
    static let pages = Int(MF_PAGES), live = Int(MF_LIVE), boost = Int(MF_FORCED), chapters = Int(MF_CHAPTERS)
    /// The page whose Back leads out again, and the one you left the last time, 0 for none.
    @ObservationIgnored private var first = 0
    private(set) var left = 0
    /// `at`: the page to open, as from Settings. Without it the walk begins at its beginning, and offers to go on where you left it.
    func openTour(_ at: Int = 0) {
        if panel != .none { open(panel) }; if pace != 1 { setPace(1) }; if stock { compare(false) }; if recording { kept = record() }
        first = at; left = at == 0 && (2..<Machine.pages).contains(store.tourAt) ? store.tourAt : 0; if at > 0 { awake = true }; page = .tour; fingers = false; begin(at); Trace.log("tour", "opened")
    }
    private func begin(_ at: Int) { flipped = false; still = false; word = -1; ripe = 0; slide = -1; tour = at; mf_show(core, Int32(at)); shownAt = Int(mf_show_engine(Int32(at))); canFlip = mf_show_switch(core, -1) == 1 }
    /// Whoever goes past the first page has heard the engine, and finds it running afterward.
    func turn(to: Int) { guard page == .tour, (0..<Machine.pages).contains(to) else { return }; lift(); if to > 0 { awake = true }; if to < first { first = 0 }; begin(to); buzz.click() }
    func chapter(_ c: Int) { turn(to: Int(mf_show_first(Int32(c)))) }
    /// The engine the open page is about, the ones it can be about, and somebody's choice, which counts for this chapter and those like it.
    private var shownAt = 0
    var shown: Car { garage.cars[shownAt] }
    var offered: [Car] { garage.cars.filter { mf_show_offers(Int32($0.index), Int32(tour)) == 1 } }
    func pick(_ c: Car) { guard page == .tour, c.index != shown.index else { return }; lift(); mf_show_pick(core, Int32(c.index)); begin(tour); buzz.click() }
    func onward() { if tour < Machine.pages - 1 { turn(to: tour + 1) } else { leaveTour(at: 0) } }
    func backward() { if word >= 0 { word = -1 } else if tour == first { leaveTour() } else { turn(to: tour - 1) } }
    /// The switch of the open page: the muffler off, the turbo with or without the engine, the blow-off valve gone. And back.
    private(set) var canFlip = false
    private(set) var flipped = false
    func flip(_ on: Bool) { _ = mf_show_switch(core, on ? 1 : 0); flipped = on; buzz.click() }
    /// Sound and picture stand still together, on the pages that can.
    private(set) var still = false
    func setStill(_ on: Bool) { guard mf_show_pauses(Int32(tour)) == 1 else { return }; still = on; mf_show_pause(core, on ? 1 : 0); buzz.click() }
    /// Where a finger has the slider of the page, below 0 while it still goes by itself.
    private(set) var slide = -1.0
    func setSlide(_ at: Double) { slide = at; mf_show_slide(core, at) }
    /// The term whose explanation stands in the place of the text, -1 for none.
    var word = -1
    func open(word k: Int) { word = k; buzz.click() }
    /// Pages turn by themselves, but not for those who asked for less motion or use a screen reader, and not under a finger.
    var reader = false
    @ObservationIgnored var fingers = false
    @ObservationIgnored private var ripe = 0
    var turns: Bool { !reader && !store.calm && mf_show_pauses(Int32(tour)) == 1 }
    private func ripen() { if turns, !still, !fingers, word < 0, self[MF_SHOW_OVER] >= 1 { ripe += 1; if ripe > 24 { turn(to: tour + 1) } } }
    /// Keeps the page to go on with. The title and the first sound are no place to come back to, and after the last page there is none.
    func leaveTour(at: Int? = nil) { let keep = at ?? tour; lift(); store.toured = true; if keep > 1 || (keep == 0 && tour > 0) { store.tourAt = keep }; mf_show(core, awake ? -2 : -1); page = .drive; word = -1; still = false; pops = -1; buzz.click() }

    // MARK: settings
    func setting(_ change: (Store) -> Void) { change(store); applySettings(); settings += 1 }
    private func applySettings() {
        func s<T: BinaryInteger>(_ k: T, _ v: Double) { mf_set(core, Int32(k), v) }
        s(MF_VOLUME, store.volume); s(MF_MPH, store.mph ? 1 : 0); s(MF_CALM, store.calm ? 1 : 0); s(MF_SLOWED, store.slowed ? 1 : 0); s(MF_DETAIL, Double(store.detail)); s(MF_TRACTION, store.traction ? 1 : 0); s(MF_SMALL, store.fuller && speaker.own ? 1 : 0); if !store.tilt { mf_tilt(core, 0, 0) }; if buzz.on != store.haptics { buzz.on = store.haptics }
    }
    func forgetBuilds() { before = nil; store.stockAll(garage.cars); build = car.stock; mf_build(core, build); settings += 1 }
    func say(_ t: String) { toast = t; toastAt = frames; UIAccessibility.post(notification: .announcement, argument: t) }

    // MARK: coming and going
    @ObservationIgnored private var visible = false
    func appear() { guard !visible else { return }; visible = true; Trace.log("app", "shown"); if !paused { speaker.start() } }
    func vanish() { guard visible else { return }; visible = false; Trace.log("app", "hidden"); lift(); if recording { kept = record() }; speaker.stop(); Trace.flush() }
    /// `passing`: another app only wants the sound for a moment. Headphones that come out meanwhile are the reason that counts, or the engine would go on aloud.
    func pause(_ why: String, _ passing: Bool = false) {
        guard visible else { return }; borrowed = passing && (borrowed || !paused); guard !paused else { return }
        Trace.log("sound", "paused: \(why)"); paused = true; lift(); speaker.stop()
    }
    /// The other app is done with the sound.
    func returned() { if borrowed { resume() } }
    func resume() { guard paused else { return }; paused = false; borrowed = false; if visible { speaker.start() } }

    static let mics: [(name: String, text: String)] = [("Outside", "Behind the car, where the exhaust is."), ("Engine bay", "Hood up: valves, gears, belts and the intake."), ("Cabin", "From the driver's seat, through glass and carpet."), ("Roadside", "Beside the road. The car goes past by itself, and the pitch falls as it does.")]
    static let detents = [1.0, 0.5, 0.1, 0.02, 0.005, 0.001]
}
