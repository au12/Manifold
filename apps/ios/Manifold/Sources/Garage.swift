import Foundation

/// The engines and everything the garage can change, read from phone.json, which is made from core/garage.hpp.
/// The same as Garage.kt.
struct Option { let v: Double; let name: String; let text: String }
typealias Hide = [(id: Int, values: [Double])]

/// One row of the garage. It changes the build's number `id`.
struct Tweak { let kind: String; let id: Int; let label: String; let hint: String; let min: Double; let max: Double; let step: Double; let on: Double; let options: [Option]; let hide: Hide
    func shown(_ b: [Double]) -> Bool { !hide.contains { $0.values.contains(b[$0.id]) } }
}
/// `point` says which pipes to outline in the drawing while this section is being used, as bits.
struct Section { let title: String; let rows: [Tweak]; let point: Int; let hide: Hide
    func shown(_ b: [Double]) -> Bool { !hide.contains { $0.values.contains(b[$0.id]) } && rows.contains { $0.shown(b) } }
}
struct Kit { let name: String; let text: String; let set: [(id: Int, v: Double)]
    func fits(_ b: [Double]) -> Bool { set.allSatisfy { abs(b[$0.id] - $0.v) < 1e-6 } }
    func onto(_ b: [Double]) -> [Double] { var n = b; for (id, v) in set { n[id] = v }; return n }
}

final class Car: Identifiable {
    let index: Int, id: String, name: String, short: String, code: String, blurb: String, note: String, family: String, layout: String, words: String, order: String
    let hp: Int, redline: Int, gears: Int, liters: Double, turbo: Bool, modded: Bool, stock: [Double], own: [Double], presets: [Kit], maps: [Kit], exhaust: [Section], tune: [Section]

    init(_ i: Int, _ o: [String: Any]) {
        func s(_ k: String) -> String { o[k] as? String ?? "" }; func n(_ k: String) -> Double { (o[k] as? NSNumber)?.doubleValue ?? 0 }
        index = i; id = s("id"); name = s("name"); short = s("short"); code = s("code"); blurb = s("blurb"); note = s("note"); family = s("family"); layout = s("layout"); words = s("words"); order = s("order")
        hp = Int(n("hp")); redline = Int(n("redline")); gears = Int(n("gears")); liters = n("liters"); turbo = o["turbo"] as? Bool ?? false
        func build(_ k: String) -> [Double] { var b = [Double](repeating: 0, count: Int(MF_BUILD)); for (id, v) in Car.pairs(o[k]) { b[id] = v }; return b }
        modded = o["modded"] as? Bool ?? false; stock = build("stock"); own = build(modded ? "own" : "stock")      // own: how it comes in the list
        func kits(_ k: String) -> [Kit] { Car.list(o[k]).map { Kit(name: $0["name"] as? String ?? "", text: $0["text"] as? String ?? "", set: Car.pairs($0["set"])) } }
        presets = kits("presets"); maps = kits("maps"); exhaust = Car.list(o["exhaust"]).map(Car.section); tune = Car.list(o["tune"]).map(Car.section)
    }
    /// How many settings of `b` aren't stock.
    func changes(_ b: [Double]) -> Int { (20...59).filter { abs(b[$0] - stock[$0]) > 1e-6 }.count }
    var facts: String { [liters > 0 ? String(format: "%.1f L", liters) : nil, layout, hp > 0 ? "\(commas(Double(hp))) hp" : nil].compactMap { $0?.replacingOccurrences(of: " ", with: "\u{00a0}") }.joined(separator: " · ") }

    private static func list(_ v: Any?) -> [[String: Any]] { v as? [[String: Any]] ?? [] }
    private static func pairs(_ v: Any?) -> [(id: Int, v: Double)] { (v as? [[NSNumber]] ?? []).map { ($0[0].intValue, $0[1].doubleValue) } }
    private static func hides(_ o: [String: Any]) -> Hide { (o["hide"] as? [[Any]] ?? []).compactMap { h in guard let id = h.first as? NSNumber, let v = h.last as? [NSNumber] else { return nil }; return (id.intValue, v.map(\.doubleValue)) } }
    private static func section(_ o: [String: Any]) -> Section {
        Section(title: o["title"] as? String ?? "", rows: list(o["rows"]).map { r in
            func n(_ k: String, _ d: Double) -> Double { (r[k] as? NSNumber)?.doubleValue ?? d }
            return Tweak(kind: r["kind"] as? String ?? "", id: Int(n("id", 0)), label: r["label"] as? String ?? "", hint: r["hint"] as? String ?? "", min: n("min", 0), max: n("max", 1), step: n("step", 0), on: n("on", 1),
                         options: list(r["options"]).map { Option(v: ($0["v"] as? NSNumber)?.doubleValue ?? 0, name: $0["name"] as? String ?? "", text: $0["text"] as? String ?? "") }, hide: hides(r))
        }, point: (o["point"] as? NSNumber)?.intValue ?? 0, hide: hides(o))
    }
}

struct Garage {
    let cars: [Car], families: [String]
    init(_ data: Data) throws {
        guard let o = try JSONSerialization.jsonObject(with: data) as? [String: Any], let all = o["engines"] as? [[String: Any]], !all.isEmpty else { throw CocoaError(.fileReadCorruptFile) }
        cars = all.enumerated().map { Car($0.offset, $0.element) }; var f: [String] = []; for c in cars where !f.contains(c.family) { f.append(c.family) }; families = f
    }
    /// How many there are, and from the smallest to the largest: that is the order they stand in.
    func range(_ own: [Car]) -> String { let sizes = own.filter { $0.liters > 0 }.map { String(format: "%.1f", $0.liters) }, many = own.count == 1 ? "1 engine" : "\(own.count) engines"; guard let a = sizes.first, let b = sizes.last else { return many }; return a == b ? "\(many) · \(a) L" : "\(many) · \(a) to \(b) L" }
    subscript(id: String?) -> Car? { cars.first { $0.id == id } }
    /// Every word typed has to be somewhere in the engine's name, code, maker, layout or years.
    func find(_ text: String) -> [Car] { let words = text.lowercased().split { $0 == " " || $0 == "," }; return cars.filter { c in words.allSatisfy { c.words.contains($0) } } }
}

func commas(_ v: Double) -> String { let f = NumberFormatter(); f.locale = Locale(identifier: "en_US"); f.numberStyle = .decimal; f.maximumFractionDigits = 0; return f.string(from: NSNumber(value: v.isFinite ? v.rounded() + 0 : 0)) ?? "" }
