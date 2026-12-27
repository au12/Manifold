import SwiftUI

/// Plays back the drawing orders of apps/phone/sheet.hpp and core/show.hpp.
struct Pen {
    static func play(_ g: GraphicsContext, _ v: UnsafeBufferPointer<Float>) {
        var i = 0; func color(_ k: Int) -> Color { Color(.sRGB, red: Double(v[k]), green: Double(v[k + 1]), blue: Double(v[k + 2]), opacity: Double(min(1, max(0, v[k + 3])))) }
        while i < v.count { switch Int(v[i]) {
            case 1, 2: let n = Int(v[i + 6]); var p = Path(); for k in 0..<n { let q = CGPoint(x: CGFloat(v[i + 7 + k * 2]), y: CGFloat(v[i + 8 + k * 2])); if k == 0 { p.move(to: q) } else { p.addLine(to: q) } }
                if v[i] < 1.5 { g.stroke(p, with: .color(color(i + 2)), style: StrokeStyle(lineWidth: CGFloat(v[i + 1]), lineJoin: .round)) } else { g.fill(p, with: .color(color(i + 2))) }; i += 7 + n * 2
            case 3: g.fill(Path(CGRect(x: CGFloat(v[i + 1]), y: CGFloat(v[i + 2]), width: CGFloat(v[i + 3]), height: CGFloat(v[i + 4]))), with: .color(color(i + 5))); i += 9
            case 4: let n = Int(v[i + 9]), size = CGFloat(v[i + 3]), narrow = v[i + 4] > 1.5, anchor: UnitPoint = v[i + 4] < 0 ? .bottomLeading : narrow || v[i + 4] == 0 ? .bottom : .bottomTrailing, t = String(decoding: (0..<n).map { UInt8(clamping: Int(v[i + 10 + $0])) }, as: UTF8.self)
                g.draw(Text(t).font(.custom(narrow ? "BarlowCondensed-SemiBold" : "Barlow-Medium", fixedSize: size)).foregroundStyle(color(i + 5)), at: CGPoint(x: CGFloat(v[i + 1]), y: CGFloat(v[i + 2]) + size * 0.24), anchor: anchor); i += 10 + n
            case 5, 6: let r = CGFloat(v[i + 3]), at = CGPoint(x: CGFloat(v[i + 1]), y: CGFloat(v[i + 2])), c = color(i + 4), round = Path(ellipseIn: CGRect(x: at.x - r, y: at.y - r, width: r * 2, height: r * 2))
                g.fill(round, with: v[i] > 5.5 ? .color(c) : .radialGradient(Gradient(colors: [c, Color(.sRGB, red: Double(v[i + 4]), green: Double(v[i + 5]), blue: Double(v[i + 6]), opacity: 0)]), center: at, startRadius: 0, endRadius: r)); i += 8
            case 7: let n = Int(v[i + 4]), r = CGFloat(v[i + 3]), at = CGPoint(x: CGFloat(v[i + 1]), y: CGFloat(v[i + 2])); var stops: [Gradient.Stop] = []; for k in 0..<n { stops.append(.init(color: color(i + 6 + k * 5), location: CGFloat(v[i + 5 + k * 5]))) }
                g.fill(Path(ellipseIn: CGRect(x: at.x - r, y: at.y - r, width: r * 2, height: r * 2)), with: .radialGradient(Gradient(stops: stops), center: at, startRadius: 0, endRadius: r)); i += 5 + n * 5
            default: return } }
    }
    static func ink<T: BinaryInteger>(_ g: GraphicsContext, _ size: CGSize, _ app: OpaquePointer, _ what: T) { var v: UnsafePointer<Float>?; let n = mf_ink(app, Int32(what), size.width, size.height, &v); if let v, n > 0 { play(g, UnsafeBufferPointer(start: v, count: Int(n))) } }
}
/// An instrument that moves with the engine: drawn again every time the machine's beat counts up.
struct Instrument: View { let m: Machine, what: Int
    init<T: BinaryInteger>(_ m: Machine, _ what: T) { self.m = m; self.what = Int(what) }
    var body: some View { let beat = m.beat; Canvas { g, s in _ = beat; Pen.ink(g, s, m.core, what) }.accessibilityHidden(true) }
}
/// The picture that stands for an engine: its own model, drawn once by tools/portraits.mjs when the app is built.
struct Portrait: View { let id: String
    private static let kept = NSCache<NSString, UIImage>()
    static func picture(_ id: String) -> UIImage? { if let i = kept.object(forKey: id as NSString) { return i }; guard let u = Bundle.main.url(forResource: id, withExtension: "png", subdirectory: "portraits"), let i = UIImage(contentsOfFile: u.path) else { return nil }; kept.setObject(i, forKey: id as NSString); return i }
    var body: some View { Color.clear.aspectRatio(1.5, contentMode: .fit).overlay { if let i = Self.picture(id) { Image(uiImage: i).resizable().interpolation(.high) } }.accessibilityHidden(true) }
}

