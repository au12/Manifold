import SwiftUI

/// Iron and chalk. Anything redder than that is hot, and anything blue is cold. The same as Theme.kt.
enum C {
    private static func hex(_ v: UInt32) -> Color { Color(.sRGB, red: Double(v >> 16 & 255) / 255, green: Double(v >> 8 & 255) / 255, blue: Double(v & 255) / 255) }
    static let floor = hex(0x0F1315), iron = hex(0x192023), iron2 = hex(0x222B2F), iron3 = hex(0x2C373C), line = hex(0x364348), line2 = hex(0x4A5A60), chalk = hex(0xEEEBE2), soft = hex(0xB3BFC2), quiet = hex(0x8B9BA0)
    static let hot = hex(0xF0692A), red = hex(0xD64222), cold = hex(0x8FC3D9), good = hex(0x8DBB8A), warn = hex(0xFFB347), notice = hex(0x3A2E1C), danger = hex(0xFF8A6B), deep = hex(0xB8371B)       // deep: a red that chalk can be read on
    private static let ramp: [(Double, Double, Double)] = [(0, 0, 0), (0.16, 0.02, 0.01), (0.52, 0.09, 0.03), (0.86, 0.24, 0.06), (1, 0.48, 0.13), (1, 0.74, 0.34), (1, 0.95, 0.82)]   // as in apps/phone/shape.hpp
    /// Iron at a temperature from 0, barely red, to 1, white.
    static func heat(_ t: Double) -> Color { let x = min(1, max(0, t)) * 6, i = min(5, Int(x)), k = x - Double(i), a = ramp[i], b = ramp[i + 1]; return Color(.sRGB, red: a.0 + (b.0 - a.0) * k, green: a.1 + (b.1 - a.1) * k, blue: a.2 + (b.2 - a.2) * k) }
}

/// The type. Sizes follow the size chosen in the system's settings, except the big numbers.
struct Face: ViewModifier { let name: String, size: CGFloat, color: Color, fixed: Bool
    func body(content: Content) -> some View { content.font(fixed ? .custom(name, fixedSize: size) : .custom(name, size: size)).foregroundStyle(color) }
}
extension View {
    func title() -> some View { modifier(Face(name: "Barlow-SemiBold", size: 26, color: C.chalk, fixed: false)) }
    func group(_ c: Color = C.chalk) -> some View { modifier(Face(name: "Barlow-SemiBold", size: 22, color: c, fixed: false)) }
    func head(_ c: Color = C.chalk) -> some View { modifier(Face(name: "Barlow-SemiBold", size: 19, color: c, fixed: false)) }
    func strong(_ c: Color = C.chalk) -> some View { modifier(Face(name: "Barlow-SemiBold", size: 16, color: c, fixed: false)) }
    func item(_ c: Color = C.chalk) -> some View { modifier(Face(name: "Barlow-Medium", size: 16, color: c, fixed: false)) }
    func words(_ c: Color = C.soft) -> some View { modifier(Face(name: "Barlow-Regular", size: 15, color: c, fixed: false)) }
    func small(_ c: Color = C.quiet) -> some View { modifier(Face(name: "Barlow-Regular", size: 13.5, color: c, fixed: false)) }
    func label(_ c: Color = C.quiet) -> some View { modifier(Face(name: "Barlow-Medium", size: 12, color: c, fixed: true)) }
    func number(_ size: CGFloat, _ c: Color = C.chalk) -> some View { modifier(Face(name: "BarlowCondensed-SemiBold", size: size, color: c, fixed: true)).monospacedDigit().lineLimit(1) }
}
