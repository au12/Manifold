import SwiftUI

/// Every engine, to look through or to search.
struct GarageScreen: View { let m: Machine; @State private var text = ""; @State private var family = ""; @State private var built: Set<String> = []; @FocusState private var typing: Bool
    private static let starred = "*"
    private var found: [Car] { m.garage.find(text).filter { family.isEmpty || $0.family == family || family == Self.starred && m.favorites.contains($0.id) } }
    var body: some View { let found = found, none = family == Self.starred && text.isEmpty
        VStack(spacing: 0) {
            HStack(spacing: 8) {
                HStack(spacing: 9) { Image(systemName: "magnifyingglass").foregroundStyle(C.quiet); TextField("", text: $text, prompt: Text("Search \(m.garage.cars.count) engines").foregroundStyle(C.quiet)).item().focused($typing).autocorrectionDisabled().textInputAutocapitalization(.never).submitLabel(.search).accessibilityLabel("Search"); if !text.isEmpty { Button { text = "" } label: { Image(systemName: "xmark.circle.fill").foregroundStyle(C.quiet).frame(width: 32, height: 40) }.accessibilityLabel("Clear") } }
                    .padding(.horizontal, 13).frame(height: 48).background(C.iron, in: RoundedRectangle(cornerRadius: 12)).overlay(RoundedRectangle(cornerRadius: 12).strokeBorder(C.line, lineWidth: 1))
                IconPress(icon: "shuffle", name: "Surprise me") { m.surprise() }; IconPress(icon: "xmark", name: "Back to the engine") { m.page = .drive }
            }.padding(.horizontal, 14).padding(.vertical, 8)
            ScrollView(.horizontal, showsIndicators: false) { HStack(spacing: 8) { Chip(text: "All", on: family.isEmpty) { family = "" }; Chip(text: "Favorites", on: family == Self.starred) { family = Self.starred }; ForEach(m.garage.families, id: \.self) { f in Chip(text: f, on: family == f) { family = f } } }.padding(.horizontal, 14) }.padding(.bottom, 8)
            if found.isEmpty { VStack(spacing: 6) { Text(none ? "No favorites yet" : "No engine matches").head(); Text(none ? "Tap the star on an engine to keep it here." : "Try a maker, a layout such as V8, or a code such as 2JZ.").words().multilineTextAlignment(.center) }.padding(.horizontal, 30).padding(.top, 60); Spacer() }
            else { ScrollViewReader { at in ScrollView { LazyVGrid(columns: [GridItem(.adaptive(minimum: 148), spacing: 10)], alignment: .leading, spacing: 10) { ForEach(m.garage.families, id: \.self) { f in let own = found.filter { $0.family == f }; if !own.isEmpty { SwiftUI.Section { ForEach(own) { c in CarCard(m: m, c: c, built: built.contains(c.id)).id(c.id) } } header: { VStack(alignment: .leading, spacing: 2) { Text(f).group(); Text(m.garage.range(own)).small(C.soft) }.padding(.top, 20).padding(.bottom, 4).accessibilityElement(children: .combine).accessibilityAddTraits(.isHeader) } } } }.padding(.horizontal, 14).padding(.bottom, 20) }
                .scrollDismissesKeyboard(.immediately).onAppear { at.scrollTo(m.car.id, anchor: .center) }
                .task { try? await Task.sleep(nanoseconds: 40_000_000); if !Task.isCancelled { at.scrollTo(m.car.id, anchor: .center) } } } }      // the first call can come before the list has its size, and then nothing moves
        }.background(C.floor.ignoresSafeArea()).onAppear { built = m.store.builds(m.garage.cars) } }
}
private struct CarCard: View { let m: Machine, c: Car, built: Bool
    var body: some View { let on = c.id == m.car.id, starred = m.favorites.contains(c.id)
        ZStack(alignment: .topTrailing) {
            Button { m.buzz.click(); m.choose(c) } label: { VStack(alignment: .leading, spacing: 2) { Portrait(id: c.id).padding(EdgeInsets(top: 26, leading: 4, bottom: 8, trailing: 4)); Text(c.short).item().lineLimit(2); Text(c.facts).label(on ? C.soft : C.quiet).lineLimit(2) }.padding(EdgeInsets(top: 0, leading: 14, bottom: 13, trailing: 14)).frame(maxWidth: .infinity, alignment: .leading)
                .background(on ? C.iron3 : C.iron, in: RoundedRectangle(cornerRadius: 16)).overlay(RoundedRectangle(cornerRadius: 16).strokeBorder(on ? C.chalk : C.line, lineWidth: on ? 2 : 1)) }.buttonStyle(Quiet()).accessibilityLabel(c.name).accessibilityAddTraits(on ? .isSelected : [])
            if c.modded { Text("Modded").label(C.chalk).padding(.horizontal, 8).padding(.vertical, 3).overlay(RoundedRectangle(cornerRadius: 8).strokeBorder(C.line, lineWidth: 1)).padding(10).frame(maxWidth: .infinity, alignment: .leading).allowsHitTesting(false) }
            else if built { Image(systemName: "wrench.fill").font(.system(size: 13)).foregroundStyle(C.soft).padding(13).frame(maxWidth: .infinity, alignment: .leading).allowsHitTesting(false).accessibilityLabel("Changed from stock") }
            Button { m.favorite(c) } label: { Image(systemName: starred ? "star.fill" : "star").font(.system(size: 17)).foregroundStyle(starred ? C.chalk : C.quiet).frame(width: 46, height: 46) }.buttonStyle(Quiet()).accessibilityLabel(starred ? "Not a favorite any more" : "Add to favorites")
        } }
}