/// The m from icon.svg, small, for the header.
struct Mark: View { let side: CGFloat
    var body: some View { Canvas { g, s in
        let k = s.width / 380, heat = GraphicsContext.Shading.linearGradient(Gradient(stops: [.init(color: Color(red: 0.655, green: 0.149, blue: 0.043), location: 0), .init(color: Color(red: 0.961, green: 0.396, blue: 0.102), location: 0.47), .init(color: Color(red: 1, green: 0.718, blue: 0.31), location: 0.79), .init(color: Color(red: 1, green: 0.925, blue: 0.761), location: 1)]), startPoint: CGPoint(x: 0, y: 57 * k), endPoint: CGPoint(x: 0, y: 296 * k))
        func arch(_ x: CGFloat) -> Path { var p = Path(); p.move(to: CGPoint(x: x * k, y: 298 * k)); p.addLine(to: CGPoint(x: x * k, y: 148 * k)); p.addArc(center: CGPoint(x: (x + 62) * k, y: 148 * k), radius: 62 * k, startAngle: .degrees(180), endAngle: .degrees(0), clockwise: false); p.addLine(to: CGPoint(x: (x + 124) * k, y: 298 * k)); return p }
        g.stroke(arch(190), with: heat, lineWidth: 58 * k); g.stroke(arch(66), with: .color(C.floor), lineWidth: 78 * k); g.stroke(arch(66), with: heat, lineWidth: 58 * k); for x in [20, 144, 268] as [CGFloat] { g.fill(Path(roundedRect: CGRect(x: x * k, y: 296 * k, width: 92 * k, height: 26 * k), cornerRadius: 8 * k), with: .color(C.chalk)) }
    }.frame(width: side, height: side).accessibilityHidden(true) }
}

// MARK: plates and buttons
struct Plate: ViewModifier { var on = false, down = false, dim = false, radius: CGFloat = 12
    func body(content: Content) -> some View { content.background(on ? C.chalk : down ? C.iron3 : dim ? C.floor : C.iron2, in: RoundedRectangle(cornerRadius: radius)).overlay(RoundedRectangle(cornerRadius: radius).strokeBorder(on ? C.chalk : down ? C.line2 : C.line, lineWidth: 1)).contentShape(RoundedRectangle(cornerRadius: radius)) }
}
struct PressStyle: ButtonStyle { var on = false, dim = false, radius: CGFloat = 12; func makeBody(configuration c: Configuration) -> some View { c.label.modifier(Plate(on: on, down: c.isPressed, dim: dim, radius: radius)) } }
struct Quiet: ButtonStyle { func makeBody(configuration c: Configuration) -> some View { c.label.contentShape(Rectangle()).opacity(c.isPressed ? 0.6 : 1) } }

