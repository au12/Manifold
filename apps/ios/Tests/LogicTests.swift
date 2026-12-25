import SwiftUI
import XCTest
@testable import Manifold

/// The same checks as Android's LogicTest.kt, in the simulator, with the real simulation.
@MainActor final class LogicTests: XCTestCase {
    private func garage() throws -> Garage { try Garage(Data(contentsOf: Bundle.main.url(forResource: "phone", withExtension: "json")!)) }
    private func machine() throws -> Machine { let d = UserDefaults(suiteName: "t")!; d.removePersistentDomain(forName: "t"); return Machine(garage: try garage(), store: Store(d), tapes: FileManager.default.temporaryDirectory.appendingPathComponent("t")) }
    private func run(_ m: Machine, _ seconds: Double) { var a = [Float](repeating: 0, count: 4800); for _ in 0..<Int(seconds * 20) { mf_audio(m.core, &a, 2400); mf_tick(m.core, 0.05); m.frame() } }

    func testTheGarageIsTheSimulationsOwn() throws {
        let m = try machine(); XCTAssertEqual(Int(mf_count()), m.garage.cars.count)
        for c in m.garage.cars { var b = [Double](repeating: 0, count: Int(MF_BUILD)); mf_stock(m.core, Int32(c.index), &b); for i in 20...59 { XCTAssertEqual(b[i], c.stock[i], accuracy: abs(c.stock[i]) * 1e-4 + 1e-9, "\(c.id) \(i)") } }
        XCTAssertGreaterThan(m.garage.find("v8").count, 5); XCTAssertEqual(m.garage.find("volkswagen cc").first?.id, "vw-cc"); XCTAssertTrue(m.garage.find("no such thing").isEmpty)
    }
    func testItStartsRevsDrivesAndStops() throws {
        let m = try machine(); run(m, 0.3); XCTAssertFalse(m.on); m.ignition(); run(m, 2.5); XCTAssertTrue(m.on); XCTAssertTrue((500...1600).contains(m.rpm), "\(m.rpm)")
        m.press(0, 1); run(m, 1); XCTAssertGreaterThan(m.rpm, 3000); m.lift(); run(m, 0.5); m.setLever(1); m.press(0, 0.8); run(m, 5); XCTAssertGreaterThan(m.speed, 15); XCTAssertGreaterThan(m.gear, 0); m.lift(); m.ignition(); run(m, 1); XCTAssertFalse(m.on)
    }
    func testABuildIsKeptOnlyAsFarAsItDiffers() throws {
        let m = try machine(), c = m.garage["vw-cc"]!, k = c.presets.first { $0.name == "Straight pipe" }!; m.choose(c); m.fit(k); XCTAssertTrue(k.fits(m.build)); XCTAssertEqual(k.set.filter { $0.v != c.stock[$0.id] }.count, c.changes(m.store.build(c))); XCTAssertEqual(m.store.builds(), ["vw-cc"]); m.reset(); XCTAssertTrue(m.store.builds().isEmpty)
    }
    func testARoundOfTheQuizCanBePlayedToTheEnd() throws {
        let m = try machine(); m.quizBegin(0); XCTAssertEqual(m.asked, 1); for _ in 0..<5 { m.quizAnswer(m.ear(MQ_ANSWER)); XCTAssertEqual(m.asked, 2); m.quizNext() }
        XCTAssertEqual(m.asked, 3); XCTAssertEqual(m.ear(MQ_RIGHT), 5); XCTAssertEqual(m.store.daily?.marks, "yyyyy"); XCTAssertTrue(m.text(MF_QUIZ_SHARE).contains("🟩")); m.quizLeave(true); XCTAssertEqual(m.asked, 0)
    }
    func testARecordingIsARealFile() throws { let m = try machine(); m.choose(m.garage.cars[0], start: 2); XCTAssertNil(m.record()); run(m, 1); let u = try XCTUnwrap(m.record()), d = try Data(contentsOf: u); XCTAssertGreaterThan(d.count, 48000 * 4 * 8 / 10); XCTAssertEqual(String(decoding: d.prefix(4), as: UTF8.self), "RIFF") }

    private func first(_ f: Report.Facts) -> String { Report.summary(Report.check(f), [], crash: nil, troubles: [], newest: []).components(separatedBy: "\n")[2] }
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
    func testEveryScreenOpens() throws {
        let m = try machine(), scene = try XCTUnwrap(UIApplication.shared.connectedScenes.compactMap { $0 as? UIWindowScene }.first)
        for size in [CGSize(width: 375, height: 667), CGSize(width: 402, height: 874), CGSize(width: 874, height: 402), CGSize(width: 820, height: 1180)] { for (name, page) in [("drive", Page.drive), ("garage", .garage), ("quiz", .quiz), ("settings", .settings)] {
            m.page = page; var best = Double.infinity
            for _ in 0..<3 where best >= 15 { let w = UIWindow(windowScene: scene), from = Date(); w.frame = CGRect(origin: .zero, size: size); w.rootViewController = UIHostingController(rootView: page == .drive ? AnyView(DriveScreen(m: m, stage: Stage(), share: { _ in })) : page == .garage ? AnyView(GarageScreen(m: m)) : page == .quiz ? AnyView(QuizScreen(m: m, stage: Stage(), share: { _ in })) : AnyView(SettingsScreen(m: m, share: { _ in })))
            w.isHidden = false; w.layoutIfNeeded(); let laid = Date().timeIntervalSince(from); RunLoop.main.run(until: Date(timeIntervalSinceNow: 0.3)); w.layoutIfNeeded(); let all = Date().timeIntervalSince(from); w.isHidden = true; w.rootViewController = nil; best = min(best, all)
            print("SCREEN \(name) \(Int(size.width))x\(Int(size.height)): laid out in \(String(format: "%.2f", laid)) s, settled in \(String(format: "%.2f", all)) s") }
            XCTAssertLessThan(best, 15, name)
        } }
    }
    func testACrashIsReadable() { let t = Crash.frames(Data(#"{"callStacks":[{"threadAttributed":true,"callStackRootFrames":[{"binaryName":"libsystem","offsetIntoBinaryTextSegment":12,"subFrames":[{"binaryName":"Manifold","offsetIntoBinaryTextSegment":99999999}]}]}]}"#.utf8)); XCTAssertTrue(t.hasPrefix("libsystem +12\nManifold +99999999"), t) }
}
