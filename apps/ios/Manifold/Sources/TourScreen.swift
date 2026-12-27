import SwiftUI

/// The walk through the simulation, over the engine itself. core/show.hpp has the pages, the words and what is written on the picture. As Tour.kt, and as tour.js on the web.
struct TourScreen: View { let m: Machine, stage: Stage; @GestureState private var touched = false; @Environment(\.accessibilityVoiceOverEnabled) private var reads; @Environment(\.accessibilitySwitchControlEnabled) private var switches
    var body: some View { GeometryReader { g in page(g.size)
            .padding(.horizontal, g.size.width > g.size.height && !g.size.flat ? 32 : 16).padding(.top, g.size.flat ? 2 : 6).padding(.bottom, g.size.flat ? 8 : 12)
            .contentShape(Rectangle()).gesture(leaf).simultaneousGesture(DragGesture(minimumDistance: 0).updating($touched) { _, s, _ in s = true })
            .dynamicTypeSize(...(g.size.flat ? DynamicTypeSize.xLarge : DynamicTypeSize.xxLarge)) }      // larger words would push the picture together
        .onChange(of: touched) { _, on in m.fingers = on }.onChange(of: reads || switches, initial: true) { _, on in m.reader = on }.onDisappear { m.fingers = false }
    }
    /// One finger to the side turns the page, wherever nothing else is to be pressed.
    private var leaf: some Gesture { DragGesture(minimumDistance: 20).onEnded { d in let x = d.translation.width, y = d.translation.height; if abs(x) > 48, abs(x) > abs(y) * 1.4 { if x < 0 { m.onward() } else if m.tour > 0 { m.backward() } } } }