struct Plain: View { let text: String; var on = false, icon: String? = nil, height: CGFloat = 48, pad: CGFloat = 14; let go: () -> Void
    var body: some View { Button(action: go) { HStack(spacing: 8) { if let icon { Image(systemName: icon).font(.system(size: 17, weight: .medium)) }; Text(text).lineLimit(1).minimumScaleFactor(pad < 14 ? 0.65 : 0.8) }.strong(on ? C.floor : C.chalk).padding(.horizontal, pad).frame(maxWidth: .infinity, minHeight: height) }.buttonStyle(PressStyle(on: on)) }
}
struct IconPress: View { let icon: String, name: String; var on = false, side: CGFloat = 48; let go: () -> Void
    var body: some View { Button(action: go) { Image(systemName: icon).font(.system(size: 19, weight: .medium)).foregroundStyle(on ? C.floor : C.chalk).frame(width: side, height: side) }.buttonStyle(PressStyle(on: on)).accessibilityLabel(name) }
}
/// A few words side by side, one of them chosen.
struct Segments<V: Hashable>: View { let options: [(V, String)], chosen: V; var height: CGFloat = 44; let pick: (V) -> Void
    var body: some View { HStack(spacing: 0) { ForEach(options, id: \.0) { v, name in let on = v == chosen
        Button { pick(v) } label: { Text(name).font(.custom("Barlow-SemiBold", size: 13.5)).foregroundStyle(on ? C.floor : C.soft).lineLimit(1).minimumScaleFactor(0.75).padding(.horizontal, 3).frame(maxWidth: .infinity, maxHeight: .infinity).background(on ? C.chalk : .clear, in: RoundedRectangle(cornerRadius: 9)) }.buttonStyle(Quiet()).accessibilityAddTraits(on ? .isSelected : []) } }
        .padding(3).frame(height: height).background(C.iron, in: RoundedRectangle(cornerRadius: 12)).overlay(RoundedRectangle(cornerRadius: 12).strokeBorder(C.line, lineWidth: 1)) }
}
struct Chip: View { let text: String, on: Bool; let go: () -> Void
    var body: some View { Button(action: go) { Text(text).font(.custom("Barlow-SemiBold", size: 15)).foregroundStyle(on ? C.floor : C.soft).lineLimit(1).fixedSize().padding(.horizontal, 15).frame(height: 40).background(on ? C.chalk : C.iron2, in: Capsule()).overlay(Capsule().strokeBorder(on ? C.chalk : C.line, lineWidth: 1)) }.buttonStyle(Quiet()).accessibilityAddTraits(on ? .isSelected : []) }
}
struct Card<Inside: View>: View { @ViewBuilder let inside: Inside; var body: some View { VStack(alignment: .leading, spacing: 0) { inside }.frame(maxWidth: .infinity, alignment: .leading).background(C.iron, in: RoundedRectangle(cornerRadius: 16)).overlay(RoundedRectangle(cornerRadius: 16).strokeBorder(C.line, lineWidth: 1)).clipShape(RoundedRectangle(cornerRadius: 16)) } }

