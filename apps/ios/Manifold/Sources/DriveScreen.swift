import SwiftUI

struct DriveScreen: View { let m: Machine, stage: Stage, share: ([Any]) -> Void
    var body: some View { GeometryReader { g in
        let flat = g.size.flat, beside = flat || g.size.width >= 1000, wide = !flat && g.size.width >= 700, short = g.size.height < 660, build = m.awake && m.panel == .build
        ZStack(alignment: .top) {
            Header(m: m, flat: flat && m.awake, stage: stage).below(stage)
            if !m.awake { Cold(m: m, flat: flat, wide: g.size.width, stage: stage) }
            Sliding(shown: build, from: beside ? .trailing : .bottom, whole: g.size, stage: stage) { report in
                BuildPanel(m: m).frame(width: beside ? (flat ? 400 : 460) : nil, height: beside ? nil : g.size.height * (short ? 0.59 : 0.62)).measured(report)
            }
            // On its side a phone has the pedals at the corners and the engine between them: what counts is the top of the tools, and nothing covers the name above.
            Sliding(shown: m.awake && !build, from: .bottom, whole: g.size, stage: stage) { report in
                if flat { FlatControls(m: m, tools: report, share: share).frame(height: min(g.size.height * 0.80, g.size.height - stage.top)) }
                else if beside && g.size.width > g.size.height { SideControls(m: m, share: share).measured(report) }
                else { TallControls(m: m, wide: wide, short: short, share: share).measured(report) }
            }
        }.animation(.spring(duration: 0.38, bounce: 0.12), value: m.panel == .build).animation(.spring(duration: 0.5, bounce: 0.15), value: m.awake)
    } }
}
/// Something that slides in. The engine is told where this will stand, not where it is on its way there, and so goes straight to its own new place.
/// That is reckoned from its size: SwiftUI's answer to where something is swings about while it slides.
private struct Sliding<V: View>: View { let shown: Bool, from: Edge, whole: CGSize, stage: Stage; @ViewBuilder let content: (@escaping (CGSize) -> Void) -> V; @State private var size: CGSize?
    var body: some View { let up = from == .bottom, corner = shown ? size.map { up ? CGPoint(x: 0, y: whole.height - $0.height) : CGPoint(x: whole.width - $0.width, y: 0) } : nil
        ZStack { if shown { content { size = $0 }.frame(maxWidth: .infinity, maxHeight: .infinity, alignment: up ? .bottom : .trailing).transition(.move(edge: from).combined(with: .opacity)) } }
            .onChange(of: corner, initial: true) { _, c in if let c { stage.right = c.x; stage.bottom = c.y } } }
}

private struct Header: View { let m: Machine, flat: Bool, stage: Stage
    var body: some View { HStack(spacing: 8) {
        Button { m.buzz.click(); m.page = .garage } label: { HStack(spacing: 12) { Mark(side: 34)
            VStack(alignment: .leading, spacing: 0) { HStack(spacing: 5) { Text(m.car.short).head().lineLimit(1); Image(systemName: "chevron.down").font(.system(size: 12, weight: .bold)).foregroundStyle(C.quiet) }; Text([m.car.code, m.car.layout].filter { !$0.isEmpty }.joined(separator: " · ")).small().lineLimit(1) } }.padding(6) }
            .buttonStyle(Quiet()).accessibilityLabel("\(m.car.name). Choose an engine")
        Spacer(minLength: 4)
        // A phone on its side has its dials here. Listen opens above the tools and leaves the engine little room below, so it comes up to where they were.
        if flat { ZStack { if m.panel == .none || m.panel == .slow { Cluster(m: m, height: 56, small: true) } }.frame(width: 320, height: 56).whereabouts { stage.dials = $0 } }
        IconPress(icon: "ear", name: "Guess the engine") { m.openQuiz() }; IconPress(icon: "gearshape", name: "Settings") { m.buzz.click(); m.page = .settings }
    }.padding(.horizontal, 12).padding(.vertical, 6) }
}

