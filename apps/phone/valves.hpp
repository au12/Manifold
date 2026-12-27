// SPDX-License-Identifier: MIT
// The valves and what works them: camshafts over the head, or one in the block with pushrods and rockers, or under side valves.
// Every lobe is cut from the engine's own valve timing, and every valve rides on the lobe that is drawn. This is web/public/js/valves.js in C++.
#pragma once
#include "parts.hpp"

namespace draw {

constexpr int STEPS = 240;                                               // places in two turns of the crank at which a lobe's lift is kept

// A cam: its outline as {angle from the first nose, radius}, and how far it lifts a follower whose foot reaches w to either side.
// A valve is open for so many degrees of the cam. Noses are spread evenly; one pushes each valve every two turns of the crank.
inline std::vector<P2> cutCam(double base, double lift, double open, double w, int noses, std::vector<float>& table) {
    const double every = 360.0 / noses, half = open / 2 - std::asin(w / base) / RAD; const int on = 20, off = noses > 1 ? 7 : 14; std::vector<P2> line; table.assign(STEPS + 1, 0);
    for (int n = 0; n < noses; ++n) { for (int j = 0; j <= on; ++j) { const double a = (static_cast<double>(j) / on * 2 - 1) * half; line.push_back({n * every + a, base + lift * std::pow(std::cos(a / half * PI / 2), 2)}); } for (int j = 1; j < off; ++j) line.push_back({n * every + half + (every - 2 * half) * j / off, base}); }
    for (int i = 0; i <= STEPS; ++i) {
        const double at = static_cast<double>(i) / STEPS * every * RAD; double top = 0; std::vector<P2> p; for (P2 q : line) p.push_back({std::sin(q.x * RAD - at) * q.y, std::cos(q.x * RAD - at) * q.y});
        for (size_t k = 0; k < p.size(); ++k) {
            const P2 a = p[k], b = p[(k + 1) % p.size()]; if (std::min(a.x, b.x) > w || std::max(a.x, b.x) < -w || a.y + b.y < 0) continue;
            for (double x : {clamp(a.x, -w, w), clamp(b.x, -w, w)}) top = std::max(top, std::fabs(b.x - a.x) < 1e-12 ? std::max(a.y, b.y) : a.y + (b.y - a.y) * (x - a.x) / (b.x - a.x));
        }
        table[i] = static_cast<float>(std::max(0.0, top - base));
    }
    return line;
}

inline void fitValves(Body& m) {
    const Look& s = m.s; const double B = m.B, D = m.D; const V3 A = m.A, S = m.S; const bool radial = m.radial, vr = m.vr, vee = m.vee, flat = m.flat, four = s.valves != 2, rods = s.train == Valvetrain::Pushrods, side = s.train == Valvetrain::SideValves; const double turn = s.cycle() == 360 ? 360 : 720;
    const bool end = rods && (radial || (vee && m.across)), row = side || (!end && (rods || !four)); const int to = flat ? 1 : -1;        // end: pushrods stand in front of the cylinder. row: intake and exhaust one behind the other. to: the side of the exhaust the pushrods are on
    const double gap = B * (four ? 0.21 : 0.235), vl = B * 0.59, foot = B * 0.028, bridge = four && rods ? B * 0.05 : 0, tip = vl + B * 0.04 + bridge, lift = B * 0.12, coil = vl * 0.40; const std::vector<double> xs = four ? std::vector<double>{-B * (row ? 0.21 : 0.19), B * (row ? 0.21 : 0.19)} : std::vector<double>{0};
    const auto pair = [&](const Geo& g) { Geo o; for (double x : xs) o.put(g, frame(row ? V3{0, 0, x} : V3{x, 0, 0}, X, Y, Z)); return o; };
    std::shared_ptr<Mesh> valve[2]; for (int e : {0, 1}) {
        const double r = B * (four ? (e ? 0.145 : 0.165) : (e ? 0.185 : 0.21)); Geo g = pair(Geo().lathe({{0, 0}, {r, 0}, {r, 0}, {r * 0.95, B * 0.03}, {B * 0.035, B * 0.12}, {foot, vl - B * 0.055}, {foot, vl - B * 0.055}, {B * 0.07, vl - B * 0.055}, {B * 0.07, vl - B * 0.02}, {foot, vl - B * 0.02}, {foot, vl + B * 0.04}, {0, vl + B * 0.04}}, 14));
        if (bridge > 0) g.box(0, tip - bridge / 2, 0, row ? B * 0.09 : B * 0.48, bridge, row ? B * 0.52 : B * 0.09);
        valve[e] = g.mesh();
    }
    std::vector<V3> wire; for (int j = 0; j <= 45; ++j) { const double a = j / 45.0 * TURN * 4.5; wire.push_back({std::cos(a) * B * 0.075, j / 45.0, std::sin(a) * B * 0.075}); }
    const auto spring = m.place.size() <= 8 ? pair(Geo().tube(wire, B * 0.011, 4, 54)).mesh() : nullptr;

    // where each valve stands. A two-stroke that breathes in through its wall has exhaust valves only.
    m.coil = coil; m.row = row; m.to = to;
    for (const auto& c : m.place) for (int q : {-1, 1}) {                                                   // e: 0 intake, 1 exhaust
        const int e = q > 0 || s.uniflow ? 1 : 0; const double x = row ? q * gap : 0; const V3 up = side ? c.u * -1 : norm(mad(c.u, c.ex, row ? (rods ? to * 0.15 : 0) : q * 0.20)), seat = side ? m.by(c, D - B * 0.03, B * 0.80, x) : m.by(c, D + B * 0.08, row ? 0 : q * gap, x), z = cross(A, up), out = c.u * (side ? 0.36 : 0.75);
        Item* it = m.add("valve", valve[e], frame(seat, A, up, z), Style().color(e ? RUST : COLD).rough(0.3).out(out).quick().lamp().cyl(c.i)); Item* sp = spring ? m.add("spring", spring, frame(mad(seat, up, vl * 0.50), A, up * coil, z), Style().out(out).quick().cyl(c.i)) : nullptr;
        m.valves.push_back({&c, e, it, sp, seat, up, x, mad(seat, up, tip), c.fire + (e ? s.evo + s.evc : s.ivo + s.ivc) / 2, 1});
    }

    // ---- camshafts. A lobe's nose points at its valve when that valve should be furthest open.
    const double wide = B * (end ? 0.034 : four && !rods ? 0.055 : 0.07), rate = radial ? -1.0 / 8 : 360 / turn, base = B * (radial ? 0.95 : 0.10), k = side || end || !rods ? 1 : 1.5; const int noses = radial ? 4 : 1;        // k: how much further the rocker moves the valve
    const std::vector<P2> cams[2] = {cutCam(base, lift / k, (s.ivc - s.ivo) * std::fabs(rate), foot, noses, m.lobes[0]), cutCam(base, lift / k, (s.evc - s.evo) * std::fabs(rate), foot, noses, m.lobes[1])}; const auto flatOf = [&](V3 p) { return mad(p, A, -dot(p, A)); };
    const auto shaft = [&](const std::vector<Body::Gear*>& list, V3 at, const std::function<V3(const Body::Gear&)>& way, V3 out) {
        Geo g; double lo = 1e9, hi = -1e9; for (auto* v : list) { lo = std::min(lo, v->camX); hi = std::max(hi, v->camX); } const double more = B * (end ? 0.06 : vr ? 0.2 : 0.28), gear = B * (rods || side ? 0.21 : 0.17);
        if (radial) g.put(Geo().lathe({{base * 0.78, lo - B * 0.05}, {base * 0.9, lo - B * 0.05}, {base * 0.9, hi + B * 0.05}, {base * 0.78, hi + B * 0.05}, {base * 0.78, lo - B * 0.05}}, 40), frame({}, Y, X, Z));
        else { g.rod({lo - more, 0, 0}, {hi + more, 0, 0}, B * 0.055, 12); if (!end) g.put(Geo().lathe({{0, 0}, {gear, 0}, {gear, 0}, {gear, B * 0.05}, {gear, B * 0.05}, {0, B * 0.05}}, 22), frame({lo - more, 0, 0}, Y, X, Z)); }
        for (size_t i = 0; i < list.size(); ++i) {
            auto& v = *list[i]; const V3 d = way(v); const double nose = std::atan2(dot(d, S), d.y) - v.mid * rate * RAD; v.lift = &m.lobes[v.e]; if (radial && i > 1) continue;                // a star's nine valves share one ring of lobes
            std::vector<P2> line; for (P2 q : cams[v.e]) { const double t = nose + q.x * RAD; line.push_back({std::sin(t) * q.y, std::cos(t) * q.y}); }
            for (double q : !row && four && !rods ? xs : std::vector<double>{0}) {
                if (radial) { std::vector<P2> inner; for (P2 a : line) { const double l = std::hypot(a.x, a.y) / base / 0.8; inner.push_back({a.x / l, a.y / l}); } g.put(Geo().band(line, inner, -wide, wide), frame({v.camX, 0, 0}, Z, Y, X)); }
                else g.put(Geo().extrude(line, -wide, wide, true, P2{0, 0}), frame({v.camX + q, 0, 0}, Z, Y, X));
            }
        }
        m.turns(m.add("camshaft", g.mesh(), m.still(), Style().color(BRASS).rough(0.3).out(out)), rate, at);
    };
    if (!rods && !side) {
        std::vector<double> lanes; for (const auto& c : m.place) if (std::find(lanes.begin(), lanes.end(), c.lane) == lanes.end()) lanes.push_back(c.lane);
        for (double lane : lanes) for (int e : row ? std::vector<int>{-1} : std::vector<int>{0, 1}) {
            std::vector<Body::Gear*> list; for (auto& v : m.valves) if (v.c->lane == lane && (e < 0 || v.e == e)) { v.camX = v.c->x + v.x; list.push_back(&v); }
            shaft(list, flatOf(mad(list[0]->top, list[0]->up, base)), [](const Body::Gear& v) { return v.up * -1; }, list[0]->c->u * 0.95);
        }
        return;
    }
    // one camshaft in the block
    const V3 C = m.cam; const double thick = B * (end ? 0.048 : 0.065); std::map<long, std::shared_ptr<Mesh>> rocker, push; const auto key = [](double v) { return std::lround(v * 1e4); }; std::vector<Body::Gear*> all;
    for (size_t i = 0; i < m.valves.size(); ++i) {
        auto& v = m.valves[i]; all.push_back(&v); const auto& c = *v.c; const V3 top = v.top; V3 p = top;
        if (end) { const double x = radial ? -B * (v.e ? 0.70 : 0.80) : m.length + B * (0.08 + 0.10 * (v.e * 2 + static_cast<double>(i >> 1))); v.camX = x; p = mad(mad(top, A, x - dot(top, A)), c.u, -B * 0.02); } else { v.camX = c.x + v.x; if (!side) p = mad(mad(top, c.ex, to * B * (flat || s.uniflow ? 0.46 : 0.33)), c.u, -B * 0.02); }
        const V3 d = norm(flatOf(p) - C), from = mad(C, d, base) + A * v.camX; const double l = len(p - from); v.way = d;
        auto& pm = push[key(l)]; if (!pm) pm = Geo().lathe({{0, 0}, {foot, 0}, {thick, B * 0.035}, {thick, B * 0.24}, {thick, B * 0.24}, {B * 0.034, B * 0.25}, {B * 0.03, l - B * 0.05}, {B * 0.045, l - B * 0.04}, {B * 0.03, l - B * 0.005}, {0, l}}, 12).mesh();
        v.push = m.add("pushrod", pm, frame(from, A, d, cross(A, d)), Style().color(STEEL).rough(0.25).out(side ? c.u * 0.18 : end ? c.u * 0.5 + A * (radial ? -0.15 : 0.25) : c.u * 0.5).quick().cyl(c.i)); v.pushAt = from;
        if (side) continue;
        // the rocker: up at one end, down at the other
        const V3 across = p - top, g = norm(mad(across, c.u, -dot(across, c.u))); const double arm = dot(across, g), a = arm * k / (k + 1); const V3 n = cross(c.u, g), Q = mad(mad(top, g, a), c.u, B * 0.045); const P2 t{-a, -B * 0.045}, u{arm - a, dot(p - Q, c.u)}; const double w = B * 0.034, h = B * 0.05; v.k = k;
        auto& rm = rocker[key(a)]; if (!rm) rm = Geo().put(Geo().extrude({{t.x - B * 0.03, t.y}, {t.x + B * 0.03, t.y}, {0, -B * 0.03}, {u.x - B * 0.03, u.y}, {u.x + B * 0.03, u.y}, {u.x + B * 0.03, u.y + h}, {0, B * 0.06}, {t.x - B * 0.03, t.y + h}}, -w, w, true, P2{0, 0}), frame({}, Z, Y, X * -1)).rod({-B * 0.09, 0, 0}, {B * 0.09, 0, 0}, B * 0.038, 12).mesh();
        v.rock = m.add("rocker", rm, frame(Q, n, c.u, g), Style().color(IRON).rough(0.3).out(c.u * 0.95).quick().cyl(c.i)); v.rockU = c.u; v.rockG = g; v.arm = a;
    }
    shaft(all, C, [](const Body::Gear& v) { return v.way; }, radial ? V3{-0.45, 0, 0} : end ? A * 0.4 : flat ? V3{0, -0.8, 0} : vee ? V3{0, 0.12, 0} : S * (side ? 0.5 : -0.5));
}

// propped: its governor holds the exhaust valve open, and with no vacuum the other one stays shut.
inline void moveValves(Body& m, double deg, bool propped = false) {
    const double turn = m.s.cycle() == 360 ? 360 : 720;
    for (auto& v : m.valves) {
        const double f = (deg - v.mid) / turn, q = (f - std::floor(f)) * STEPS; const int i = std::min(STEPS - 1, static_cast<int>(q)); const auto& t = *v.lift; const double h = propped ? v.e * t[0] : t[i] + (t[i + 1] - t[i]) * (q - i), open = h * v.k;
        set(v.it->home, 3, v.seat - v.up * open);
        if (v.sp) set(v.sp->home, 1, v.up * (m.coil - open));
        if (v.push) set(v.push->home, 3, mad(v.pushAt, v.way, h));
        if (v.rock) { const double a = -open / v.arm, c = std::sqrt(1 - a * a); set(v.rock->home, 1, v.rockU * c + v.rockG * a); set(v.rock->home, 2, v.rockG * c - v.rockU * a); }
    }
}

}  // namespace draw
