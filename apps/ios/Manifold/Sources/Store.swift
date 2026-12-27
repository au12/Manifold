import Foundation

/// What you chose, kept on this device: settings, a build for each engine, favorites and quiz scores. As Store.kt.
final class Store {
    private let d: UserDefaults
    init(_ d: UserDefaults) {
        self.d = d; let region = Locale.current.region?.identifier ?? ""
        d.register(defaults: ["mph": ["US", "GB", "LR", "MM"].contains(region), "volume": 0.8, "traction": true, "haptics": true, "fuller": true, "tilt": true, "slowed": false, "lefty": false, "detail": 0])
    }
    var mph: Bool { get { d.bool(forKey: "mph") } set { d.set(newValue, forKey: "mph") } }
    var volume: Double { get { d.double(forKey: "volume") } set { d.set(newValue, forKey: "volume") } }
    var traction: Bool { get { d.bool(forKey: "traction") } set { d.set(newValue, forKey: "traction") } }
    /// Makes the low notes heard on the phone's own loudspeaker, which can't play them.
    var fuller: Bool { get { d.bool(forKey: "fuller") } set { d.set(newValue, forKey: "fuller") } }
    var haptics: Bool { get { d.bool(forKey: "haptics") } set { d.set(newValue, forKey: "haptics") } }
    var tilt: Bool { get { d.bool(forKey: "tilt") } set { d.set(newValue, forKey: "tilt") } }
    /// The phone itself asks for less motion. That is what counts until you choose for yourself.
    var still = false
    var calm: Bool { get { d.object(forKey: "calm") == nil ? still : d.bool(forKey: "calm") } set { d.set(newValue, forKey: "calm") } }
    var slowed: Bool { get { d.bool(forKey: "slowed") } set { d.set(newValue, forKey: "slowed") } }
    var lefty: Bool { get { d.bool(forKey: "lefty") } set { d.set(newValue, forKey: "lefty") } }
    /// Whether the walk through the simulation has opened by itself.
    var toured: Bool { get { d.bool(forKey: "toured") } set { d.set(newValue, forKey: "toured") } }
    /// The page of the walk to go on with, 0 for none.
    var tourAt: Int { get { d.integer(forKey: "tourAt") } set { d.set(newValue, forKey: "tourAt") } }
    var detail: Int { get { d.integer(forKey: "detail") } set { d.set(newValue, forKey: "detail") } }
    /// The last crash you were told about: the first line of it.
    var crashSeen: String? { get { d.string(forKey: "crashSeen") } set { d.set(newValue, forKey: "crashSeen") } }
    var debugUntil: Double { get { d.double(forKey: "debugUntil") } set { d.set(newValue, forKey: "debugUntil") } }
    var last: String? { get { d.string(forKey: "last") } set { d.set(newValue, forKey: "last") } }
    var favorites: Set<String> { get { Set(d.stringArray(forKey: "favourites") ?? []) } set { d.set(newValue.sorted(), forKey: "favourites") } }

    /// Only what differs from stock is kept, so an engine that improves in an update isn't held back by an old copy.
    func build(_ c: Car) -> [Double] { guard let saved = d.dictionary(forKey: "build.\(c.id)") else { return c.own }; var b = c.stock; for (k, v) in saved { if let i = Int(k), (20...59).contains(i), let x = v as? NSNumber { b[i] = x.doubleValue } }; return b }
    func keep(_ c: Car, _ b: [Double]) { var o: [String: Double] = [:]; for i in 20...59 where abs(b[i] - c.stock[i]) > 1e-6 { o[String(i)] = b[i] }; if (20...59).allSatisfy({ abs(b[$0] - c.own[$0]) <= 1e-6 }) { d.removeObject(forKey: "build.\(c.id)") } else { d.set(o, forKey: "build.\(c.id)") } }
    func builds(_ cars: [Car]) -> Set<String> { Set(cars.filter { $0.changes(build($0)) > 0 }.map(\.id)) }
    /// Every engine is stock after this, also one that comes modded.
    func stockAll(_ cars: [Car]) { for c in cars { keep(c, c.stock) } }

    func best(_ mode: Int) -> Int { d.integer(forKey: "best.\(mode)") }
    func score(_ mode: Int, _ points: Int) -> Bool { guard points > best(mode) else { return false }; d.set(points, forKey: "best.\(mode)"); return true }
    /// Today's five, once played: the day, then how each one went.
    var daily: (day: String, marks: String)? { get { guard let v = d.stringArray(forKey: "daily"), v.count == 2 else { return nil }; return (v[0], v[1]) } set { d.set(newValue.map { [$0.day, $0.marks] }, forKey: "daily") } }
}