/// Exhaust and tune. The exhaust side shows the pipes from below while you change them, and the gas stays within reach.
struct BuildPanel: View { let m: Machine; @State private var tab = 0
    var body: some View { let c = m.car, changed = c.changes(m.build) > 0
        VStack(spacing: 0) {
            HStack(spacing: 8) { Segments(options: [(0, "Exhaust"), (1, "Engine")], chosen: tab, height: 48) { m.buzz.click(); tab = $0 }; if changed { IconPress(icon: "arrow.counterclockwise", name: "Back to stock") { m.reset() } } else if m.before != nil { IconPress(icon: "arrow.uturn.backward", name: "Bring your build back") { m.unreset() } }; IconPress(icon: "xmark", name: "Done") { m.open(.build) } }.padding(EdgeInsets(top: 10, leading: 12, bottom: 6, trailing: 12))
            VStack(alignment: .leading, spacing: 1) { Text(m.power.isEmpty ? " " : m.power).item().lineLimit(1).minimumScaleFactor(0.7); Text(m.loud.isEmpty ? " " : m.loud).small().lineLimit(1).minimumScaleFactor(0.7) }.frame(maxWidth: .infinity, alignment: .leading).padding(.horizontal, 14).padding(.vertical, 2)
            if tab == 0 { Instrument(m, MF_STRIP).frame(height: 58).padding(.horizontal, 12) }
            ScrollView { VStack(alignment: .leading, spacing: 0) {
                let kits = tab == 0 ? c.presets : c.maps, chosen = kits.firstIndex { $0.fits(m.build) }
                Shelf(chosen: chosen) { ForEach(Array(kits.enumerated()), id: \.offset) { i, k in Group { if tab == 0 { Chip(text: k.name, on: i == chosen) { m.fit(k) } } else { Choice(name: k.name, text: k.text, on: i == chosen) { m.fit(k) } } }.id(i) } }.padding(.vertical, 6)
                if tab == 1 { Text("Power, against stock (dashed)").small().padding(EdgeInsets(top: 12, leading: 14, bottom: 6, trailing: 14)); let runs = m.dynoRuns; Canvas { g, s in _ = runs; Pen.ink(g, s, m.core, MF_DYNO_SHEET) }.id(runs).frame(height: 130).padding(.horizontal, 14) }
                ForEach(Array((tab == 0 ? c.exhaust : c.tune).filter { $0.shown(m.build) }.enumerated()), id: \.element.title) { _, s in SectionRows(m: m, s: s) }
            }.padding(.bottom, 14) }.id(tab)      // each side starts at its own top
            HStack(spacing: 8) { if m.on { RevBar(text: "Hold to rev") { m.press(0, $0) } } else { Plain(text: "Start the engine", height: 56) { m.ignition() } }; if changed { HoldButton(text: m.stock ? "Stock" : "Hold for stock") { m.compare($0) }.frame(width: 132) } }.padding(.horizontal, 12).padding(.vertical, 8)
        }.background(C.iron, in: UnevenRoundedRectangle(topLeadingRadius: 22, topTrailingRadius: 22)).background(alignment: .bottom) { C.iron.frame(height: 60).offset(y: 50).ignoresSafeArea() }
        .task(id: m.build) { try? await Task.sleep(nanoseconds: 450_000_000); if !Task.isCancelled { m.settled() } }
        .onChange(of: tab) { _, t in m.look(t == 0 ? 1 : 0); m.point(0) }.onDisappear { m.lift() } }
}
/// A row to swipe through. It opens with the chosen one in the middle. After that it moves only if the chosen one isn't wholly in view, and as little as it can.
private struct Shelf<Inside: View>: View { let chosen: Int?; @ViewBuilder let inside: Inside
    var body: some View { ScrollViewReader { at in
        ScrollView(.horizontal, showsIndicators: false) { HStack(spacing: 8) { inside }.fixedSize(horizontal: false, vertical: true).padding(.horizontal, 14) }
            .onAppear { if let chosen { at.scrollTo(chosen, anchor: .center) } }
            .task { try? await Task.sleep(nanoseconds: 40_000_000); if !Task.isCancelled, let chosen { at.scrollTo(chosen, anchor: .center) } }      // the first call can come before the row has its size, and then nothing moves
            .onChange(of: chosen) { _, now in if let now { withAnimation(.easeOut(duration: 0.2)) { at.scrollTo(now) } } }
    } }
}
private struct Choice: View { let name: String, text: String, on: Bool; let go: () -> Void
    var body: some View { Button(action: go) { VStack(alignment: .leading, spacing: 2) { Text(name).item(on ? C.floor : C.chalk); if !text.isEmpty { Text(text).small(on ? C.iron3 : C.quiet).multilineTextAlignment(.leading).fixedSize(horizontal: false, vertical: true) } }.padding(.horizontal, 12).padding(.vertical, 10).frame(width: 168, alignment: .leading).frame(minHeight: 74, maxHeight: .infinity, alignment: .topLeading) }.buttonStyle(PressStyle(on: on)).accessibilityAddTraits(on ? .isSelected : []) }
}
private struct SectionRows: View { let m: Machine, s: Section
    var body: some View { VStack(alignment: .leading, spacing: 0) { Text(s.title).strong().padding(.horizontal, 14).padding(.bottom, 6); ForEach(Array(s.rows.filter { $0.shown(m.build) }.enumerated()), id: \.element.label) { _, r in row(r) } }.padding(.top, 16) }
    private func set(_ id: Int, _ v: Double) { m.point(s.point); m.change(id, v) }
    @ViewBuilder private func row(_ r: Tweak) -> some View { let v = m.build[r.id]
        switch r.kind {
        case "pick": Shelf(chosen: r.options.firstIndex { $0.v == v }) { ForEach(Array(r.options.enumerated()), id: \.offset) { i, o in Choice(name: o.name, text: o.text, on: v == o.v) { m.buzz.click(); set(r.id, o.v) }.id(i) } }
        case "seg": VStack(alignment: .leading, spacing: 5) { if r.label != s.title { Text(r.label).item() }; Segments(options: r.options.map { ($0.v, $0.name) }, chosen: v) { m.buzz.click(); set(r.id, $0) }; if !r.hint.isEmpty { Text(r.hint).small() } }.padding(.horizontal, 14).padding(.vertical, 4)
        case "flip": HStack(spacing: 12) { VStack(alignment: .leading, spacing: 1) { Text(r.label).item(); if !r.hint.isEmpty { Text(r.hint).small() } }.frame(maxWidth: .infinity, alignment: .leading); Flip(name: r.label, on: v > 0) { m.buzz.click(); set(r.id, $0 ? r.on : 0) } }.padding(.horizontal, 14).padding(.vertical, 9)
        default: let span = r.max - r.min, stock = m.car.stock[r.id]
            VStack(alignment: .leading, spacing: 0) { HStack { Text(r.label).item(); Spacer(); Text(m.text(Int(MF_VALUE) + r.id, v)).item(abs(v - stock) > 1e-6 ? C.chalk : C.quiet) }
                // It holds for a moment at the factory's value, so you can always find the way back.
                Slide(value: (v - r.min) / span, name: r.label) { x in var n = r.min + x * span; if r.step > 0 { n = (n / r.step).rounded() * r.step }; if abs(n - stock) < span * 0.018 { n = stock; if v != stock { m.buzz.tick() } }; set(r.id, n) }
                if !r.hint.isEmpty { Text(r.hint).small() } }.padding(.horizontal, 14).padding(.vertical, 6)
        } }
}