/// Where that one button stands: under the engine, or on a phone on its side at the right, so that the engine has the whole height.
/// One view for both, because one on its way out while the phone turns would still say where it is.
private struct Cold: View { let m: Machine, flat: Bool, wide: CGFloat, stage: Stage
    private var room: CGFloat? { flat ? min(360, wide * 0.46) : nil }
    private var most: DynamicTypeSize { flat ? .xLarge : .accessibility1 }
    var body: some View {
        Starter(m: m, flat: flat).frame(width: room)
            .whereabouts { r in if flat { stage.right = r.minX; stage.bottom = 0 } else { stage.bottom = r.minY; stage.right = 0 } }
            .frame(maxWidth: .infinity, maxHeight: .infinity, alignment: flat ? .bottomTrailing : .bottom).dynamicTypeSize(...most)
    }
}
/// Before anything runs there is one button. The engine behind it is cold and dark until it is pressed.
private struct Starter: View { let m: Machine, flat: Bool
    var body: some View { VStack(spacing: 22) { StartButton(m: m, side: flat ? 104 : 148)
        Text("\(m.garage.cars.count) engines, simulated from the crankshaft out. No recordings: you hear gas leaving cylinders.").words().multilineTextAlignment(.center).frame(maxWidth: 320)
        Plain(text: "How the sound is made") { m.openTour() }.fixedSize().padding(.top, flat ? -12 : -4) }.padding(.bottom, flat ? 10 : 30) }
}
/// The rim of the start button fills with the revs.
private struct RevRing: View { let m: Machine, wide: CGFloat
    var body: some View { let beat = m.beat; Canvas { g, s in _ = beat; let box = CGRect(origin: .zero, size: s).insetBy(dx: wide, dy: wide); g.stroke(Path(ellipseIn: box), with: .color(C.line2), lineWidth: wide)
        let f = Double(m[MF_RPM] / max(1, m[MF_TOP])); if m[MF_RPM] > 20 { var p = Path(); p.addArc(center: CGPoint(x: s.width / 2, y: s.height / 2), radius: box.width / 2, startAngle: .degrees(-90), endAngle: .degrees(-90 + 360 * min(1, f)), clockwise: false); g.stroke(p, with: .color(C.chalk), style: StrokeStyle(lineWidth: wide, lineCap: .round)) } } }
}
struct StartButton: View { let m: Machine, side: CGFloat
    var body: some View { let big = side > 90, name = m.on ? "Stop" : "Start"
        Button { m.ignition() } label: { ZStack {
            Circle().fill(C.iron2); RevRing(m: m, wide: big ? 4 : 2.5)
            VStack(spacing: 0) { if big { Text("ENGINE").label() }; Text(name.uppercased()).number(big ? 34 : 17) } }.frame(width: side, height: side) }.buttonStyle(Quiet()).accessibilityLabel("\(name) the engine") }
}

