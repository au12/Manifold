import CoreHaptics
import UIKit

/// What the hands feel: the engine while a pedal is held, and a knock for every pop, shift and limiter hit.
@MainActor final class Buzz {
    var on = true { didSet { if !on { stopHum() } } }
    /// A thumb is on a pedal. The engine is only felt through the pedal, so a phone on a table stays quiet.
    var touching = false { didSet { if touching { wake() } else if oldValue { stopHum(); lifted = ProcessInfo.processInfo.systemUptime; if on { hard.prepare() } } } }
    let works = CHHapticEngine.capabilitiesForHardware().supportsHaptics
    private var engine: CHHapticEngine?, hum: CHHapticAdvancedPatternPlayer?, limited = 0.0, lifted = -9.0, popped = 0.0
    private let light = UIImpactFeedbackGenerator(style: .light), hard = UIImpactFeedbackGenerator(style: .heavy), word = UINotificationFeedbackGenerator()

    func click() { if on { light.impactOccurred() } }
    func tick() { if on { light.impactOccurred(intensity: 0.5) } }
    func thump() { if on { hard.impactOccurred() } }
    func yes() { if on { word.notificationOccurred(.success) } }
    func no() { if on { word.notificationOccurred(.error) } }
    /// Most pops come once the foot is off, when the pedal no longer carries them. For four seconds they are felt all the same.
    func pop(_ n: Int) {
        if touching { knock(n > 1 ? 1 : 0.8, 0.35); return }
        let t = ProcessInfo.processInfo.systemUptime; guard on, t - lifted < 4, t - popped > 0.06 else { return }
        popped = t; hard.impactOccurred(intensity: n > 1 ? 1 : 0.8)
    }

    private func wake() {
        guard on, works else { return }
        if engine == nil { engine = try? CHHapticEngine(); engine?.playsHapticsOnly = true; engine?.isAutoShutdownEnabled = true; engine?.resetHandler = { [weak self] in Task { @MainActor in self?.hum = nil; try? self?.engine?.start() } }; engine?.stoppedHandler = { [weak self] _ in Task { @MainActor in self?.hum = nil } } }
        guard hum == nil, let engine, (try? engine.start()) != nil else { return }
        let e = CHHapticEvent(eventType: .hapticContinuous, parameters: [.init(parameterID: .hapticIntensity, value: 1), .init(parameterID: .hapticSharpness, value: 0.1)], relativeTime: 0, duration: 30)
        guard let p = try? CHHapticPattern(events: [e], parameters: []), let h = try? engine.makeAdvancedPlayer(with: p) else { return }
        h.loopEnabled = true; hum = h; strength(0, 0); try? h.start(atTime: CHHapticTimeImmediate)
    }
    private func stopHum() { try? hum?.stop(atTime: CHHapticTimeImmediate); hum = nil }
    private func strength(_ i: Double, _ s: Double) { try? hum?.sendParameters([.init(parameterID: .hapticIntensityControl, value: Float(i), relativeTime: 0), .init(parameterID: .hapticSharpnessControl, value: Float(s), relativeTime: 0)], atTime: CHHapticTimeImmediate) }
    private func knock(_ i: Double, _ s: Double) {
        guard on, works, let engine, touching else { return }
        if let p = try? CHHapticPattern(events: [CHHapticEvent(eventType: .hapticTransient, parameters: [.init(parameterID: .hapticIntensity, value: Float(i)), .init(parameterID: .hapticSharpness, value: Float(s))], relativeTime: 0)], parameters: []) { try? engine.makePlayer(with: p).start(atTime: CHHapticTimeImmediate) }
    }
    /// Once a frame. The hum follows the load, and gets finer as the engine turns faster.
    func feel(_ m: Machine) {
        guard on, touching, hum != nil else { return }
        let h = Double(m[MF_HUM]), r = Double(m[MF_RPM] / max(1, m[MF_TOP])); strength(h * 0.42, r * 0.7 - 0.2)
        if m.flag(2), ProcessInfo.processInfo.systemUptime - limited > 0.075 { limited = ProcessInfo.processInfo.systemUptime; knock(0.9, 0.7) }
    }
}
