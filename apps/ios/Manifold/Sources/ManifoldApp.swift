import SwiftUI

@main struct ManifoldApp: App {
    @State private var machine = ManifoldApp.make(); @Environment(\.scenePhase) private var phase
    static func make() -> Machine {
        let f = FileManager.default, support = f.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0], store = Store(.standard); Crash.shared.watch(); Trace.open(support.appendingPathComponent("record"), store.debugUntil > Date().timeIntervalSince1970)
        guard let u = Bundle.main.url(forResource: "phone", withExtension: "json"), let data = try? Data(contentsOf: u), let g = try? Garage(data) else { fatalError("phone.json is missing from the app") }
        let m = Machine(garage: g, store: store, tapes: f.temporaryDirectory.appendingPathComponent("recordings")); if !store.toured { m.openTour() }; return m
    }
    var body: some Scene { WindowGroup { Root(m: machine) }.onChange(of: phase, initial: true) { _, p in if p == .active { machine.appear() } else if p == .background { machine.vanish() } } }
}

/// The engine behind, the controls over it, and the pages that cover both.
struct Root: View { let m: Machine; @State private var parcel: Parcel?; @State private var lean = Lean(); @State private var beat: Beat?; @State private var stage = Stage(); @State private var turned = CGSize.zero; @State private var zoomed = 1.0; @Environment(\.accessibilityReduceMotion) private var calm; @Environment(\.displayScale) private var scale; @Environment(\.scenePhase) private var phase
    // In two halves, because one long chain can be too much for the compiler.
    var body: some View {
        everything
        .onChange(of: owed) { _, now in if now, let u = m.collect() { share([u]) } }
        .onChange(of: m.settings) { if m.store.tilt { lean.start(m) } else { lean.stop() } }
        .onChange(of: lit, initial: true) { _, on in UIApplication.shared.isIdleTimerDisabled = on }
        .onAppear { if beat == nil { beat = Beat(m) }; lean.start(m) }
        .onChange(of: calm, initial: true) { _, less in m.setting { $0.still = less } }
    }
    private var everything: some View {
        GeometryReader { whole in
            ZStack(alignment: .top) {
                C.floor.ignoresSafeArea(); Screen(app: m.core).ignoresSafeArea()
                Color.clear.contentShape(Rectangle()).ignoresSafeArea().gesture(turn.simultaneously(with: pinch)).accessibilityElement().accessibilityLabel("The engine, cut open").accessibilityHint("Drag to turn it")
                switch m.page { case .drive: DriveScreen(m: m, stage: stage, share: share); case .quiz: QuizScreen(m: m, stage: stage, share: share); default: EmptyView() }
                if m.page == .garage { GarageScreen(m: m).transition(.opacity) }
                if m.page == .settings { SettingsScreen(m: m, share: share).transition(.opacity) }
                if m.page == .tour { TourScreen(m: m, stage: stage).transition(.opacity) }
                if m.paused { VStack(spacing: 6) { Text("Paused").title(); Text("Another app took the sound, or your headphones came out.").words().multilineTextAlignment(.center); Plain(text: "Go on", on: true, icon: "play.fill") { m.resume() }.frame(width: 180).padding(.top, 14) }.padding(32).frame(maxWidth: .infinity, maxHeight: .infinity).background(C.floor.opacity(0.88).ignoresSafeArea()).accessibilityElement(children: .contain).accessibilityAddTraits(.isModal) }
                if let t = m.toast { Text(t).item(C.floor).padding(.horizontal, 18).padding(.vertical, 11).background(C.chalk, in: RoundedRectangle(cornerRadius: 16)).padding(.top, 70).transition(.opacity).allowsHitTesting(false) }
            }.animation(.easeOut(duration: 0.18), value: m.page).animation(.easeOut(duration: 0.18), value: m.toast)
            .onChange(of: stage.room(m, whole.size, whole.safeAreaInsets), initial: true) { _, r in if r[0] > 1, r[1] > 1, r[4] > 0 { mf_layout(m.core, r[0], r[1], scale, r[2], r[3], r[4], r[5]) } }
        }
        .coordinateSpace(.named("whole")).preferredColorScheme(.dark).statusBarHidden(false).persistentSystemOverlays(.hidden).defersSystemGestures(on: .bottom).dynamicTypeSize(...DynamicTypeSize.accessibility1)
        .sheet(item: $parcel) { Share(things: $0.things).presentationDetents([.medium, .large]) }
    }
    /// The screen stays on while there is something to see or hear.
    private var lit: Bool { !m.paused && (m.on || m.recording || m.page == .tour) }
    /// You are back, and there is a recording that ended when you left.
    private var owed: Bool { m.kept != nil && m.page != .tour && !m.paused && phase == .active }
    private func share(_ things: [Any]) { parcel = Parcel(things: things) }
    private var turn: some Gesture { DragGesture(minimumDistance: 3).onChanged { d in mf_drag(m.core, d.translation.width - turned.width, d.translation.height - turned.height); turned = d.translation }.onEnded { _ in turned = .zero; mf_fling(m.core) } }
    private var pinch: some Gesture { MagnifyGesture().onChanged { p in mf_pinch(m.core, p.magnification / zoomed); zoomed = p.magnification }.onEnded { _ in zoomed = 1 } }
}

