import XCTest

/// Drives the real app the way a person would, by what the screen says, and saves a picture of every screen.
final class TourTests: XCTestCase {
    private let app = XCUIApplication(); private lazy var dir = ProcessInfo.processInfo.environment["SCREENS"].map { URL(fileURLWithPath: $0) }
    private func shot(_ n: String) { let s = XCUIScreen.main.screenshot(); let a = XCTAttachment(screenshot: s); a.name = n; add(a); if let dir { try? s.pngRepresentation.write(to: dir.appendingPathComponent("\(n).png")) } }
    private func find(_ says: String) -> XCUIElement { let e = app.descendants(matching: .any).matching(NSPredicate(format: "label == %@ OR identifier == %@", says, says)).firstMatch; XCTAssertTrue(e.waitForExistence(timeout: 60), "\"\(says)\" never showed"); return e }
    private func tap(_ says: String, wait: Double = 0.8) { find(says).coordinate(withNormalizedOffset: CGVector(dx: 0.5, dy: 0.5)).tap(); Thread.sleep(forTimeInterval: wait) }
    /// The picture is taken from another thread, while the finger is down.
    private func hold(_ says: String, _ seconds: Double, _ name: String) { let c = find(says).coordinate(withNormalizedOffset: CGVector(dx: 0.8, dy: 0.25)); let done = expectation(description: name); DispatchQueue.global().asyncAfter(deadline: .now() + seconds * 0.7) { self.shot(name); done.fulfill() }; c.press(forDuration: seconds); wait(for: [done], timeout: 20) }

    func testTour() {
        continueAfterFailure = false; app.launchArguments = ["-mph", "YES", "-gentle", "YES", "-detail", "2", "-debugUntil", "99999999999", "-toured", "NO"]; app.launch(); _ = find("Start the engine"); Thread.sleep(forTimeInterval: 8); shot("00-tour"); tap("Start the engine", wait: 3); tap("Slow it down"); tap("Next"); tap("Next", wait: 4); shot("00-tour-fire"); tap("Chapter 3, The note"); tap("Next"); tap("Next"); Thread.sleep(forTimeInterval: 2); shot("00-tour-live"); tap("Close"); tap("Stop the engine", wait: 3)
        _ = find("Start the engine"); Thread.sleep(forTimeInterval: 12); shot("01-cold"); tap("Start the engine", wait: 4); _ = find("Stop the engine"); shot("02-idle")
        hold("Gas", 3, "03-gas"); tap("D"); hold("Gas", 6, "04-drive"); tap("N"); tap("View: engine", wait: 2.5); shot("05-exhaust"); tap("View: exhaust", wait: 2.5); shot("06-apart"); tap("View: taken apart")
        tap("Where you listen from"); shot("07-listen"); tap("Where you listen from"); tap("Slow motion"); tap("1/50", wait: 2.5); shot("08-slow"); tap("Slow motion")
        tap("Exhaust and engine", wait: 4); shot("09-build"); tap("Full sport", wait: 3); hold("Hold to rev", 2.5, "10-sport"); tap("Engine", wait: 2.5); shot("11-tune"); tap("Done")
        app.buttons.matching(NSPredicate(format: "label ENDSWITH %@", "Choose an engine")).firstMatch.tap(); Thread.sleep(forTimeInterval: 1.5); shot("12-garage"); tap("Surprise me", wait: 4); hold("Gas", 2.5, "13-another")
        tap("Guess the engine"); shot("14-quiz"); app.buttons.matching(NSPredicate(format: "label BEGINSWITH %@", "Today's five")).firstMatch.tap(); Thread.sleep(forTimeInterval: 3.5); shot("15-question"); app.buttons.matching(NSPredicate(format: "NOT (label IN %@)", ["Leave this round", "Play it again", "Hint", "Hold to rev"])).firstMatch.tap(); Thread.sleep(forTimeInterval: 2.5); shot("16-answer"); tap("Leave this round"); tap("Back to the engine")
        tap("Settings"); shot("17-settings"); tap("Help and support"); tap("Check everything", wait: 2.5); shot("18-help"); for page in ["Sound", "Picture", "Driving", "Your builds", "Activity", "About"] { tap("Settings"); tap(page); shot("18-\(page.lowercased().replacingOccurrences(of: " ", with: "-"))") }; tap("Settings"); tap("Back to the engine")
        XCUIDevice.shared.orientation = .landscapeLeft; Thread.sleep(forTimeInterval: 3); shot("19-sideways"); hold("Gas", 2.5, "20-sideways-gas"); XCUIDevice.shared.orientation = .portrait
    }
}
