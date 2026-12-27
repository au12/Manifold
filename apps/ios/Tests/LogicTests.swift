import Metal
import SwiftUI
import XCTest
@testable import Manifold

/// The same checks as Android's LogicTest.kt, in the simulator, with the real simulation.
@MainActor final class LogicTests: XCTestCase {
    private func garage() throws -> Garage { try Garage(Data(contentsOf: Bundle.main.url(forResource: "phone", withExtension: "json")!)) }
    private func machine() throws -> Machine { let d = UserDefaults(suiteName: "t")!; d.removePersistentDomain(forName: "t"); return Machine(garage: try garage(), store: Store(d), tapes: FileManager.default.temporaryDirectory.appendingPathComponent("t")) }
    private func run(_ m: Machine, _ seconds: Double) { var a = [Float](repeating: 0, count: 4800); for _ in 0..<Int(seconds * 20) { mf_audio(m.core, &a, 2400); mf_tick(m.core, 0.05); m.frame() } }
    /// The same with the page of the walk drawn, in real time: that is what moves the walk on, and what a foot on the gas goes through.
    private func watch(_ m: Machine, _ seconds: Double) { for _ in 0..<Int(seconds * 20) { Thread.sleep(forTimeInterval: 0.05); run(m, 0.05); var v: UnsafePointer<Float>?; _ = mf_ink(m.core, Int32(MF_SHOW), 360, 420, &v) } }

