// SPDX-License-Identifier: MIT
// What the fart engine has at the end of its pipe: a whoopee cushion. The simulation says how full it is and how far its lips are open.
// It is built full and only ever shrinks from there, towards the pipe it hangs on, so it never needs more room than it was given. A port of the web's cushion.js.
#pragma once
#include "parts.hpp"

namespace draw {

constexpr V3 RUBBER{0.55, 0.40, 0.35}; constexpr double WIDE = 0.95;                // WIDE: how far a lip opens, radians

struct Outlet { Item* bag; V3 far; double t; };
// a: the end of the pipe. in: how wide that is, which is also how wide the cushion's neck is.
inline Outlet fitCushion(Body& m, V3 a, double in, V3 out) {
    const double B = m.B, k = clamp(in * 5.9, B, B * 1.8), R = k * 0.62, T = k * 0.30; const V3 c = a + X * (R * 0.96); std::vector<P2> side;
    const auto put = [&](const char* name, Geo& g, const M4& at, const Style& o) { return m.add(name, g.mesh(), at, o, true); };
    for (int i = 1; i < 10; ++i) { const double t = (i / 20.0 - 0.5) * PI, q = std::sin(t); side.push_back({R * std::pow(std::cos(t), 0.8), T * q * (0.55 - 0.45 * q)}); }
    std::vector<P2> prof{{0, -T}}; prof.insert(prof.end(), side.begin(), side.end()); prof.insert(prof.end(), {{R, -k * 0.035}, {R * 1.07, -k * 0.02}, {R * 1.07, k * 0.02}, {R, k * 0.035}});
    for (size_t i = side.size(); i-- > 0;) prof.push_back({side[i].x, -side[i].y});
    prof.push_back({0, T}); Geo g; g.lathe(prof, 40);
    const double end = R + k * 0.34; Geo neck; neck.extrude({{R * 0.9, -k * 0.22}, {R * 1.12, -k * 0.17}, {end, -k * 0.21}, {end, k * 0.21}, {R * 1.12, k * 0.17}, {R * 0.9, k * 0.22}}, -k * 0.10, k * 0.10, true, P2{R * 1.1, 0});
    Item* bag = put("bag", g, frame(c, X, Z, Y * -1), Style().color(RUBBER).rough(0.8).heats().out(out)); Body::Cushion& q = m.cushion; q.neck = put("neck", neck, frame(c, X, Y, Z), Style().color(RUBBER).rough(0.8).heats().out(out));
    const double L = k * 0.36, w = k * 0.25; const double hinge = R * 1.96 + k * 0.352; std::vector<P2> edge{{0, w * 0.88}, {0, -w * 0.88}}; for (int i = 0; i <= 12; ++i) edge.push_back({L * (0.82 + 0.18 * std::sin(i / 12.0 * PI)), w * (i / 12.0 * 2.3 - 1.15)});
    q.bag = bag; q.a = a; q.R = R; q.k = k; q.hinge = hinge; q.L = L;
    for (int i = 0; i < 2; ++i) { const double s = i ? -1 : 1; Geo lip; lip.extrude(edge, k * 0.008, k * 0.075, true, P2{L / 2, 0}); q.lips[i] = put("lip", lip, frame(a + X * hinge, X, Y * s, Z * s), Style().color(STEEL).rough(0.8).heats().out(out).quick()); }
    const V3 far = a + X * (hinge + L); const double t = k * 0.16; q.puff = m.plume("puff", bag, far, X, {{{t * 0.7, 0}, {t * 1.3, 0.25}, {t * 2.2, 0.65}, {t * 2.6, 1}}, {{t * 0.4, 0}, {t * 0.8, 0.25}, {t * 1.3, 0.6}, {t * 1.5, 0.85}}}); m.fires = {a + X * (hinge * 0.8)}; return {bag, far, t};        // zooming in goes to the neck, not to the fire
}
// Once for each picture: how full the bag is, and the gas that has just left.
template <class M> void moveCushion(M& m, const Pose& st) {
    auto& q = m.cushion; if (!q.bag) return; const float* s = st.gas; const double fill = s ? clamp(s[snap::bag]) : 1, f = 0.5 + 0.5 * fill, thin = f * (0.5 + 0.5 * fill);
    q.back = q.R * 1.96 * (1 - f); q.bag->home = frame(q.a + X * (q.R * 0.96 * f), {f, 0, 0}, {0, 0, thin}, {0, -f, 0}); q.neck->home = frame(q.a + X * (q.R * 0.96 - q.back), X, Y, Z); q.puff.p = m.tips[0].p = q.a + X * (q.hinge + q.L - q.back);
    double v = 0; if (s) for (int k = 0; k < 32; ++k) v += s[snap::lips + 1 + k] / 32.0; v = std::sqrt(clamp(v * 2.5)); Item& it = *q.puff.it; it.hide = v < 0.1; if (it.hide) return;
    Body::blow(q.puff, q.k * (0.35 + 0.75 * v) * (0.85 + 0.3 * m.flicker(11)), 0.7 + 0.5 * v); it.color = RUBBER * (0.55 * v);
}
// Once for each moment of a picture, back of it 0..1 before its end. The lips flap a hundred times a second and more, so every moment has its own place
// in the last sixty-fourth of a second. In slow motion they are where they are now.
inline void flapLips(Body& m, const Pose& st, double back) {
    auto& q = m.cushion; if (!q.bag) return; const float* s = st.gas; const double a = !s ? 0 : WIDE * clamp(st.pipe ? s[snap::lips] : s[snap::lips + 32 - std::min(31, static_cast<int>(back * 32))]), c = std::cos(a), n = std::sin(a);
    for (int i = 0; i < 2; ++i) { const double side = i ? -1 : 1; const V3 x{c, 0, side * n}, y = Y * side; q.lips[i]->home = frame(q.a + X * (q.hinge - q.back), x, y, cross(x, y)); }
}

}  // namespace draw
