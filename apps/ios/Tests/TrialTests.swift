import SwiftUI
import XCTest
@testable import Manifold

/// Trial only: the app itself is turned, slowly, while the Mac takes pictures of the simulator's screen.
@MainActor final class TrialTests: XCTestCase {
    private var rows: [String] = [], from = Date(), shows = "", engine: UIView?
    private func find(_ v: UIView) -> UIView? { if v is Screen.EngineView { return v }; for s in v.subviews { if let f = find(s) { return f } }; return nil }
    private func n(_ v: CGFloat) -> String { String(format: "%.0f", Double(v)) }
    private func d(_ v: CGFloat) -> String { String(format: "%.2f", Double(v)) }
    @objc private func step() {
        guard !shows.isEmpty, let l = engine?.layer as? CAMetalLayer, let p = l.presentation(), let w = engine?.window?.layer.presentation() else { return }
        let mid = w.convert(CGPoint(x: p.bounds.midX, y: p.bounds.midY), from: p), t = w.transform, k = l.contentsScale, at = String(format: "%6.2f", Date().timeIntervalSince(from))
        rows.append("SCREEN turn \(shows) \(at) s: view \(n(p.bounds.width))x\(n(p.bounds.height)), its middle at \(n(mid.x)),\(n(mid.y)) of a window \(n(w.bounds.width))x\(n(w.bounds.height)), window turned \(d(t.m11)) \(d(t.m12)) \(d(t.m21)) \(d(t.m22)), picture \(n(l.drawableSize.width / k))x\(n(l.drawableSize.height / k)), \(l.contentsGravity.rawValue)")
    }
    private func wait(_ s: Double) { RunLoop.main.run(until: Date(timeIntervalSinceNow: s)) }
    func testATurnOnTheScreen() throws {
        let folder = try XCTUnwrap(ProcessInfo.processInfo.environment["SCREENS"]), now = URL(fileURLWithPath: folder).appendingPathComponent("now.txt"), m = try XCTUnwrap(Trial.machine)
        let scene = try XCTUnwrap(UIApplication.shared.connectedScenes.compactMap { $0 as? UIWindowScene }.first); engine = scene.windows.compactMap { find($0) }.first; let w = try XCTUnwrap(engine?.window)
        func mark(_ t: String) { try? Data(t.utf8).write(to: now, options: .atomic) }
        let link = CADisplayLink(target: self, selector: #selector(step)); link.preferredFrameRateRange = CAFrameRateRange(minimum: 4, maximum: 15, preferred: 6); link.add(to: .main, forMode: .common); defer { link.invalidate() }
        if m.page == .tour { m.leaveTour() }; wait(2); m.choose(try XCTUnwrap(m.garage["vw-cc"]), start: 2); wait(8)
        print("SCREEN trial: page \(m.page), on \(m.on), \(Int(m.rpm)) rpm, \(scene.windows.count) windows, \(w.bounds.size), layers \(chain(w.layer))")
        // How the turn is slowed: by the window's own clock, not at all, or by the simulator's switch for slow animations, which the Mac works.
        let ways: [(how: String, old: Bool, slow: Double)] = [("clock", true, 0.04), ("clock", false, 0.04), ("real", true, 1), ("real", false, 1), ("drag", true, 0.1), ("drag", false, 0.1)]
        let ends: [(mask: UIInterfaceOrientationMask, name: String)] = [(.landscapeRight, "flat"), (.portrait, "up")]
        for way in ways {
            Trial.old = way.old
            for end in ends {
                let what = "\(way.how)-\(way.old ? "old" : "new")-\(end.name)"; mark(what); wait(way.how == "drag" ? 5 : 1.5)
                Trial.slow = way.slow; mf_trial(way.slow); if way.how == "clock" { w.layer.speed = Float(way.slow) }; from = Date(); shows = what
                scene.requestGeometryUpdate(.iOS(interfaceOrientations: end.mask)) { print("SCREEN turn refused: \($0)") }; w.rootViewController?.setNeedsUpdateOfSupportedInterfaceOrientations()
                wait(way.how == "clock" ? 22 : way.how == "drag" ? 11 : 3); shows = ""; mark(""); w.layer.speed = 1; Trial.slow = 1; mf_trial(1); wait(2)
                print("SCREEN trial \(what): window \(w.bounds.size), way up \(scene.effectiveGeometry.interfaceOrientation.rawValue)")
            }
        }
        rows.forEach { print($0) }
    }
    private func chain(_ l: CALayer) -> String { var t: [String] = [], at: CALayer? = l; while let a = at { t.append("\(type(of: a)) \(n(a.bounds.width))x\(n(a.bounds.height))"); at = a.superlayer }; return t.joined(separator: " in ") }
}
