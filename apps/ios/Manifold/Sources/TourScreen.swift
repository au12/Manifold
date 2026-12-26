import SwiftUI

/// The walk through the simulation. core/show.hpp draws it and has the words. As Tour.kt, and as tour.js on the web.
struct TourScreen: View { let m: Machine
    var body: some View { GeometryReader { g in
        let flat = g.size.flat, beside = g.size.width > g.size.height, side: CGFloat = beside && !flat ? 32 : 16
        Group {
            if beside { HStack(spacing: flat ? 14 : 40) { picture
                ZStack(alignment: .topTrailing) {
                    VStack(spacing: flat ? 8 : 24) { TourWords(m: m, flat: flat); TourButtons(m: m, dots: !flat) }.frame(maxHeight: .infinity)
                    close
                }.frame(width: min(440, max(236, g.size.width * 0.34))) } }
            else { VStack(spacing: 12) { picture; ZStack(alignment: .topTrailing) { TourWords(m: m, flat: false); close }.frame(maxWidth: 620); TourButtons(m: m, dots: true).frame(maxWidth: 620) } }
        }.padding(.horizontal, side).padding(.vertical, flat ? 8 : 14)
    }.background(C.floor.ignoresSafeArea()) }
    private var picture: some View { Instrument(m, MF_SHOW).frame(maxWidth: .infinity, maxHeight: .infinity).clipped().contentShape(Rectangle()).gesture(DragGesture(minimumDistance: 20).onEnded { d in if abs(d.translation.width) > 48 { m.turn(to: m.tour + (d.translation.width < 0 ? 1 : -1)) } }) }
    private var close: some View { IconPress(icon: "xmark", name: "Close") { m.leaveTour() }.scaleEffect(0.84, anchor: .topTrailing) }
}
/// Every page's words lie on one place, so nothing moves when one follows the other.
private struct TourWords: View { let m: Machine, flat: Bool
    var body: some View { ZStack(alignment: .topLeading) { ForEach(0..<Machine.pages, id: \.self) { i in let now = i == m.tour, pedal = mf_show_pedal(Int32(i)) == 1, has = !m.text(MF_SHOW_OFF, Double(i)).isEmpty, small = m.text(MF_SHOW_SMALL, Double(i))
        VStack(alignment: .leading, spacing: 0) {
            Text(small.isEmpty ? m.text(MF_SHOW_ENGINE, Double(i)) : small).small().lineLimit(1).padding(.trailing, 48)
            Text(m.text(MF_SHOW_HEAD, Double(i))).modifier(Face(name: "Barlow-SemiBold", size: flat ? 21 : 26, color: C.chalk, fixed: false)).padding(.trailing, i == 0 && !flat ? 44 : 0).padding(.bottom, 4).accessibilityAddTraits(.isHeader)
            Text(m.text(i == Machine.live && now && !m.canFlip ? MF_SHOW_OTHER : MF_SHOW_TEXT, Double(i))).modifier(Face(name: "Barlow-Regular", size: flat ? 13.5 : 15, color: C.soft, fixed: false))
            if pedal || has { HStack(spacing: 8) { if pedal { HoldButton(text: "Hold the gas") { m.press(0, $0 ? 1 : 0) } }; if has && (m.canFlip || !now) { Plain(text: m.text(m.flipped ? MF_SHOW_ON : MF_SHOW_OFF, Double(i)), height: 56) { m.flip(!m.flipped) }.fixedSize() } }.frame(maxWidth: 380, alignment: .leading).padding(.top, flat ? 4 : 10) }
        }.fixedSize(horizontal: false, vertical: true).frame(maxWidth: .infinity, alignment: .leading).opacity(now ? 1 : 0).allowsHitTesting(now).accessibilityHidden(!now)
    } } }
}
private struct TourButtons: View { let m: Machine, dots: Bool
    var body: some View { let at = m.tour
        HStack(spacing: 0) { Plain(text: at == 0 ? "Skip" : "Back") { if at == 0 { m.leaveTour() } else { m.turn(to: at - 1) } }.fixedSize(); Spacer(minLength: 8)
            if at == Machine.live && dots { Plain(text: m.text(MF_SHOW_LEAVE, Double(at))) { m.leaveTour() }.fixedSize(); Spacer(minLength: 8) }
            else if dots { HStack(spacing: 5) { ForEach(at < Machine.live ? 0..<Machine.boost : Machine.boost..<Machine.pages, id: \.self) { i in Circle().fill(i == at ? C.chalk : C.line2).frame(width: 7, height: 7) } }.accessibilityHidden(true); Spacer(minLength: 8) }
            Plain(text: m.text(MF_SHOW_BUTTON, Double(at)), on: true) { if at == Machine.pages - 1 { m.leaveTour() } else { m.turn(to: at + 1) } }.fixedSize() } }
}