// MARK: the controls on an upright phone, and on a tablet
private struct TallControls: View { let m: Machine, wide: Bool, short: Bool, share: ([Any]) -> Void
    var body: some View { let _ = m.settings; let lefty = m.store.lefty, foot: CGFloat = wide ? 132 : 108
        VStack(spacing: 0) {
            if !short || m.panel != .slow { Hint(m: m) }; PanelOr(m: m) { if wide { WideInstruments(m: m) } else { Cluster(m: m, height: short ? 88 : 104) } }
            Tools(m: m, share: share).frame(maxWidth: 560).padding(.top, 8).padding(.bottom, 10)
            HStack(alignment: .bottom, spacing: 12) {
                Foot(m: m, gas: lefty).frame(width: foot)
                VStack { Lever(m: m).frame(maxWidth: 260); Spacer(minLength: 0); StartButton(m: m, side: short ? 72 : 88); Spacer(minLength: 0); if !short { Text(m.on ? "\(commas(Double(m.car.redline))) redline" : "Ignition off").label().lineLimit(1) } }.frame(maxWidth: .infinity)
                Foot(m: m, gas: !lefty).frame(width: foot)
            }.frame(height: short ? 148 : 190)
        }.padding(.horizontal, 12).padding(.bottom, 8) }
}
/// One pedal. Above the brake stand both paddles when you change gear yourself, so that the foot on the gas stays there, and above the gas the ESC button.
private struct Foot: View { let m: Machine, gas: Bool
    var body: some View { VStack(spacing: 8) {
        if gas && m.car.gears > 0 { Esc(m: m) }
        if !gas && m.lever == 2 { HStack(spacing: 6) { Paddle(m: m, by: -1); Paddle(m: m, by: 1) } }
        Pedal(name: gas ? "Gas" : "Brake", holes: gas ? 7 : 5, glow: { gas ? Double(m[MF_THROTTLE] * m[MF_ON] * (0.45 + 0.55 * m[MF_HEAT])) : Double(m[MF_BRAKE] * min(0.75, max(0, m[MF_SPEED] / 160))) }) { m.press(gas ? 0 : 1, $0) }
    } }
}
private struct Paddle: View { let m: Machine, by: Int32
    var body: some View { Button { m.shift(by) } label: { Text(by > 0 ? "+" : "\u{2212}").number(34).frame(maxWidth: .infinity).frame(height: 56) }.buttonStyle(PressStyle()).accessibilityLabel(by > 0 ? "Shift up" : "Shift down") }
}
/// ESC eases the throttle so that the tires don't spin. Its light flickers while it does, as in a car.
private struct Esc: View { let m: Machine
    var body: some View { let _ = m.settings; let on = m.store.traction, lit = m.escLit, ink = lit ? C.floor : on ? C.chalk : C.quiet
        Button { m.setEsc(!on) } label: { HStack(spacing: 7) { EscSign(color: ink, side: 22); Text(on ? "ESC on" : "ESC off").modifier(Face(name: "Barlow-SemiBold", size: 14, color: ink, fixed: true)) }
            .lineLimit(1).minimumScaleFactor(0.7).frame(maxWidth: .infinity).frame(height: 44) }.buttonStyle(PressStyle(on: lit, dim: !on)).accessibilityLabel("ESC").accessibilityValue(on ? "On" : "Off") }
}
/// A car that leaves wavy tracks, as on the button in a real one. The same drawing as in ui.js, on a square of 24.
private struct EscSign: View { let color: Color, side: CGFloat
    var body: some View { Canvas { g, s in let k = s.width / 24; func at(_ x: CGFloat, _ y: CGFloat) -> CGPoint { CGPoint(x: x * k, y: y * k) }; var p = Path()
        p.move(to: at(4.5, 12.4)); p.addLine(to: at(4.5, 9.4)); p.addLine(to: at(6.4, 4.8)); p.addCurve(to: at(8.5, 3.2), control1: at(6.8, 3.7), control2: at(7.5, 3.2)); p.addLine(to: at(15.5, 3.2)); p.addCurve(to: at(17.6, 4.8), control1: at(16.5, 3.2), control2: at(17.2, 3.7)); p.addLine(to: at(19.5, 9.4)); p.addLine(to: at(19.5, 12.4))
        p.addQuadCurve(to: at(18.5, 13.4), control: at(19.5, 13.4)); p.addLine(to: at(5.5, 13.4)); p.addQuadCurve(to: at(4.5, 12.4), control: at(4.5, 13.4)); p.closeSubpath()
        for (a, b) in [(at(5.2, 8.2), at(18.8, 8.2)), (at(8, 10.8), at(8.01, 10.8)), (at(16, 10.8), at(16.01, 10.8))] { p.move(to: a); p.addLine(to: b) }
        for x: CGFloat in [9, 17.4] { p.move(to: at(x, 16.4)); p.addCurve(to: at(x - 1.2, 21), control1: at(x - 2.9, 17.9), control2: at(x + 1.7, 19.2)) }
        g.stroke(p, with: .color(color), style: StrokeStyle(lineWidth: 1.8 * k, lineCap: .round, lineJoin: .round)) }.frame(width: side, height: side) }
}
private struct Lever: View { let m: Machine
    var body: some View { if m.car.gears > 0 { VStack(spacing: 5) { Segments(options: [(0, "N"), (1, "D"), (2, "M")], chosen: m.byItself ? -1 : m.lever, height: 48) { m.setLever($0) }; Text(m.byItself ? "Drives by itself" : ["Neutral, revs freely", "Shifts by itself", "You shift"][min(2, max(0, m.lever))]).label().lineLimit(1).minimumScaleFactor(0.7) } } }
}
private struct Hint: View { let m: Machine; var body: some View { Text(m.hint.isEmpty ? " " : m.hint).small(C.soft).multilineTextAlignment(.center).lineLimit(2).frame(maxWidth: 520, minHeight: 24).padding(.bottom, 4) } }