// MARK: pedals
/// How far down a thumb holds something: nothing, or 0.12 at the bottom edge to 1 a good way up. If it goes away under the thumb it lets go, because nobody else would.
struct Held: ViewModifier { var across = false; let change: (Double) -> Void; @GestureState private var down = false; @State private var v = 0.0
    func body(content: Content) -> some View { GeometryReader { g in content.contentShape(Rectangle()).gesture(DragGesture(minimumDistance: 0, coordinateSpace: .local).updating($down) { _, s, _ in s = true }.onChanged { d in
        let to = across ? d.location.x / g.size.width * 1.12 : (g.size.height - d.location.y) / g.size.height * 1.5 + 0.08; v = min(1, max(0.12, to)); change(v)
    }).onChange(of: down) { _, on in if !on { v = 0; change(0) } }.onDisappear { if v != 0 { v = 0; change(0) } } } }
}
/// A drilled metal pedal. Hold it, and slide up to press harder. It leans away under your thumb, and the glow in the holes is the heat you are making.
struct Pedal: View { let name: String, holes: Int; let glow: () -> Double, change: (Double) -> Void; @State private var v = 0.0
    var body: some View {
        ZStack(alignment: .bottom) {
            TimelineView(.animation(minimumInterval: 1 / 30)) { t in Canvas { g, s in _ = t.date; draw(g, s) } }
            Text(name).small(v > 0 ? C.chalk : C.soft).padding(.bottom, 9)
        }.modifier(Held { v = $0; change($0) }).accessibilityElement(children: .ignore).accessibilityLabel(name).accessibilityHint("Hold, and slide up to press harder").accessibilityAddTraits(.allowsDirectInteraction)
    }
    private func draw(_ g: GraphicsContext, _ s: CGSize) {
        let far = v * s.width * 0.07, drop = v * s.height * 0.05, r = 16.0, w = s.width - 1.5, h = s.height - 1.5; var p = Path()       // seen from above, the top of the pedal goes away from you as it is pressed
        p.move(to: CGPoint(x: far + r, y: drop + 1)); p.addLine(to: CGPoint(x: w - far - r, y: drop + 1)); p.addQuadCurve(to: CGPoint(x: w - far, y: drop + r), control: CGPoint(x: w - far, y: drop + 1)); p.addLine(to: CGPoint(x: w, y: h - r)); p.addQuadCurve(to: CGPoint(x: w - r, y: h), control: CGPoint(x: w, y: h)); p.addLine(to: CGPoint(x: r, y: h)); p.addQuadCurve(to: CGPoint(x: 1, y: h - r), control: CGPoint(x: 1, y: h)); p.addLine(to: CGPoint(x: far + 1, y: drop + r)); p.addQuadCurve(to: CGPoint(x: far + r, y: drop + 1), control: CGPoint(x: far + 1, y: drop + 1)); p.closeSubpath()
        g.fill(p, with: .color(v > 0 ? C.iron : C.iron2)); g.stroke(p, with: .color(v > 0 ? C.line2 : C.line), lineWidth: 1.5)
        let cols = w > 90 ? 4 : 3, top = drop + h * 0.12, bottom = min(h * 0.80, h - 38), rows = min(holes, max(3, Int((bottom - top) / 15) + 1)), heat = min(1, max(0, glow()))      // a short pedal gets fewer rows, clear of its name
        for row in 0..<rows { let t = Double(row) / Double(rows - 1), y = top + (bottom - top) * t, inset = far * (1 - y / h); for c in 0..<cols {
            let x = inset + w * 0.07 + (w * 0.86 - 2 * inset) * (Double(c) + 0.5 + (row % 2 == 1 ? 0.2 : -0.2)) / Double(cols), q = 5.2 * (1 - v * 0.12 * (1 - t)), hole = Path(ellipseIn: CGRect(x: x - q, y: y - q, width: q * 2, height: q * 2)); g.fill(hole, with: .color(C.floor))
            if heat > 0.02 { var b = g; b.opacity = min(1, heat * 1.4); b.fill(Path(ellipseIn: CGRect(x: x - q * 0.86, y: y - q * 0.86, width: q * 1.72, height: q * 1.72)), with: .color(C.heat(0.25 + heat * 0.7))) }; g.stroke(hole, with: .color(C.line2.opacity(0.7)), lineWidth: 1) } }
    }
}
/// A pedal lying on its side, for the pages without the real one.
struct RevBar: View { let text: String; let change: (Double) -> Void; @State private var v = 0.0
    var body: some View { ZStack {
        Canvas { g, s in let n = max(8, Int(s.width / 13)), step = s.width / Double(n); for i in 0..<n { for row in 0..<3 { let on = (Double(i) + 0.5) / Double(n) < v, x = (Double(i) + 0.5) * step + (row == 1 ? step * 0.25 : -step * 0.25), y = s.height * (0.25 + Double(row) * 0.25); g.fill(Path(ellipseIn: CGRect(x: x - 3, y: y - 3, width: 6, height: 6)), with: .color(on ? C.heat(0.3 + 0.65 * Double(i) / Double(n)) : C.floor.opacity(0.6))) } } }
        Text(text).font(.custom("Barlow-SemiBold", size: 15)).foregroundStyle(C.chalk).padding(.horizontal, 14).padding(.vertical, 5).background(C.iron2.opacity(0.92), in: Capsule())
    }.modifier(Plate(down: v > 0, radius: 16)).modifier(Held(across: true) { v = $0; change($0) }).frame(height: 56).accessibilityElement(children: .ignore).accessibilityLabel(text).accessibilityAddTraits(.allowsDirectInteraction) }
}
struct HoldButton: View { let text: String; var height: CGFloat = 56; let change: (Bool) -> Void; @State private var on = false
    var body: some View { Text(text).font(.custom("Barlow-SemiBold", size: 15)).foregroundStyle(on ? C.floor : C.chalk).lineLimit(1).minimumScaleFactor(0.8).padding(.horizontal, 10).frame(maxWidth: .infinity, maxHeight: .infinity).modifier(Plate(on: on, radius: 16)).modifier(Held { let d = $0 > 0; if d != on { on = d; change(d) } }).frame(height: height).accessibilityElement(children: .ignore).accessibilityLabel(text).accessibilityAddTraits(.allowsDirectInteraction) }
}
/// A slider in chalk. The system's own on iOS 26 is glass.
struct Slide: View { let value: Double, name: String; let change: (Double) -> Void; @GestureState private var held = false
    var body: some View { GeometryReader { g in let w = g.size.width - 22, x = min(1, max(0, value)) * w
        ZStack(alignment: .leading) { Capsule().fill(C.line).frame(height: 5); Capsule().fill(C.chalk).frame(width: x + 11, height: 5); Circle().fill(C.chalk).frame(width: held ? 26 : 22, height: held ? 26 : 22).offset(x: x - (held ? 2 : 0)) }.frame(maxHeight: .infinity).contentShape(Rectangle())
            .gesture(DragGesture(minimumDistance: 4).updating($held) { _, s, _ in s = true }.onChanged { change(min(1, max(0, ($0.location.x - 11) / w))) }).simultaneousGesture(SpatialTapGesture().onEnded { change(min(1, max(0, ($0.location.x - 11) / w))) })
    }.frame(height: 38).accessibilityElement().accessibilityLabel(name).accessibilityValue("\(Int(value * 100)) percent").accessibilityAdjustableAction { change(min(1, max(0, value + ($0 == .increment ? 0.05 : -0.05)))) } }
}
struct Flip: View { let name: String, on: Bool; let change: (Bool) -> Void; var body: some View { Toggle(name, isOn: Binding(get: { on }, set: change)).labelsHidden().toggleStyle(FlipStyle()) } }
private struct FlipStyle: ToggleStyle { func makeBody(configuration c: Configuration) -> some View { Button { c.isOn.toggle() } label: { ZStack(alignment: c.isOn ? .trailing : .leading) { Capsule().fill(c.isOn ? C.chalk : C.iron).overlay(Capsule().strokeBorder(c.isOn ? C.chalk : C.line2, lineWidth: 1.5)); Circle().fill(c.isOn ? C.floor : C.quiet).padding(5) }.frame(width: 52, height: 31).animation(.easeOut(duration: 0.15), value: c.isOn) }.buttonStyle(Quiet()).accessibilityRepresentation { Toggle(isOn: c.$isOn) { c.label } } } }

/// The system's sheet for handing a file or some words to another app.
struct Share: UIViewControllerRepresentable { let things: [Any]
    func makeUIViewController(context: Context) -> UIActivityViewController { UIActivityViewController(activityItems: things, applicationActivities: nil) }
    func updateUIViewController(_ c: UIActivityViewController, context: Context) {}
}
struct Parcel: Identifiable { let id = UUID(); let things: [Any] }
