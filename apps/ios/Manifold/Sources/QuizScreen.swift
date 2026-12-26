import SwiftUI

private let modes: [(icon: String, name: String, text: String)] = [("calendar", "Today's five", "The same five for everyone, new every day"), ("music.note", "Easy ten", "Engines that sound nothing alike"), ("waveform", "Hard ten", "Close relatives"), ("infinity", "Endless", "Until you miss one")]

/// Guess the engine by ear: a fingerprint of its sound, six names, and a bar to rev it.
struct QuizScreen: View { let m: Machine, stage: Stage, share: ([Any]) -> Void; var body: some View { switch m.asked { case 0: Menu(m: m); case 1, 2: Question(m: m, stage: stage); default: Result(m: m, share: share) } } }

private struct Top<End: View>: View { let m: Machine, title: String, back: () -> Void; @ViewBuilder let end: End
    var body: some View { HStack(spacing: 12) { IconPress(icon: m.asked == 0 ? "xmark" : "chevron.left", name: m.asked == 0 ? "Back to the engine" : "Leave this round", go: back); Text(title).head().lineLimit(1); Spacer(); end }.padding(.horizontal, 14).padding(.vertical, 8) }
}
private struct Menu: View { let m: Machine
    var body: some View { GeometryReader { g in let flat = g.size.flat, column = GridItem(.flexible(), spacing: 12); VStack(spacing: 0) { Top(m: m, title: "Guess the engine", back: { m.quizLeave(true) }) { EmptyView() }
        ScrollView { VStack(alignment: .leading, spacing: 12) { Text("You hear an engine and see the shape of its sound. Rev it, listen to how evenly it fires, and pick one of six. Headphones help.").words().padding(.bottom, 6)
            // On its side there is room for two next to each other, and then all four are in view.
            LazyVGrid(columns: flat ? [column, column] : [column], spacing: 12) { ForEach(modes.indices, id: \.self) { mode($0) } }
        }.frame(maxWidth: flat ? 760 : 520).padding(.horizontal, 16).padding(.vertical, 8).frame(maxWidth: .infinity) } } }.background(C.floor.ignoresSafeArea()) }
    private func mode(_ i: Int) -> some View { let q = modes[i], played = i == 0 && m.store.daily?.day == m.today() ? m.store.daily?.marks : nil, best = m.store.best(i)
        return Button { if played != nil { m.say("You have played today's five. A new set comes tomorrow") } else { m.quizBegin(i) } } label: { HStack(spacing: 16) { Image(systemName: q.icon).font(.system(size: 24)).foregroundStyle(C.chalk).frame(width: 30); VStack(alignment: .leading, spacing: 1) { Text(q.name).head(); Text(played.map { "Played today: \($0.filter { $0 != "n" }.count) of \($0.count)" } ?? q.text).small(C.soft).multilineTextAlignment(.leading) }; Spacer(minLength: 4); if best > 0 { Text("Best \(best)").label() } }.padding(16) }.buttonStyle(PressStyle(radius: 16)) }
}
/// How an answer went: right is a full dot, with a hint a dot with a hole, wrong only a ring. So it doesn't take colours to read them.
private struct Went: View { let mark: Character?, side: CGFloat; var yet = C.line2
    var body: some View { Group {
        if mark == "y" { Circle().fill(C.good) } else if mark == "h" { Circle().strokeBorder(C.warn, lineWidth: side * 0.32) } else if mark == "n" { Circle().strokeBorder(C.red, lineWidth: side * 0.14) } else { Circle().fill(yet) }
    }.frame(width: side, height: side) }
}
/// The same for those who listen to the screen.
func tally(_ marks: String) -> String { func n(_ c: Character) -> Int { marks.filter { $0 == c }.count }; return "\(n("y")) right, \(n("h")) with a hint, \(n("n")) wrong" }