    func testTheGarageIsTheSimulationsOwn() throws {
        let m = try machine(); XCTAssertEqual(Int(mf_count()), m.garage.cars.count)
        for c in m.garage.cars { var b = [Double](repeating: 0, count: Int(MF_BUILD)); mf_stock(m.core, Int32(c.index), &b); for i in 20...59 { XCTAssertEqual(b[i], c.stock[i], accuracy: abs(c.stock[i]) * 1e-4 + 1e-9, "\(c.id) \(i)") } }
        XCTAssertGreaterThan(m.garage.find("v8").count, 5); XCTAssertEqual(m.garage.find("volkswagen cc").first?.id, "vw-cc"); XCTAssertTrue(m.garage.find("no such thing").isEmpty)
    }
    func testItStartsRevsDrivesAndStops() throws {
        let m = try machine(); run(m, 0.3); XCTAssertFalse(m.on); m.ignition(); run(m, 2.5); XCTAssertTrue(m.on); XCTAssertTrue((500...1600).contains(m.rpm), "\(m.rpm)")
        m.press(0, 1); run(m, 1); XCTAssertGreaterThan(m.rpm, 3000); m.lift(); run(m, 0.5); m.setLever(1); m.press(0, 0.8); run(m, 5); XCTAssertGreaterThan(m.speed, 15); XCTAssertGreaterThan(m.gear, 0); m.lift(); m.ignition(); run(m, 1); XCTAssertFalse(m.on)
    }
    func testTheWalkThroughTheSimulation() throws {
        let m = try machine(); m.openTour(); run(m, 1); XCTAssertEqual(m.page, .tour); m.leaveTour(); run(m, 0.5); XCTAssertTrue(m.store.toured); XCTAssertFalse(m.on, "skipped, it stays off")
        m.openTour(); for i in 1..<Machine.pages { m.turn(to: i); var v: UnsafePointer<Float>?; for _ in 0..<20 { run(m, 0.05); XCTAssertGreaterThan(mf_ink(m.core, Int32(MF_SHOW), 360, 420, &v), 20) }; XCTAssertFalse(m.text(MF_SHOW_HEAD, Double(i)).isEmpty) }
        let car = { (id: String) in try XCTUnwrap(m.offered.first { $0.id == id }) }; XCTAssertEqual(m.shown.id, "mini-r53"); XCTAssertFalse(m.offered.contains { $0.id == "golf-gti" }); try m.pick(car("hellcat")); run(m, 0.5); XCTAssertEqual(m.shown.id, "hellcat"); XCTAssertEqual(m.tour, Machine.pages - 1)
        m.turn(to: 2); XCTAssertEqual(m.shown.id, "golf-gti"); XCTAssertFalse(m.offered.contains { ["rx7-fd", "fart"].contains($0.id) }); try m.pick(car("ktm-200")); run(m, 0.5); XCTAssertEqual(m.shown.id, "ktm-200"); m.turn(to: Machine.boost); XCTAssertEqual(m.shown.id, "golf-gti"); m.turn(to: Machine.pages - 1); XCTAssertEqual(m.shown.id, "hellcat")
        XCTAssertTrue(m.canFlip); m.flip(true); run(m, 0.5); XCTAssertTrue(m.flipped); m.chapter(1); XCTAssertEqual(m.tour, 2); m.setStill(true); XCTAssertTrue(m.still); m.open(word: 0); m.backward(); XCTAssertEqual(m.word, -1); XCTAssertEqual(m.tour, 2); m.onward(); XCTAssertFalse(m.still)
        m.leaveTour(); XCTAssertEqual(m.store.tourAt, 3); m.openTour(); XCTAssertEqual(m.left, 3); m.openTour(Machine.boost); m.setSlide(1); for _ in 0..<20 { var v: UnsafePointer<Float>?; run(m, 0.05); _ = mf_ink(m.core, Int32(MF_SHOW), 360, 420, &v) }; XCTAssertEqual(m[MF_SHOW_SLID], 1, accuracy: 0.01); m.backward(); XCTAssertEqual(m.page, .drive, "opened from Settings, Back leads out again"); m.openTour(); m.turn(to: Machine.live); XCTAssertFalse(m.flipped); watch(m, 0.5)
        m.press(0, 1); watch(m, 2); XCTAssertGreaterThan(m.rpm, 3500); XCTAssertTrue(m.canFlip); m.flip(true); watch(m, 0.5); XCTAssertTrue(m.flipped); XCTAssertGreaterThan(m.rpm, 3500); m.leaveTour(); run(m, 1.5); XCTAssertTrue(m.on); XCTAssertLessThan(m.rpm, 2000); XCTAssertEqual(m.page, .drive)
    }
    /// It is on from the start, and the light on its button shows when it steps in.
    func testEscKeepsTheTiresFromSpinning() throws {
        let m = try machine(), strong = try XCTUnwrap(m.garage["hellcat"]); XCTAssertTrue(m.store.traction)
        for esc in [true, false] {
            if !esc { m.setEsc(false) }; m.choose(strong, start: 2); run(m, 1); m.setLever(1); m.press(0, 1); var slip: Float = 0, lit = false
            for _ in 0..<40 { run(m, 0.05); slip = max(slip, m[MF_SLIP]); lit = lit || m.escLit }; m.lift(); m.setLever(0)
            XCTAssertEqual(m.store.traction, esc); XCTAssertEqual(lit, esc); if esc { XCTAssertLessThan(slip, 0.2) } else { XCTAssertGreaterThan(slip, 0.4) }
        }
    }
    func testABuildIsKeptOnlyAsFarAsItDiffers() throws {
        let m = try machine(), c = m.garage["vw-cc"]!, k = c.presets.first { $0.name == "Straight pipe" }!; XCTAssertTrue(c.modded); m.choose(c); XCTAssertEqual(m.build, c.own); XCTAssertEqual(m.store.builds(m.garage.cars), ["vw-cc"]); m.reset(); m.fit(k); XCTAssertTrue(k.fits(m.build)); XCTAssertEqual(k.set.filter { $0.v != c.stock[$0.id] }.count, c.changes(m.store.build(c))); XCTAssertEqual(m.store.builds(m.garage.cars), ["vw-cc"]); m.reset(); XCTAssertTrue(m.store.builds(m.garage.cars).isEmpty)
        XCTAssertNotNil(m.before); m.unreset(); XCTAssertTrue(k.fits(m.build)); XCTAssertEqual(m.store.builds(m.garage.cars), ["vw-cc"]); XCTAssertNil(m.before); m.reset(); m.open(.build); XCTAssertNil(m.before, "only while Build is open")
    }
    func testARoundOfTheQuizCanBePlayedToTheEnd() throws {
        let m = try machine(); m.quizBegin(0); XCTAssertEqual(m.asked, 0, "no round behind another screen"); m.openQuiz(); m.quizBegin(0); XCTAssertEqual(m.asked, 1); for _ in 0..<5 { m.quizAnswer(m.ear(MQ_ANSWER)); XCTAssertEqual(m.asked, 2); m.quizNext() }
        XCTAssertEqual(m.asked, 3); XCTAssertEqual(m.ear(MQ_RIGHT), 5); XCTAssertEqual(m.store.daily?.marks, "yyyyy"); XCTAssertEqual(tally("yhnny"), "2 right, 1 with a hint, 2 wrong"); XCTAssertTrue(m.text(MF_QUIZ_SHARE).contains("🟩")); m.quizLeave(true); XCTAssertEqual(m.asked, 0)
    }
    /// After a call it goes on by itself. After headphones came out it waits for you, also when that was during the call.
    func testItGoesOnByItselfOnlyAfterACall() throws {
        let m = try machine(); m.pause("a call", true); XCTAssertFalse(m.paused, "not on the screen, so there is nothing to pause"); m.appear()
        m.pause("a call", true); XCTAssertTrue(m.paused); m.pause("headphones out"); m.returned(); XCTAssertTrue(m.paused)
        m.pause("a call", true); m.returned(); XCTAssertTrue(m.paused, "a second call doesn't put the headphones back in"); m.resume(); XCTAssertFalse(m.paused); m.pause("a call", true); m.returned(); XCTAssertFalse(m.paused); m.vanish()
    }
    func testARecordingIsARealFile() throws { let m = try machine(); m.choose(m.garage.cars[0], start: 2); XCTAssertNil(m.record()); run(m, 1); let u = try XCTUnwrap(m.record()), d = try Data(contentsOf: u); XCTAssertGreaterThan(d.count, 48000 * 4 * 8 / 10); XCTAssertEqual(String(decoding: d.prefix(4), as: UTF8.self), "RIFF") }