private struct Tools: View { let m: Machine, share: ([Any]) -> Void
    var body: some View { let n = m.car.changes(m.build); HStack(spacing: 6) {
        Tool(icon: "wrench.and.screwdriver", name: n > 0 ? "Build · \(n)" : "Build", on: m.panel == .build, says: "Exhaust and engine") { m.open(.build) }
        Tool(icon: ["cube.transparent", "smoke", "square.split.1x2"][m.view], name: ["Engine", "Exhaust", "Apart"][m.view], on: m.view != 0, says: "View: \(["engine", "exhaust", "taken apart"][m.view])") { m.turnView() }
        Tool(icon: "mic", name: Machine.mics[m.mic].name, on: m.panel == .listen || m.mic != 0 || m.tunnel, says: "Where you listen from") { m.open(.listen) }
        Tool(icon: "slowmo", name: m.pace < 1 ? speedName(m.pace) : "Slow", on: m.panel == .slow || m.pace < 1, says: "Slow motion") { m.open(.slow) }
        Tool(icon: "steeringwheel", name: "Demo", on: m.demo, says: "Let it drive by itself") { m.setDemo(!m.demo) }
        Tool(icon: m.recording ? "stop.circle" : "record.circle", name: m.recording ? String(format: "%d:%02d", m.tapeSeconds / 60, m.tapeSeconds % 60) : "Record", on: m.recording, says: m.recording ? "Stop recording and share it" : "Record the sound") { if let u = m.record() { share([u]) } }
    } }
}
func speedName(_ p: Double) -> String { p > 0.45 ? "Half" : "1/\(Int((1 / p).rounded()))" }
private struct Tool: View { let icon: String, name: String, on: Bool, says: String; let go: () -> Void
    var body: some View { Button(action: go) { VStack(spacing: 4) { Image(systemName: icon).font(.system(size: 19, weight: .regular)).foregroundStyle(on ? C.floor : C.chalk).frame(height: 23); Text(name).label(on ? C.floor : C.soft).lineLimit(1).minimumScaleFactor(0.7) }.padding(.horizontal, 2).frame(maxWidth: .infinity).frame(height: 58) }.buttonStyle(PressStyle(on: on))
        .accessibilityLabel(says).accessibilityValue(name).accessibilityInputLabels([name, says]).accessibilityAddTraits(on ? .isSelected : []) }      // the name you see is what Voice Control listens for
}

// MARK: the instruments
private struct PanelOr<Inside: View>: View { let m: Machine; var brief = false; @ViewBuilder let inside: Inside; var body: some View { switch m.panel { case .listen: ListenPanel(m: m, brief: brief); case .slow: SlowPanel(m: m, row: brief); default: inside } } }