private struct Question: View { let m: Machine, stage: Stage
    var body: some View { GeometryReader { g in let flat = g.size.flat, told = m.asked == 2
        VStack(spacing: 0) {
            Top(m: m, title: m.ear(MQ_SIZE) > 10 ? "In a row: \(m.ear(MQ_RIGHT))" : "\(m.ear(MQ_AT) + 1) of \(m.ear(MQ_SIZE))", back: { m.quizLeave(false) }) { marks; Text(commas(Double(m.ear(MQ_SCORE)))).number(26) }.below(stage)
            if flat { HStack(alignment: .bottom, spacing: 0) { Group { if told { Color.clear } else { Instrument(m, MF_FINGERPRINT).aspectRatio(1, contentMode: .fit).padding(.bottom, 10) } }.frame(maxWidth: .infinity, maxHeight: .infinity); ScrollView { Sheet(m: m, told: told, flat: true) }.scrollBounceBehavior(.basedOnSize).frame(width: g.size.width * 0.56).beside(stage) } }
            else { Group { if told { Color.clear } else { Instrument(m, MF_FINGERPRINT).padding(16) } }.frame(maxWidth: .infinity, maxHeight: .infinity).allowsHitTesting(false); Sheet(m: m, told: told, flat: false).above(stage) }
        } } }
    @ViewBuilder private var marks: some View { if m.ear(MQ_SIZE) <= 10 { let all = m.text(MF_QUIZ_MARKS), t = Array(all), now = m.ear(MQ_AT)
        HStack(spacing: 6) { ForEach(0..<max(0, m.ear(MQ_SIZE)), id: \.self) { i in Went(mark: i < t.count ? t[i] : nil, side: 9, yet: i == now ? C.chalk : C.line2) } }.accessibilityElement(children: .ignore).accessibilityLabel(tally(all)) } }
}
private struct Sheet: View { let m: Machine, told: Bool, flat: Bool
    var body: some View { let a = m.garage.cars[m.ear(MQ_ANSWER)], right = m.ear(MQ_PICKED) == a.index, points = m.ear(MQ_POINTS), said = m.ear(MQ_PICKED)
        VStack(spacing: 10) {
            if told { Card { VStack(alignment: .leading, spacing: 2) { Text(right ? (points > 130 ? "Right, and quick. \(points) points" : "Right. \(points) points") : "Not this time. You said \(m.garage.cars.indices.contains(said) ? m.garage.cars[said].short : "nothing")").item(right ? C.good : C.warn); Text(a.name).title().padding(.top, 4); Text(a.facts).small(); Text(a.note.isEmpty ? a.blurb : a.note).words().padding(.top, 6) }.padding(16) } }
            else { let hint = m.text(MF_QUIZ_HINT); Text(hint.isEmpty ? "Which engine is this?" : hint).item().multilineTextAlignment(.center)
                VStack(spacing: 8) { ForEach([0, 2, 4], id: \.self) { r in HStack(spacing: 8) { ForEach(r..<r + 2, id: \.self) { i in let c = m.garage.cars[m.ear(Int(MQ_OPTION) + i)]; Button { m.quizAnswer(c.index) } label: { Text(c.short).font(.custom("Barlow-Medium", size: 15)).foregroundStyle(C.chalk).multilineTextAlignment(.center).lineLimit(2).minimumScaleFactor(0.8).padding(.horizontal, 8).frame(maxWidth: .infinity).frame(height: flat ? 46 : 58) }.buttonStyle(PressStyle()) } } } } }
            HStack(spacing: 8) { RevBar(text: "Hold to rev") { m.quizRev($0) }
                if told { Plain(text: m.ear(MQ_LAST) == 1 ? "Finish" : "Next", on: true, height: 56) { m.quizNext() }.frame(width: 120) }
                else { Button { m.quizReplay() } label: { Image(systemName: "arrow.counterclockwise").font(.system(size: 18, weight: .medium)).foregroundStyle(C.chalk).frame(width: 56, height: 56) }.buttonStyle(PressStyle()).accessibilityLabel("Play it again"); if m.ear(MQ_HINTED) == 0 { Plain(text: "Hint", height: 56) { m.quizHint() }.frame(width: 78) } } }
        }.frame(maxWidth: 560).padding(.horizontal, 14).padding(.bottom, 10) }
}
private struct Result: View { let m: Machine, share: ([Any]) -> Void
    var body: some View { GeometryReader { g in ScrollView { Group {
        if g.size.flat { HStack(spacing: 40) { went; buttons } } else { VStack(spacing: 6) { went; buttons } }
    }.padding(24).frame(maxWidth: .infinity, minHeight: g.size.height) } }.background(C.floor.ignoresSafeArea()) }
    private var went: some View { let marks = m.text(MF_QUIZ_MARKS)
        return VStack(spacing: 6) {
            Text(modes[m.quizMode].name).strong(C.soft); Text("\(m.ear(MQ_RIGHT)) of \(marks.count)").number(84); Text("\(commas(Double(m.ear(MQ_SCORE)))) points" + (m.best ? ", your best yet" : "")).head(m.best ? C.good : C.chalk); Text(m.text(MF_QUIZ_VERDICT)).words()
            if marks.count <= 10 { HStack(spacing: 8) { ForEach(Array(marks.enumerated()), id: \.offset) { _, c in Went(mark: c, side: 22) } }.accessibilityElement(children: .ignore).accessibilityLabel(tally(marks)).padding(.vertical, 20) } else { Spacer().frame(height: 24) }
        } }
    private var buttons: some View { let mode = m.quizMode
        return VStack(spacing: 10) { Plain(text: "Share the result", on: true, icon: "square.and.arrow.up") { share([m.text(MF_QUIZ_SHARE)]) }; Plain(text: mode == 0 ? "Play another round" : "Play again") { m.quizBegin(mode == 0 ? 1 : mode) }; Plain(text: "Back to the engine") { m.quizLeave(true) } }.frame(maxWidth: 320) }
}