    @ViewBuilder private func page(_ s: CGSize) -> some View {
        let column = min(480, max(236, s.width * 0.34))
        if s.flat && s.width > s.height {
            HStack(spacing: 16) { TourSheet(m: m, stage: stage)
                VStack(spacing: 0) { TourTop(m: m, names: false); TourWords(m: m, flat: true, about: false); Spacer(minLength: 0); TourTries(m: m, flat: true); TourButtons(m: m, room: column).padding(.top, 6) }.frame(width: column).modifier(Floored(right: true, top: true, bottom: true, fade: 16)) }
        } else if s.width > s.height {
            VStack(spacing: 12) { TourTop(m: m, names: true).modifier(Floored(left: true, right: true, top: true))
                HStack(spacing: 40) { TourSheet(m: m, stage: stage)
                    VStack(spacing: 20) { TourWords(m: m, flat: false, about: true); TourTries(m: m, flat: false); TourButtons(m: m, room: column) }.frame(width: column).frame(maxHeight: .infinity).modifier(Floored(right: true, bottom: true, fade: 40)) } }
        } else {
            VStack(spacing: 0) { TourTop(m: m, names: s.width >= 700).modifier(Floored(left: true, right: true, top: true)); TourSheet(m: m, stage: stage)
                VStack(spacing: 0) { TourWords(m: m, flat: false, about: s.width >= 700); TourTries(m: m, flat: false).padding(.top, 8); TourButtons(m: m, room: min(s.width - 32, 620)).padding(.top, 10) }.frame(maxWidth: 620).padding(.top, 6).frame(maxWidth: .infinity).modifier(Floored(left: true, right: true, bottom: true)) }
        }
    }
}
/// The floor behind what is to be read, out to the edges of the screen, so that no part of the engine runs through it.
private struct Floored: ViewModifier { var left = false, right = false, top = false, bottom = false, fade: CGFloat = 0
    func body(content: Content) -> some View { content.background { ZStack(alignment: .leading) {
        C.floor.padding(EdgeInsets(top: top ? -2000 : 0, leading: left ? -2000 : 0, bottom: bottom ? -2000 : 0, trailing: right ? -2000 : 0))
        if fade > 0 { LinearGradient(colors: [C.floor.opacity(0), C.floor], startPoint: .leading, endPoint: .trailing).frame(width: fade).padding(.vertical, -2000).offset(x: -fade) }
    }.allowsHitTesting(false) } }
}
/// What is written on the picture. A tap holds it still, and two fingers bring the engine nearer.
private struct TourSheet: View { let m: Machine, stage: Stage; @State private var zoomed = 1.0
    var body: some View { Instrument(m, MF_SHOW).frame(maxWidth: .infinity, maxHeight: .infinity).clipped().whereabouts { stage.sheet = $0 }.contentShape(Rectangle())
        .onTapGesture { if m.word >= 0 { m.word = -1 } else { m.setStill(!m.still) } }
        .simultaneousGesture(MagnifyGesture().onChanged { p in mf_pinch(m.core, p.magnification / zoomed); zoomed = p.magnification }.onEnded { _ in zoomed = 1 })
        .accessibilityElement().accessibilityLabel(seen).accessibilityAddTraits(.isImage)
        .overlay(alignment: .topTrailing) { TourEngine(m: m) } }
    private var seen: String { _ = m.shown.index; return m.text(MF_SHOW_SEEN, Double(m.tour)) }
}
/// The engine the page is about, over the picture. A press opens the list of all it can be about, in the families of the garage.
private struct TourEngine: View { let m: Machine
    var body: some View { let now = m.shown
        SwiftUI.Menu { list(m.offered, now) } label: { label(now.short) }.frame(maxWidth: 230, alignment: .trailing).accessibilityLabel("Engine").accessibilityValue(now.name)
    }
    private func list(_ all: [Car], _ now: Car) -> some View {
        let chosen = Binding<Int>(get: { now.index }, set: { (i: Int) in m.pick(m.garage.cars[i]) }), families: [String] = m.garage.families.filter { f in all.contains { $0.family == f } }
        return Picker("Engine", selection: chosen) { ForEach(families, id: \.self) { (f: String) in family(f, all.filter { $0.family == f }) } }
    }
    private func family(_ name: String, _ own: [Car]) -> some View { SwiftUI.Section(name) { ForEach(own, id: \.index) { (c: Car) in Text(c.name).tag(c.index) } } }
    private func label(_ name: String) -> some View {
        HStack(spacing: 5) { Text(name).font(.custom("Barlow-SemiBold", size: 14)).foregroundStyle(C.chalk).lineLimit(1); Image(systemName: "chevron.down").font(.system(size: 11, weight: .semibold)).foregroundStyle(C.quiet) }
            .padding(.horizontal, 11).frame(height: 36).background(C.iron2, in: RoundedRectangle(cornerRadius: 11)).overlay { RoundedRectangle(cornerRadius: 11).strokeBorder(C.line2) }.frame(height: 44).contentShape(Rectangle())
    }
}
/// The chapters, each as full as its pages were seen, and the cross. Where five names have no room, the bar says where you are.
private struct TourTop: View { let m: Machine, names: Bool
    var body: some View { let now = Int(mf_show_chapter(Int32(m.tour)))
        HStack(spacing: 8) {
            ZStack(alignment: .topLeading) {
                HStack(spacing: 6) { ForEach(0..<Machine.chapters, id: \.self) { c in chapter(c, now) } }
                if !names { Text(whose(m, m.tour)).small().lineLimit(1).minimumScaleFactor(0.8).padding(.top, 6).allowsHitTesting(false).accessibilityHidden(true) }
            }
            IconPress(icon: "xmark", name: "Close", side: 44) { m.leaveTour() }
        }.frame(height: 44)
    }
    private func chapter(_ c: Int, _ now: Int) -> some View { _ = m.shown.index; let name = m.text(MF_SHOW_CHAPTER, Double(mf_show_first(Int32(c))))
        return Button { m.chapter(c) } label: { ZStack(alignment: .leading) { Color.clear
            if names { Text(name).font(.custom("Barlow-SemiBold", size: 13.5)).foregroundStyle(c == now ? C.chalk : C.quiet).lineLimit(1).minimumScaleFactor(0.8).padding(.bottom, 7) }
            VStack { Spacer(minLength: 0); TourBar(m: m, chapter: c).frame(height: 4).padding(.bottom, 5) } } }
            .buttonStyle(Quiet()).accessibilityLabel("Chapter \(c + 1), \(name)").accessibilityAddTraits(c == now ? .isSelected : [])
    }
}
@MainActor private func whose(_ m: Machine, _ i: Int) -> String { _ = m.shown.index; return m.text(MF_SHOW_SMALL, Double(i)) }
private struct TourBar: View { let m: Machine, chapter: Int
    var body: some View { let beat = m.beat, full = seen; Canvas { g, s in _ = beat; let r = s.height / 2; g.fill(Path(roundedRect: CGRect(origin: .zero, size: s), cornerRadius: r), with: .color(C.iron3)); if full > 0 { g.fill(Path(roundedRect: CGRect(x: 0, y: 0, width: s.width * full, height: s.height), cornerRadius: r), with: .color(C.chalk)) } }.accessibilityHidden(true) }
    private var seen: Double { let now = Int(mf_show_chapter(Int32(m.tour))); if chapter != now { return chapter < now ? 1 : 0 }
        let from = Int(mf_show_first(Int32(chapter))), next = Int(mf_show_first(Int32(chapter + 1))), over: Double = m.turns ? min(1, max(0, Double(m[MF_SHOW_OVER]))) : 1; return (Double(m.tour - from) + over) / Double(next - from) }
}
/// Every page's words lie on one place, so nothing moves when one follows the other. So do the text and what its terms mean.
private struct TourWords: View { let m: Machine, flat: Bool, about: Bool
    var body: some View { let _ = m.settings, _ = m.shown.index; ZStack(alignment: .topLeading) { ForEach(0..<Machine.pages, id: \.self) { i in let now = i == m.tour
        TourPage(m: m, i: i, now: now, open: now ? m.word : -1, bare: now && i == Machine.live && !m.canFlip, flat: flat, about: about).opacity(now ? 1 : 0).allowsHitTesting(now).accessibilityHidden(!now)
    } }.frame(maxWidth: .infinity, alignment: .leading) }
}
private struct TourPage: View { let m: Machine, i: Int, now: Bool, open: Int, bare: Bool, flat: Bool, about: Bool
    private var size: CGFloat { flat ? 14 : 15 }
    private var terms: [(String, String)] { m.text(MF_SHOW_TERMS, Double(i)).split(separator: "\n").compactMap { l in let p = l.split(separator: "|", maxSplits: 1); return p.count == 2 ? (String(p[0]), String(p[1])) : nil } }
    var body: some View { let all = terms
        VStack(alignment: .leading, spacing: 0) {
            if about { Text(whose(m, i)).small().lineLimit(1) }
            Text(m.text(MF_SHOW_HEAD, Double(i))).modifier(Face(name: "Barlow-SemiBold", size: flat ? 20 : 26, color: C.chalk, fixed: false)).padding(.top, flat ? 2 : 0).padding(.bottom, 4).accessibilityAddTraits(.isHeader)
            ZStack(alignment: .topLeading) {
                Text(written(m.text(bare ? MF_SHOW_OTHER : MF_SHOW_TEXT, Double(i)))).modifier(Face(name: "Barlow-Regular", size: size, color: C.soft, fixed: false)).tint(C.chalk).opacity(open < 0 ? 1 : 0).allowsHitTesting(open < 0).accessibilityHidden(open >= 0)
                    .environment(\.openURL, OpenURLAction { u in if let k = Int(u.absoluteString.dropFirst(5)) { m.open(word: k) }; return .handled })
                ForEach(all.indices, id: \.self) { k in term(all[k].0, all[k].1, k == open) }
            }
        }.fixedSize(horizontal: false, vertical: true).frame(maxWidth: .infinity, alignment: .leading)
    }
    /// The [terms] of a text are links to what they mean.
    private func written(_ t: String) -> AttributedString {
        var o = AttributedString(), k = 0
        for (n, part) in t.split(omittingEmptySubsequences: false, whereSeparator: { $0 == "[" || $0 == "]" }).enumerated() {
            var p = AttributedString(String(part)); if n % 2 == 1 { p.swiftUI.font = .custom("Barlow-SemiBold", size: size); p.swiftUI.foregroundColor = C.chalk; p.swiftUI.underlineStyle = .single; p.link = URL(string: "term:\(k)"); k += 1 }; o.append(p)
        }
        return o
    }
    private func term(_ name: String, _ means: String, _ on: Bool) -> some View {
        Button { m.open(word: -1) } label: {
            VStack(alignment: .leading, spacing: 0) { Text(name.prefix(1).uppercased() + name.dropFirst()).modifier(Face(name: "Barlow-SemiBold", size: size, color: C.chalk, fixed: false)); Text(means).modifier(Face(name: "Barlow-Regular", size: size, color: C.soft, fixed: false)) }
                .multilineTextAlignment(.leading).padding(.leading, 12).padding(.trailing, 26).frame(maxWidth: .infinity, alignment: .leading)
                .overlay(alignment: .leading) { C.chalk.frame(width: 2).padding(.vertical, 3) }.overlay(alignment: .topTrailing) { Image(systemName: "xmark").font(.system(size: 13, weight: .medium)).foregroundStyle(C.quiet).padding(4) }
        }.buttonStyle(Quiet()).opacity(on ? 1 : 0).allowsHitTesting(on).accessibilityHidden(!on).accessibilityElement(children: .combine).accessibilityHint("Back to the text")
    }
}
/// What you can try on this page. It has its place on every page, or the engine would change its size from one to the next.
private struct TourTries: View { let m: Machine, flat: Bool
    var body: some View { let i = m.tour, pedal = mf_show_pedal(Int32(i)) == 1, slides = Int(mf_show_slides(Int32(i))), flips = m.canFlip && !m.text(MF_SHOW_OFF, Double(i)).isEmpty
        HStack(spacing: 8) {
            if pedal { HoldButton(text: "Hold the gas", height: 48) { m.press(0, $0 ? 1 : 0) } }
            if slides > 0 { TourSlide(m: m, clock: slides == 1).layoutPriority(1) }
            if flips { Plain(text: m.text(m.flipped ? MF_SHOW_ON : MF_SHOW_OFF, Double(i)), pad: 8) { m.flip(!m.flipped) } }
            if i == 0 && m.left > 1 { Plain(text: "Go on: " + m.text(MF_SHOW_HEAD, Double(m.left)), pad: 12) { m.turn(to: m.left) } } else if pedal && !flips { Color.clear.frame(height: 1) }
        }.frame(maxWidth: 460, minHeight: 56, alignment: .leading).frame(maxWidth: .infinity, alignment: .leading)
    }
}
private struct TourSlide: View { let m: Machine, clock: Bool
    var body: some View { let _ = m.beat, v = m.slide >= 0 ? m.slide : min(1, max(0, Double(m[MF_SHOW_SLID])))
        VStack(spacing: 0) { Slide(value: v, name: clock ? "Speed of the clock" : "How far the parts are taken apart") { m.setSlide($0) }.frame(height: 32); HStack { Text(m.text(MF_SHOW_FROM, Double(m.tour))).small(C.soft); Spacer(minLength: 4); Text(m.text(MF_SHOW_TO, Double(m.tour))).small(C.soft) }.lineLimit(1).accessibilityHidden(true) }.frame(minWidth: 130)
    }
}
/// Back, Next and what is between them have one place on every page.
private struct TourButtons: View { let m: Machine, room: CGFloat
    var body: some View { let at = m.tour, narrow = room < 300, leave = m.text(MF_SHOW_LEAVE, Double(at))
        HStack(spacing: 6) {
            Plain(text: at > 0 ? "Back" : m.store.toured ? "Close" : "Skip", pad: 8) { m.backward() }.frame(width: narrow ? 62 : 88)
            ZStack { Color.clear.frame(height: 1); if mf_show_pauses(Int32(at)) == 1 { TourHold(m: m) } else if !leave.isEmpty && room >= 385 { Plain(text: leave, pad: 8) { m.leaveTour(at: at == Machine.live ? Machine.boost : at) }.frame(maxWidth: 124) } }      // where it has no room, the cross does the same
            Plain(text: at == 0 && m.left > 1 ? "From the start" : m.text(MF_SHOW_BUTTON, Double(at)), on: true, pad: 8) { m.onward() }.frame(width: narrow ? 118 : 148)
        }
    }
}
/// Holds sound and picture still, and shows how much of the page is over.
private struct TourHold: View { let m: Machine
    var body: some View { Button { m.setStill(!m.still) } label: { TourRing(m: m).overlay { Image(systemName: m.still ? "play.fill" : "pause.fill").font(.system(size: 17)).foregroundStyle(C.chalk) }.frame(width: 44, height: 44) }.buttonStyle(Quiet()).accessibilityLabel(m.still ? "Go on" : "Pause") }
}
private struct TourRing: View { let m: Machine
    var body: some View { let _ = m.beat, over = min(1, max(0, Double(m[MF_SHOW_OVER]))); ZStack { Circle().stroke(C.line2, lineWidth: 3); Circle().trim(from: 0, to: over).stroke(C.chalk, lineWidth: 3).rotationEffect(.degrees(-90)) }.padding(1.5) }
}