private struct Cluster: View { let m: Machine, height: CGFloat; var small = false; @State private var page: Int? = 0
    var body: some View { VStack(spacing: 6) {
        ScrollView(.horizontal, showsIndicators: false) { LazyHStack(spacing: 0) { ForEach(0..<5, id: \.self) { p in Group { switch p {
            case 0: Dials(m: m, size: small ? 34 : height < 100 ? 54 : 68)
            case 1: Numbers(m: m, rows: small ? [0] : [0, 3])
            case 2: if small { Instrument(m, MF_ORDER).accessibilityElement(children: .ignore).accessibilityLabel(orderOf(m.car)) } else { Named(orderOf(m.car)) { Instrument(m, MF_ORDER) } }      // the cylinders have their numbers on them, so a low one needs no title
            case 3: Named(m.note.isEmpty ? "What you hear, low notes left" : m.note) { Instrument(m, MF_SPECTRUM) }
            default: Named("Cylinder 1, \(m.peak) bar at the peak") { Instrument(m, MF_PRESSURE) } } }.padding(.horizontal, 6).containerRelativeFrame(.horizontal).frame(height: height) } }.scrollTargetLayout() }
            .scrollTargetBehavior(.paging).scrollPosition(id: $page).frame(height: height)
        if !small { HStack(spacing: 6) { ForEach(0..<5, id: \.self) { Circle().fill($0 == page ?? 0 ? C.chalk : C.line2).frame(width: 6, height: 6) } }.accessibilityHidden(true) }
    }.frame(maxWidth: 520) }
}
private func orderOf(_ c: Car) -> String { c.order.isEmpty ? "Every firing" : "Firing order \(c.order)" }
private struct Named<Inside: View>: View { let title: String, inside: Inside; init(_ t: String, @ViewBuilder _ i: () -> Inside) { title = t; inside = i() }; var body: some View { VStack(alignment: .leading, spacing: 4) { Text(title).small(C.soft).lineLimit(1); inside } } }
private struct Dials: View { let m: Machine; var size: CGFloat = 68
    var body: some View { let _ = m.settings; let less: CGFloat = size < 50 ? 27 : 44, drives = m.car.gears > 0      // a chainsaw has no gears and goes nowhere
        HStack(alignment: .lastTextBaseline, spacing: 0) { if drives { dial(m.gear == 0 ? "N" : "\(m.gear)", "gear", less).frame(maxWidth: .infinity) }; dial(commas(Double(m.rpm)), "rpm", size, m.over ? C.hot : C.chalk).frame(width: size * 2.6); if drives { dial("\(m.speed)", m.store.mph ? "mph" : "km/h", less).frame(maxWidth: .infinity) } }.frame(maxWidth: .infinity, maxHeight: .infinity) }
    private func dial(_ v: String, _ unit: String, _ size: CGFloat, _ c: Color = C.chalk) -> some View { VStack(spacing: -2) { Text(v).number(size, c).fixedSize(); Text(unit).label() }.accessibilityElement(children: .combine) }
}
private struct Numbers: View { let m: Machine; var rows = [0, 3]
    var body: some View { VStack(spacing: 6) { ForEach(rows, id: \.self) { r in HStack(spacing: 0) { ForEach(r..<r + 3, id: \.self) { i in VStack(spacing: -1) { Text(m.numbers[i]).number(23).minimumScaleFactor(0.7); Text(m.numberNames[i]).label() }.frame(maxWidth: .infinity) } } } }.frame(maxHeight: .infinity) }
}
private struct WideInstruments: View { let m: Machine
    var body: some View { HStack(spacing: 22) {
        Named(orderOf(m.car)) { Instrument(m, MF_ORDER) }
        VStack(spacing: 6) { Dials(m: m).frame(height: 94); Numbers(m: m).frame(height: 84) }.frame(width: 340)
        Named(m.note.isEmpty ? "What you hear, low notes left" : m.note) { Instrument(m, MF_SPECTRUM) }
    }.frame(height: 184) }
}

// MARK: a tablet on its side: the pedals under the thumbs, the instruments between them
private struct SideControls: View { let m: Machine, share: ([Any]) -> Void
    var body: some View { let _ = m.settings; let lefty = m.store.lefty
        HStack(alignment: .bottom, spacing: 22) {
            Foot(m: m, gas: lefty).frame(width: 140, height: 250)
            VStack(spacing: 0) {
                Hint(m: m); PanelOr(m: m) { WideInstruments(m: m) }
                HStack(spacing: 18) { Lever(m: m).frame(width: 200); Tools(m: m, share: share).frame(maxWidth: 480); StartButton(m: m, side: 72) }.padding(.top, 12)
            }.frame(maxWidth: .infinity)
            Foot(m: m, gas: !lefty).frame(width: 140, height: 250)
        }.padding(.horizontal, 14).padding(.bottom, 10) }
}