    func testARecordingYouWalkAwayFromIsKept() throws {
        let m = try machine(); m.choose(m.garage.cars[0], start: 2); XCTAssertNil(m.record()); run(m, 1); m.openTour(); XCTAssertFalse(m.recording); m.leaveTour()
        let u = try XCTUnwrap(m.collect()); XCTAssertGreaterThan(try Data(contentsOf: u).count, 48000 * 4 * 8 / 10); XCTAssertNil(m.collect(), "offered once")
    }

    private func first(_ f: Report.Facts) -> String { Report.summary(Report.check(f), [], crash: nil, troubles: [], newest: []).components(separatedBy: "\n")[2] }
    /// Reduce Motion makes the picture calm until you say otherwise, and nothing else changes that.
    func testThePhonesReduceMotionCountsUntilYouChoose() throws {
        let m = try machine(); XCTAssertFalse(m.store.calm); m.setting { $0.still = true }; m.setting { $0.volume = 0.5 }; XCTAssertTrue(m.store.calm)
        m.setting { $0.calm = false }; XCTAssertFalse(m.store.calm); m.setting { $0.still = false }; m.setting { $0.calm = true }; XCTAssertTrue(m.store.calm)
    }
    func testTheReportNamesTheCause() {
        XCTAssertEqual(first(.init()), "Everything checked is working."); XCTAssertTrue(first(.init(speaker: .silent)).hasPrefix("Sound: This device gave the app no loudspeaker")); XCTAssertTrue(first(.init(moving: false)).contains("stopped")); XCTAssertTrue(first(.init(volume: 0)).contains("all the way down")); XCTAssertTrue(first(.init(media: 0)).contains("volume is off"))
        XCTAssertTrue(first(.init(load: 0.95)).contains("too much")); XCTAssertTrue(first(.init(pictureTrouble: "no such function")).hasPrefix("Picture: The graphics chip refused")); XCTAssertTrue(first(.init(free: 1000)).contains("nearly full"))
        let t = Report.summary(Report.check(.init()), [], crash: "NSRangeException: index 9", troubles: [], newest: []); XCTAssertTrue(t.contains("The app crashed") && t.contains("index 9"))
    }
    func testAReportIsOneFile() async throws { let made = await Report.write(try machine()), u = try XCTUnwrap(made); XCTAssertEqual(u.pathExtension, "zip"); XCTAssertEqual(try Data(contentsOf: u).prefix(2), Data("PK".utf8)) }
    func testNothingPersonalReachesTheRecord() {
        for (raw, gone) in [("mail to some.one+x@example.org now", "example"), ("host 192.168.4.20 refused", "192.168"), ("at AA:BB:CC:01:02:03 lost", "AA:BB"), ("open https://home.example.net/x?y=1", "home.example"), ("password: hunter22", "hunter22"), ("serial=R5CT10ABC", "R5CT10"), ("open /var/mobile/Containers/Data/x.wav", "Containers")] { XCTAssertFalse(Trace.clean(raw).contains(gone), raw) }
        XCTAssertEqual(Trace.clean("gear 2 to 3 at 6200 rpm"), "gear 2 to 3 at 6200 rpm")
    }
    /// Every screen, at the size of a phone and of a tablet, in the time a slow Mac needs. A layout that never settles
    /// is slow every time; a rented Mac that stops for a moment isn't, so a slow screen gets two more tries.
    /// With SCREENS set to a folder a picture of each is kept there. The engine isn't on them, it has a test of its own.
    func testEveryScreenOpens() throws {
        let scene = try XCTUnwrap(UIApplication.shared.connectedScenes.compactMap { $0 as? UIWindowScene }.first), nowhere: ([Any]) -> Void = { _ in }, two = UIGraphicsImageRendererFormat(); two.scale = 2
        for size in [CGSize(width: 375, height: 667), CGSize(width: 402, height: 874), CGSize(width: 874, height: 402), CGSize(width: 820, height: 1180)] { let m = try machine(); for name in ["start", "drive", "manual", "listen", "slow", "build", "garage", "quiz", "result", "settings", "tour", "fire", "live"] {
            if name == "settings" { m.quizLeave(true) }; let ear = ["quiz", "result"].contains(name); m.page = name == "garage" ? .garage : ear ? .quiz : name == "settings" ? .settings : ["tour", "fire", "live"].contains(name) ? .tour : .drive; var best = Double.infinity
            if name == "drive" { m.ignition(); run(m, 2); m.press(0, 0.7); run(m, 1) } else if name == "manual" { m.setLever(2); run(m, 1) } else if name == "listen" || name == "slow" { m.open(name == "slow" ? .slow : .listen); run(m, 0.5) } else if name == "build" { m.lift(); m.open(.build); run(m, 0.5) } else if name == "garage" { m.open(.build) } else if name == "result" { m.quizBegin(0); for i in 0..<5 { m.quizAnswer(i == 3 ? (m.ear(MQ_ANSWER) + 1) % m.garage.cars.count : m.ear(MQ_ANSWER)); m.quizNext() } } else if name == "tour" { m.openTour(); run(m, 1) } else if name == "fire" { m.turn(to: 4); run(m, 2) } else if name == "live" { m.turn(to: Machine.live); run(m, 1) }
            for _ in 0..<3 where best >= 15 {
                let w = UIWindow(windowScene: scene), from = Date(); w.frame = CGRect(origin: .zero, size: size)
                switch m.page { case .drive: w.rootViewController = UIHostingController(rootView: DriveScreen(m: m, stage: Stage(), share: nowhere)); case .garage: w.rootViewController = UIHostingController(rootView: GarageScreen(m: m)); case .quiz: w.rootViewController = UIHostingController(rootView: QuizScreen(m: m, stage: Stage(), share: nowhere)); case .settings: w.rootViewController = UIHostingController(rootView: SettingsScreen(m: m, share: nowhere)); case .tour: w.rootViewController = UIHostingController(rootView: TourScreen(m: m, stage: Stage())) }
                w.rootViewController?.view.backgroundColor = UIColor(named: "Floor"); w.isHidden = false; w.layoutIfNeeded(); let laid = Date().timeIntervalSince(from); RunLoop.main.run(until: Date(timeIntervalSinceNow: 0.3)); w.layoutIfNeeded(); let all = Date().timeIntervalSince(from); best = min(best, all)
                if let to = ProcessInfo.processInfo.environment["SCREENS"] { try UIGraphicsImageRenderer(bounds: w.bounds, format: two).pngData { _ in w.drawHierarchy(in: w.bounds, afterScreenUpdates: true) }.write(to: URL(fileURLWithPath: to).appendingPathComponent("\(Int(size.width))x\(Int(size.height))-\(name).png")) }
                w.isHidden = true; w.rootViewController = nil; print("SCREEN \(name) \(Int(size.width))x\(Int(size.height)): laid out in \(String(format: "%.2f", laid)) s, settled in \(String(format: "%.2f", all)) s")
            }
            XCTAssertLessThan(best, 15, name)
        } }
    }
    /// The controls and the Build panel slide in, and the engine makes room for them. It goes straight to its new place, without
    /// growing or shrinking too far on the way, also when the panel is shut before it has arrived.
    func testTheEngineGoesStraightToItsPlace() throws {
        let scene = try XCTUnwrap(UIApplication.shared.connectedScenes.compactMap { $0 as? UIWindowScene }.first)
        for size in [CGSize(width: 402, height: 874), CGSize(width: 874, height: 402), CGSize(width: 1194, height: 834)] {
            let m = try machine(), stage = Stage(), w = UIWindow(windowScene: scene), shape = "\(Int(size.width))x\(Int(size.height))"; w.frame = CGRect(origin: .zero, size: size)
            w.rootViewController = UIHostingController(rootView: DriveScreen(m: m, stage: stage, share: { _ in }).coordinateSpace(.named("whole"))); w.isHidden = false; w.layoutIfNeeded(); RunLoop.main.run(until: Date(timeIntervalSinceNow: 1))
            func room() -> CGPoint { CGPoint(x: stage.right > 0 ? stage.right : size.width, y: stage.bottom > 0 ? stage.bottom : size.height) }
            func watch(_ name: String, for wait: Double = 1.5, _ change: () -> Void) -> [CGPoint] {
                var at = [room()]; change(); let end = Date(timeIntervalSinceNow: wait); while Date() < end { RunLoop.main.run(until: Date(timeIntervalSinceNow: 0.01)); if room() != at.last! { at.append(room()) } }
                print("SCREEN room \(shape) \(name): \(at.map { "\(Int($0.x)),\(Int($0.y))" }.joined(separator: " "))"); return at
            }
            for (name, change) in [("start", { m.ignition() }), ("build", { m.open(.build) }), ("done", { m.open(.build) })] {
                let at = watch(name, change), a = at.first!, b = at.last!, across = min(a.x, b.x) - 2...max(a.x, b.x) + 2, down = min(a.y, b.y) - 2...max(a.y, b.y) + 2
                XCTAssertTrue(at.allSatisfy { across.contains($0.x) && down.contains($0.y) }, "\(shape) \(name): \(at)")
            }
            let before = room(); _ = watch("build again", for: 0.12) { m.open(.build) }; let after = watch("shut at once") { m.open(.build) }.last!
            XCTAssertEqual(after.y, before.y, accuracy: 1, shape); XCTAssertEqual(after.x, before.x, accuracy: 1, shape)
            // What opens above the tools leaves room for the engine too, and doesn't lie over it.
            _ = watch("listen") { m.open(.listen) }; let place = stage.room(m, size, EdgeInsets()); print("SCREEN room \(shape): the engine gets \(place.map { Int($0) })")
            XCTAssertGreaterThan(place[5], 110, shape); XCTAssertLessThanOrEqual(place[3] + place[5], stage.bottom + 1, shape)
            w.isHidden = true; w.rootViewController = nil
        }
    }
    /// While the phone turns, the picture covers the screen both ways round and is never stretched to fit it.
    func testThePictureKeepsItsShapeWhileThePhoneTurns() throws {
        let m = try machine(), v = Screen.EngineView(nil, m.core), metal = try XCTUnwrap(v.layer as? CAMetalLayer), scene = try XCTUnwrap(UIApplication.shared.connectedScenes.compactMap { $0 as? UIWindowScene }.first), w = UIWindow(windowScene: scene); w.addSubview(v)
        func lay(_ w: Double, _ h: Double) -> CGSize { v.frame = CGRect(x: 0, y: 0, width: w, height: h); v.layoutIfNeeded(); let k = metal.contentsScale; return CGSize(width: metal.drawableSize.width / k, height: metal.drawableSize.height / k) }
        XCTAssertEqual(metal.contentsGravity, .center); XCTAssertEqual(lay(402, 874), CGSize(width: 402, height: 874)); XCTAssertEqual(lay(874, 402), CGSize(width: 874, height: 874)); XCTAssertEqual(lay(874, 402), CGSize(width: 874, height: 874))
        RunLoop.main.run(until: Date(timeIntervalSinceNow: 1)); XCTAssertEqual(lay(874, 402), CGSize(width: 874, height: 402)); v.end(); v.removeFromSuperview(); RunLoop.main.run(until: Date(timeIntervalSinceNow: 0.5)); withExtendedLifetime(m) {}        // its thread has let go of the simulation by then
    }
    /// The engine as Metal draws it: whole, its exhaust, taken apart, and a flame close up. The shaders are a translation by hand and the phone
    /// itself compiles them, so nothing else says whether they work. With SCREENS set to a folder the pictures are kept there.
    func testTheEngineIsDrawn() throws {
        let m = try machine(); guard let p = MFPicture(app: m.core) else { throw XCTSkip("This Mac has no Metal.") }
        let late = Date(timeIntervalSinceNow: 120); while !p.drawing, p.trouble.isEmpty, Date() < late { RunLoop.main.run(until: Date(timeIntervalSinceNow: 0.05)) }
        XCTAssertEqual(p.trouble, ""); XCTAssertTrue(p.drawing, "the shaders were never ready")
        let w = 768, h = 1280, sheet = Sheet(); sheet.device = p.device; sheet.pixelFormat = .bgra8Unorm; sheet.framebufferOnly = false; sheet.contentsScale = 2; sheet.drawableSize = CGSize(width: w, height: h)
        let c = try XCTUnwrap(m.garage["vw-cc"]); mf_set(m.core, Int32(MF_DETAIL), 1); m.choose(c, start: 2); m.fit(try XCTUnwrap(c.presets.first { $0.name == "Race" })); mf_layout(m.core, Double(w) / 2, Double(h) / 2, 2, 0, 0, Double(w) / 2, Double(h) / 2); m.press(0, 1)
        for (view, name) in ["engine", "exhaust", "apart"].enumerated() {
            m.look(Int32(view)); run(m, 2.5); let from = Date(); p.draw(in: sheet, at: CACurrentMediaTime(), for: 1 / 60); p.finish(); let took = Date().timeIntervalSince(from), px = try pixels(try XCTUnwrap(sheet.last, name).texture)
            // Above the rev counter there is nothing but the engine: how much of that isn't the floor, and how much glows.
            var some = 0, hot = 0, all = 0
            for y in h * 12 / 100..<h * 42 / 100 { for x in w * 15 / 100..<w * 80 / 100 { let i = (y * w + x) * 4, b = Int(px[i]), g = Int(px[i + 1]), r = Int(px[i + 2]); all += 1; if abs(r - 15) > 12 || abs(g - 19) > 12 || abs(b - 21) > 12 { some += 1 }; if r > 200, b < 120 { hot += 1 } } }
            print("SCREEN metal \(name): \(some * 100 / all)% engine, \(hot * 100 / all)% red hot, drawn in \(String(format: "%.2f", took)) s by \(p.name)")
            if let to = ProcessInfo.processInfo.environment["SCREENS"] { try picture(px, w, h).write(to: URL(fileURLWithPath: to).appendingPathComponent("metal-\(name).png")) }
            XCTAssertGreaterThan(some * 100, all * 20, "\(name): the engine is missing"); XCTAssertGreaterThan(hot * 100, all, "\(name): nothing glows")
        }
        // In slow motion, close up: the thin blue front of a flame, which is in no picture at full speed. It has to idle again first: while the revs fall, its fuel is cut and nothing burns.
        // Not every cylinder that fires is in the picture, so all four have their turn.
        m.press(0, 0); m.look(0); run(m, 8); XCTAssertLessThan(m[MF_RPM], 1200, "it idles"); m.setPace(0.005); mf_drag(m.core, -150, 0); mf_pinch(m.core, 9); run(m, 2); var blue = -1, best = [UInt8](), seen = [Int]()
        for _ in 0..<4 {
            func early() -> Bool { (6...14).contains(Double(m[MF_DEG]).truncatingRemainder(dividingBy: 180)) }
            var n = 0; while early(), n < 400 { run(m, 0.05); n += 1 }; while !early(), n < 400 { run(m, 0.05); n += 1 }; XCTAssertLessThan(n, 400, "a cylinder fires, 200 times slower")
            p.draw(in: sheet, at: CACurrentMediaTime(), for: 1 / 60); p.finish(); let px = try pixels(try XCTUnwrap(sheet.last, "fire").texture); var here = 0
            for i in stride(from: 0, to: px.count, by: 4) { let b = Int(px[i]), g = Int(px[i + 1]), r = Int(px[i + 2]); if b > 150, g * 100 < b * 62, r * 100 < b * 50 { here += 1 } }
            seen.append(here); if here > blue { blue = here; best = px }
        }
        print("SCREEN metal fire: \(seen) pixels of blue flame, cylinder by cylinder"); if let to = ProcessInfo.processInfo.environment["SCREENS"] { try picture(best, w, h).write(to: URL(fileURLWithPath: to).appendingPathComponent("metal-fire.png")) }
        XCTAssertGreaterThan(blue, w * h / 500, "the flame has no blue front")
    }
    private func pixels(_ t: MTLTexture) throws -> [UInt8] {
        let row = t.width * 4, to = try XCTUnwrap(t.device.makeBuffer(length: row * t.height)), q = try XCTUnwrap(t.device.makeCommandQueue()), b = try XCTUnwrap(q.makeCommandBuffer()), e = try XCTUnwrap(b.makeBlitCommandEncoder())
        e.copy(from: t, sourceSlice: 0, sourceLevel: 0, sourceOrigin: MTLOrigin(x: 0, y: 0, z: 0), sourceSize: MTLSize(width: t.width, height: t.height, depth: 1), to: to, destinationOffset: 0, destinationBytesPerRow: row, destinationBytesPerImage: row * t.height)
        e.endEncoding(); b.commit(); b.waitUntilCompleted(); XCTAssertNil(b.error); return [UInt8](UnsafeRawBufferPointer(start: to.contents(), count: row * t.height))
    }
    private func picture(_ px: [UInt8], _ w: Int, _ h: Int) throws -> Data {
        let d = try XCTUnwrap(CGDataProvider(data: Data(px) as CFData)), how = CGBitmapInfo(rawValue: CGImageAlphaInfo.noneSkipFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)
        let i = try XCTUnwrap(CGImage(width: w, height: h, bitsPerComponent: 8, bitsPerPixel: 32, bytesPerRow: w * 4, space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: how, provider: d, decode: nil, shouldInterpolate: false, intent: .defaultIntent)); return try XCTUnwrap(UIImage(cgImage: i).pngData())
    }
    /// Settings speaks of a crash until you have looked, and of the next one again.
    func testACrashIsToldOnce() throws {
        let was = Crash.last; defer { if let was { Crash.keep(was) } else { Crash.forget() } }; let s = try machine().store
        Crash.keep("one, signal 11\nManifold +1"); XCTAssertEqual(Crash.name, "one, signal 11"); XCTAssertNotEqual(Crash.name, s.crashSeen); s.crashSeen = Crash.name; XCTAssertEqual(Crash.name, s.crashSeen); Crash.keep("two\nManifold +1"); XCTAssertNotEqual(Crash.name, s.crashSeen)
    }
    func testACrashIsReadable() { let t = Crash.frames(Data(#"{"callStacks":[{"threadAttributed":true,"callStackRootFrames":[{"binaryName":"libsystem","offsetIntoBinaryTextSegment":12,"subFrames":[{"binaryName":"Manifold","offsetIntoBinaryTextSegment":99999999}]}]}]}"#.utf8)); XCTAssertTrue(t.hasPrefix("libsystem +12\nManifold +99999999"), t) }
}

/// Something for the engine to be drawn on that remembers its last picture.
private final class Sheet: CAMetalLayer { var last: CAMetalDrawable?; override func nextDrawable() -> CAMetalDrawable? { last = super.nextDrawable(); return last } }
