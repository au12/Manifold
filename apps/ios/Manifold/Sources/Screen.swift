import CoreMotion
import SwiftUI

/// Where the engine is drawn. It has a thread of its own, so a busy screen never holds up the buttons.
struct Screen: UIViewRepresentable {
    let app: OpaquePointer
    static private(set) var name = ""; static var trouble: String { picture?.trouble ?? (name.isEmpty ? "There is no Metal here." : "") }
    private static var picture: MFPicture?

    func makeUIView(context: Context) -> EngineView {
        if Screen.picture == nil { Screen.picture = MFPicture(app: app); Screen.name = Screen.picture?.name ?? ""; if Screen.name.isEmpty { Trace.trouble("picture", "could not start: there is no Metal here") } else { Trace.log("picture", Screen.name) } }
        return EngineView(Screen.picture, app)
    }
    func updateUIView(_ v: EngineView, context: Context) {}
    static func dismantleUIView(_ v: EngineView, coordinator: ()) { v.end() }

    final class EngineView: UIView {
        private let picture: MFPicture?, app: OpaquePointer; private var link: CADisplayLink?, thread: Thread?, last = 0.0, away = false, shown = false, quick = false, lost = "", watch: [NSObjectProtocol] = [], size = CGSize.zero, turns = 0
        override class var layerClass: AnyClass { CAMetalLayer.self }
        private lazy var metal = layer as! CAMetalLayer        // taken once, because only the main thread may ask a view for its layer
        init(_ p: MFPicture?, _ a: OpaquePointer) {
            picture = p; app = a; super.init(frame: .zero); isUserInteractionEnabled = false; isAccessibilityElement = false; backgroundColor = UIColor(named: "Floor"); metal.device = p?.device; metal.pixelFormat = .bgra8Unorm; metal.framebufferOnly = true; metal.isOpaque = true; metal.maximumDrawableCount = 3; metal.contentsGravity = .center
            let c = NotificationCenter.default; watch = [c.addObserver(forName: UIApplication.didEnterBackgroundNotification, object: nil, queue: .main) { [weak self] _ in self?.away = true }, c.addObserver(forName: UIApplication.willEnterForegroundNotification, object: nil, queue: .main) { [weak self] _ in self?.away = false }]
            let t = Thread { [weak self] in
                guard let self else { return }; let l = CADisplayLink(target: Proxy(self), selector: #selector(Proxy.step(_:))); l.preferredFrameRateRange = Beat.rate; l.add(to: .current, forMode: .default); self.link = l
                while !Thread.current.isCancelled { RunLoop.current.run(mode: .default, before: Date(timeIntervalSinceNow: 0.2)) }; l.invalidate()
            }
            t.name = "picture"; t.qualityOfService = .userInteractive; t.stackSize = 2 << 20; thread = t; t.start()
        }
        required init?(coder: NSCoder) { nil }
        func end() { thread?.cancel(); thread = nil; watch.forEach(NotificationCenter.default.removeObserver) }
        /// When the phone is turned, iOS changes this view's shape bit by bit and would squash the picture to fit. So the picture keeps its size, in the middle of the
        /// view, and until the turn is over it covers the screen both ways round. The engine glides to its new place on it (`Stage` in stage.hpp).
        override func layoutSubviews() {
            super.layoutSubviews(); let k = window?.screen.nativeScale ?? traitCollection.displayScale, was = size; guard bounds.size != was || metal.contentsScale != k else { return }
            size = bounds.size; metal.contentsScale = k; turns += 1; let n = turns; if was == .zero { fit(size); return }
            fit(CGSize(width: max(was.width, size.width), height: max(was.height, size.height))); DispatchQueue.main.asyncAfter(deadline: .now() + 0.6) { [weak self] in if let self, self.turns == n { self.fit(self.size) } }
        }
        private func fit(_ s: CGSize) { metal.drawableSize = CGSize(width: s.width * metal.contentsScale, height: s.height * metal.contentsScale) }
        /// The display link holds on to its target, so it gets one that lets the view go.
        private final class Proxy: NSObject { weak var v: EngineView?; init(_ v: EngineView) { self.v = v }; @objc func step(_ l: CADisplayLink) { v?.step(l) } }
        private func step(_ l: CADisplayLink) {
            let dt = last > 0 ? min(0.1, l.timestamp - last) : 1 / 60; last = l.timestamp; if away { return }; if !shown, picture?.drawing == true { shown = true; Trace.log("picture", "drawing") }
            autoreleasepool { if let picture { picture.draw(in: metal, at: l.timestamp, for: l.targetTimestamp - l.timestamp) } else { mf_tick(app, dt) } }
            // While you turn the engine it is drawn as often as the display can show it. While it only runs, sixty times a second, which spares the battery.
            if let picture, picture.lively != quick, !Beat.gentle { quick.toggle(); l.preferredFrameRateRange = quick ? CAFrameRateRange(minimum: 60, maximum: 120, preferred: 120) : Beat.rate }
            if let picture, picture.lost != lost { lost = picture.lost; Trace.trouble("picture", "the graphics chip gave a picture up, \(lost)") }
        }
    }
}

/// The engine turns a little as the hand does. What it leans from follows slowly, so any way of holding the phone is level.
@MainActor final class Lean {
    private let motion = CMMotionManager(); private var from: (Double, Double)?
    func start(_ m: Machine) {
        guard m.store.tilt, motion.isDeviceMotionAvailable, !motion.isDeviceMotionActive else { return }; motion.deviceMotionUpdateInterval = 1 / 60
        motion.startDeviceMotionUpdates(to: .main) { [weak self] d, _ in MainActor.assumeIsolated {
            guard let self, let a = d?.attitude, m.store.tilt else { return }; let was = self.from ?? (a.roll, a.pitch)
            func off(_ v: Double, _ w: Double) -> Double { var x = v - w; while x > .pi { x -= 2 * .pi }; while x < -.pi { x += 2 * .pi }; return x }
            let x = off(a.roll, was.0), y = off(a.pitch, was.1); self.from = (was.0 + x * 0.012, was.1 + y * 0.012); mf_tilt(m.core, max(-0.22, min(0.22, x * 0.35)), max(-0.12, min(0.12, -y * 0.25)))
        } }
    }
    func stop() { motion.stopDeviceMotionUpdates(); from = nil }
}