// MARK: a phone on its side: the pedals at the corners, everything else between them. The hint keeps its line while Build slides in, or the place the engine gets could be that of controls on their way out.
private struct FlatControls: View { let m: Machine, tools: (CGSize) -> Void, share: ([Any]) -> Void
    var body: some View { let _ = m.settings; let lefty = m.store.lefty
        HStack(alignment: .bottom, spacing: 12) {
            VStack(spacing: 8) { Spacer(minLength: 0); Lever(m: m); Foot(m: m, gas: lefty).frame(maxHeight: 200) }.padding(.bottom, 6).frame(width: 112)
            VStack(spacing: 6) { PanelOr(m: m, brief: true) { Hint(m: m) }; Tools(m: m, share: share).frame(maxWidth: 480) }.padding(.bottom, 6).measured(tools).frame(maxWidth: .infinity)
            VStack(spacing: 8) { Spacer(minLength: 0); StartButton(m: m, side: 64); Foot(m: m, gas: !lefty).frame(maxHeight: 200) }.padding(.bottom, 6).frame(width: 112)
        }.padding(.horizontal, 10) }
}

// MARK: where you listen from, and how fast time goes
private struct ListenPanel: View { let m: Machine, brief: Bool
    var body: some View { let _ = m.settings; Card { VStack(alignment: .leading, spacing: 9) {
        Segments(options: Machine.mics.enumerated().map { ($0.offset, $0.element.name) }, chosen: m.mic) { m.setMic($0) }
        if !brief { Text(Machine.mics[m.mic].text).small(C.soft).lineLimit(2) }
        HStack(spacing: 10) { Image(systemName: "speaker.wave.2").foregroundStyle(C.quiet); Slide(value: m.store.volume, name: "Volume") { v in m.setting { $0.volume = v } }; Text("Tunnel").item(); Flip(name: "Tunnel", on: m.tunnel) { m.setTunnel($0) } }
    }.padding(12) }.frame(maxWidth: 520) }
}
/// As high as the dials it stands in for, so that the engine can stay where it is. row: on a phone on its side, all in one, just above the tools.
private struct SlowPanel: View { let m: Machine, row: Bool
    private var says: String { m.pace >= 1 ? "Real time" : m.pace > 0.45 ? "Half speed" : "\(commas(1 / m.pace)) times slower" }
    @ViewBuilder private var real: some View { if m.pace < 1 { Button { m.setPace(1) } label: { Text("Real time").small(C.chalk).fixedSize().padding(.horizontal, 6).padding(.vertical, 12) }.buttonStyle(Quiet()).padding(.vertical, -6) } }      // easy to hit, and the line stays as low as it was
    private var slide: some View { let least = Machine.detents.last!; return VStack(spacing: 0) {
        Slide(value: log(m.pace) / log(least), name: "How fast time goes") { m.setPace(pow(least, $0)) }
        GeometryReader { g in ForEach(Machine.detents, id: \.self) { d in speed(d).position(x: 11 + log(d) / log(least) * (g.size.width - 22), y: 11) } }.frame(height: 24)
    } }
    var body: some View { Card {
        if row { HStack(spacing: 8) { Text(says).small(C.chalk).lineLimit(2).frame(width: 88, alignment: .leading); slide; real }.padding(.leading, 12).padding(.trailing, 6) }
        else { VStack(alignment: .leading, spacing: 0) { HStack { Text(says).strong(); Spacer(); real }.frame(height: 34); slide }.padding(.horizontal, 14).padding(.vertical, 7) }
    }.frame(maxWidth: 520) }
    /// A thumb gets more than the letters: up to where the next one begins, and a little over the row.
    private func speed(_ d: Double) -> some View { let on = abs(m.pace - d) < 1e-6
        return Button { m.setPace(d) } label: { Text(d == 1 ? "Real" : speedName(d)).label(on ? C.chalk : C.quiet).frame(width: d > 0.4 ? 32 : 44, height: 36).contentShape(Rectangle()) }.buttonStyle(Quiet()).accessibilityAddTraits(on ? .isSelected : []) }
}
