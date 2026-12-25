import SwiftUI
import XCTest
@testable import Manifold

/// Trial only: the app itself is turned while the Mac records the simulator's screen.
@MainActor final class TrialTests: XCTestCase {
    private var rows: [String] = [], from = Date(), shows = "", last = "", engine: UIView?
    private func find(_ v: UIView) -> UIView? { if v is Screen.EngineView { return v }; for s in v.subviews { if let f = find(s) { return f } }; return nil }
    private func n(_ v: CGFloat) -> String { String(format: "%.0f", Double(v)) }
    @objc private func step() {
        guard !shows.isEmpty, let l = engine?.layer as? CAMetalLayer, let p = l.presentation(), let w = engine?.window?.layer.presentation() else { return }
        let mid = w.convert(CGPoint(x: p.bounds.midX, y: p.bounds.midY), from: p), k = l.contentsScale, at = String(format: "%5.2f", Date().timeIntervalSince(from))
        let now = "view \(n(p.bounds.width))x\(n(p.bounds.height)), its middle at \(n(mid.x)),\(n(mid.y)) of a window \(n(w.bounds.width))x\(n(w.bounds.height)), picture \(n(l.drawableSize.width / k))x\(n(l.drawableSize.height / k)), \(l.contentsGravity.rawValue)"
        if now != last { last = now; rows.append("SCREEN turn \(shows) \(at) s: \(now)") }
    }
    private func wait(_ s: Double) { RunLoop.main.run(until: Date(timeIntervalSinceNow: s)) }
    func testATurnOnTheScreen() throws {
        let m = try XCTUnwrap(Trial.machine), scene = try XCTUnwrap(UIApplication.shared.connectedScenes.compactMap { $0 as? UIWindowScene }.first); engine = scene.windows.compactMap { find($0) }.first; let w = try XCTUnwrap(engine?.window)
        let link = CADisplayLink(target: self, selector: #selector(step)); link.preferredFrameRateRange = CAFrameRateRange(minimum: 30, maximum: 60, preferred: 60); link.add(to: .main, forMode: .common); defer { link.invalidate() }
        if m.page == .tour { m.leaveTour() }; wait(2); m.choose(try XCTUnwrap(m.garage["vw-cc"]), start: 0); wait(1); m.ignition(); wait(7)
        print("SCREEN trial: page \(m.page), on \(m.on), \(m.rpm) rpm, \(w.bounds.size)")
        let turns: [(name: String, to: UIInterfaceOrientationMask)] = [("idle-flat", .landscapeRight), ("idle-up", .portrait), ("driving-flat", .landscapeRight), ("driving-up", .portrait), ("close-flat", .landscapeRight), ("close-up", .portrait)]
        for t in turns {
            if t.name == "driving-flat" { m.setLever(1); m.press(0, 0.6) }; if t.name == "close-flat" { m.lift(); m.setLever(0); wait(1); mf_drag(m.core, -150, 0); mf_pinch(m.core, 2.6) }
            wait(2.5); from = Date(); shows = t.name; print("SCREEN began \(t.name) \(from.timeIntervalSince1970)")
            scene.requestGeometryUpdate(.iOS(interfaceOrientations: t.to)) { print("SCREEN turn refused: \($0)") }; w.rootViewController?.setNeedsUpdateOfSupportedInterfaceOrientations()
            wait(4.5); shows = ""; print("SCREEN trial \(t.name): window \(w.bounds.size), \(m.rpm) rpm, drawing \(Screen.name)")
        }
        rows.forEach { print($0) }
    }
}