/// Calls the machine once a frame.
@MainActor final class Beat { private var link: CADisplayLink?
    /// Sixty times a second. The tour asks for fewer (`-gentle YES`), because a simulator on a rented Mac draws without a graphics chip.
    nonisolated static let gentle = UserDefaults.standard.bool(forKey: "gentle")
    nonisolated static let rate = gentle ? CAFrameRateRange(minimum: 6, maximum: 10, preferred: 8) : CAFrameRateRange(minimum: 30, maximum: 60, preferred: 60)
    init(_ m: Machine) { let t = Target { m.frame(at: $0) }; let l = CADisplayLink(target: t, selector: #selector(Target.step(_:))); l.preferredFrameRateRange = Beat.rate; l.add(to: .main, forMode: .common); link = l }
    private final class Target: NSObject { let go: @MainActor (Double) -> Void; init(_ g: @escaping @MainActor (Double) -> Void) { go = g }; @objc func step(_ l: CADisplayLink) { let at = l.timestamp; MainActor.assumeIsolated { go(at) } } }
}

/// A phone on its side.
extension CGSize { var flat: Bool { height < 500 } }

/// Keeps the engine out from under the controls: it is drawn in the space between `top` and `bottom`, left of `right`, or where the `dials` are while Listen is open on a phone on its side.
/// Slow never moves it: you may have zoomed in on something, so it keeps the place it had.
@MainActor @Observable final class Stage { var top = 0.0; var bottom = 0.0; var right = 0.0; var dials = CGRect.zero
    /// The walk has a sheet of its own for the engine. What is free of it, core/show.hpp says.
    var sheet = CGRect.zero; @ObservationIgnored private var kept: [Double] = []
    /// The size of the whole screen and the engine's place on it: width, height, then x, y, width and height.
    func room(_ m: Machine, _ size: CGSize, _ e: EdgeInsets) -> [Double] {
        let left = Double(e.leading), over = Double(e.top), w = Double(size.width + e.leading + e.trailing), h = Double(size.height + e.top + e.bottom)
        if m.page == .tour { return [w, h, Double(sheet.minX) + left, Double(sheet.minY) + over, Double(sheet.width), Double(sheet.height)] }
        if m.panel == .slow, kept.count == 6, kept[0] == w, kept[1] == h { return kept }
        if size.flat && m.panel == .listen { return [w, h, Double(dials.minX) + left, 0, Double(dials.width), max(80, bottom + over)] }
        let low = (bottom > top ? bottom + over : h) - (m.panel == .build ? 14 : 0), r = [w, h, 0, top + over, right > 0 ? right + left : w, max(80, low - top - over)]; if m.panel == .none { kept = r }; return r
    }
}
extension View {
    /// The engine stays above this, below it, or to the left of it.
    func above(_ s: Stage) -> some View { whereabouts { s.bottom = $0.minY; s.right = 0 } }
    func below(_ s: Stage) -> some View { whereabouts { s.top = $0.maxY } }
    func beside(_ s: Stage) -> some View { whereabouts { s.right = $0.minX; s.bottom = 0 } }
    /// Says where this is on the whole screen, or how big, now and whenever it changes.
    func whereabouts(_ f: @escaping (CGRect) -> Void) -> some View { background(GeometryReader { g in Color.clear.onChange(of: g.frame(in: .named("whole")), initial: true) { _, r in f(r) } }) }
    func measured(_ f: @escaping (CGSize) -> Void) -> some View { background(GeometryReader { g in Color.clear.onChange(of: g.size, initial: true) { _, s in f(s) } }) }
}
