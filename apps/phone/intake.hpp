// SPDX-License-Identifier: MIT
// What the engine breathes through: an airbox or an open filter, a pipe, and a throttle whose plate turns with the pedal. With a turbo
// the pipe comes from its compressor, which has a filter of its own. This is web/public/js/intake.js in C++.
#pragma once
#include "pipes.hpp"

namespace draw {

class Intake {
public:
    Intake(Body& body, const Parts& p) : m(body), B(body.B), open(p.intake || body.s.raised), r(B * (open ? 0.180 : 0.155)), length(body.s.diesel || body.s.hitMiss ? 0 : B * 0.36), size(B * (!body.place.empty() && body.place.size() < 3 ? 0.8 : 1)) {}

    void fit() {
        m.plate = {}; m.boost = nullptr; m.breath.clear(); if (!m.mouth.there) return;
        const Look& s = m.s; const V3 p = m.mouth.p, d = m.mouth.d, turn = m.mouth.turn, P = mad(p, d, length); const bool front = !m.cold.empty() && d.x < 0, bends = len(turn) > 0; out = front ? V3{-0.55, 0, 0} : mad(m.mouth.out, d, 0.35);
        if (s.blown == Blown::Roots && open && d.y == 1) return scoop(p);
        if (length > 0) {                                                                // a diesel has none: its fuel steers it. A hit-and-miss engine has none either
            const double w = r + B * 0.05, e = B * 0.035; put("throttle", Geo().lathe({{r, 0}, {w, 0}, {w, 0}, {w, e}, {w, e}, {r * 1.08, e}, {r * 1.08, length - e}, {w, length - e}, {w, length - e}, {w, length}, {w, length}, {r, length}}, 24), facing(p, d), Style().shell());
            plate(mad(p, d, length / 2), d, across(d), r, {0});
        }
        if (m.cold.empty()) {                                                            // straight to its filter, or round one bend
            const V3 c = mad(P, d, bends ? (m.mouth.reach > 0 ? m.mouth.reach : B * (length > 0 ? 0.34 : 0.62)) : B * 0.10), e = bends ? mad(c, turn, B * 0.42) : c;
            put("hose", Geo().pipe(bends ? std::vector<V3>{P, c, e} : std::vector<V3>{P, e}, r * 1.06, B * 0.30, 16), Body::here(), Style().color(DARK).rough(0.65)); filter(e, bends ? turn : d, bends ? d : across(d)); return;
        }
        Geo g; m.waves.push_back(std::make_unique<Wave>()); m.boost = m.waves.back().get(); m.boost->fill(0);
        for (auto& c : m.cold) {                                                         // from each compressor, round the end of the engine, to the throttle
            const bool own = c.fly.has_value(), round = front && !own; const double x = round ? std::min(P.x - B * 0.34, -(m.length + B * 0.30)) : c.out.x; const V3 a = mad(c.out, c.d, B * 0.26), meet{x, P.y, P.z}, e = mad(c.mouth, c.axis, -B * 0.22);
            const Points way = round ? Points{c.out, a, {x, a.y, a.z}, meet, P} : len(meet - P) > B * 0.01 ? Points{c.out, a, meet, P} : Points{c.out, P}; g.pipe(way, B * 0.165, B * 0.30, 16); if (c.shown) { Points all = m.ways.air; all.insert(all.end(), way.begin() + 1, way.end()); all.push_back(mad(P, d, -length - B * 0.4)); m.ways.air = spread(all, B * 0.12); }
            if (c.valve.it) breath(c.valve.it, c.valve.p, c.valve.d); else if (s.bov && own) blowoff(mix(c.out, P, 0.5), m.S * -1, m.A);
            if (c.room) { const V3 from = std::fabs(e.z) > B * 0.5 ? Z * (e.z > 0 ? 1 : -1) : Y; Item* hose = put("hose", Geo().pipe({c.mouth, e}, c.r, B, 20), Body::here(), Style().shell().from(from)); Item* box = filter(e, c.axis * -1, m.S, from); if (own) hose->out = box->out = *c.fly; hose->apart = box->apart = c.apart; hose->bank = box->bank = c.bank; }
        }
        put("charge", g, Body::here(), Style().color(COLD).rough(0.4).wave(m.boost).cold());
    }

private:
    Body& m; double B; bool open; double r, length, size; V3 out;

    Item* put(const char* name, const Geo& g, const M4& at, const Style& o) { Item* it = m.add(name, g.mesh(), at, o, true); it->out = out; it->air = true; it->apart = m.mouth.apart; return it; }
    Item* filter(V3 at, V3 d, V3 x, V3 from = {}) { return put(open ? "filter" : "airbox", open ? cone(size, r) : box(size), facing(at, d, x), Style().color(open ? STEEL : DARK).rough(open ? 0.9 : 0.75).from(from)); }
    // The valve that lets the pressure off when the throttle shuts. It sits on the pipe at at and points along d; the air rushes out along to.
    void blowoff(V3 at, V3 d, V3 to) {
        const double a = B * 0.075, b = B * 0.15, y0 = B * 0.15, y1 = B * 0.22, y2 = B * 0.50, y3 = B * 0.54, h0 = B * 0.10, h1 = B * 0.27, h2 = B * 0.42; const V3 c = mad(at, d, B * 0.36); Geo g;
        g.put(Geo().lathe({{a, y0}, {a, y1}, {a, y1}, {b, y1}, {b, y1}, {b, y2}, {b, y2}, {a, y3}, {a, y3}, {0, y3}}, 20), facing(at, d));
        g.put(Geo().lathe({{a, h0}, {a, h1}, {b, h2}, {b, h2}, {b * 0.86, h2}, {b * 0.86, h2}, {a * 0.8, h1}, {0, h1}}, 20), facing(c, to)); const Item* it = put("blowoff", g, Body::here(), Style().color(ALLOY).rough(0.25)); breath(it, mad(c, to, B * 0.40), to);
    }
    void breath(const Item* it, V3 p, V3 d) {
        const double b = B * 0.15; m.breath.push_back(m.plume("breath", it, p, d, {{{b * 0.7, 0}, {b, 0.2}, {b * 1.7, 0.6}, {b * 2.3, 1}}, {{b * 0.4, 0}, {b * 0.6, 0.2}, {b, 0.55}, {b * 1.3, 0.8}}}));
    }
    // A round plate for each bore, all on one shaft. at: the middle of the first bore's plate; d: along the bores; x: along the shaft.
    void plate(V3 at, V3 d, V3 x, double in, const std::vector<double>& bores) {
        const double t = B * 0.012, end = *std::max_element(bores.begin(), bores.end()) + in + B * 0.09; Geo g;
        for (double b : bores) g.put(Geo().lathe({{0, -t}, {in * 0.95, -t}, {in * 0.95, -t}, {in * 0.95, t}, {in * 0.95, t}, {0, t}}, 24), frame({b, 0, 0}, X, Y, Z));
        g.rod({-end, 0, 0}, {end, 0, 0}, B * 0.022, 10); m.plate = {put("plate", g, facing(at, d, x), Style().color(BRASS).rough(0.3)), at, d, x};
    }
    // A supercharger breathes openly through a scoop on top of it, with three bores side by side. A dragster's never does anything else.
    void scoop(V3 p) {
        const double in = B * 0.17, w = B * 0.62, f = -B * 0.70, h = B * 0.46, l = B * 0.34; const std::vector<double> bores{-B * 0.40, 0, B * 0.40}; Geo g; g.box(0, B * 0.05, 0, B * 1.5, B * 0.10, B * 0.62);
        g.extrude({{f, B * 0.10}, {B * 0.95, B * 0.10}, {B, B * 0.24}, {B * 0.25, B * 0.72}, {f, B * 0.76}}, -w, w);
        for (double z : bores) g.put(Geo().lathe({{in, 0}, {in, l}, {in, l}, {in * 1.16, l}, {in * 1.16, l}, {in * 1.16, 0}}, 24), frame({f, h, z}, Y, X * -1, Z));
        put("scoop", g, frame(p, X, Y, Z), Style().color(ALLOY).rough(0.25)); plate(p + V3{f - l / 2, h, 0}, X * -1, Z, in, bores);
    }
    // Pleats around a cone, a rubber ring at its wide end and a cap on the other. y runs along it, from the pipe.
    static Geo cone(double B, double r) {
        const int n = 48; const double R = B * 0.37, q = B * 0.26, a = B * 0.10, b = B * 0.84; const auto at = [&](int j, double y, double w) { const double t = static_cast<double>(j) / n * PI * 2, k = w * (j % 2 ? 0.87 : 1); return V3{std::cos(t) * k, y, std::sin(t) * k}; };
        Geo g; g.lathe({{r, 0}, {R, 0}, {R, 0}, {R * 1.05, B * 0.02}, {R * 1.05, a}, {R * 1.05, a}, {R * 0.85, a}});
        for (int j = 0; j < n; ++j) { const V3 v[] = {at(j, a, R), at(j + 1, a, R), at(j + 1, b, q), at(j, b, q)}, o = norm(cross(v[3] - v[0], v[1] - v[0])); const uint32_t c = g.count(); for (V3 e : v) g.vert(e, o); g.tri(c, c + 1, c + 2); g.tri(c, c + 2, c + 3); }
        return g.lathe({{q * 0.8, b}, {q * 1.05, b}, {q * 1.05, b}, {q * 1.05, b + B * 0.05}, {q * 0.9, b + B * 0.08}, {q * 0.9, b + B * 0.08}, {0, b + B * 0.08}});
    }
    // A box of two halves, with ribs.
    static Geo box(double B) {
        const double a = B * 0.42, b = B * 0.30, c = B * 0.10, l = B * 0.92; const M4 at = frame({}, X, Z * -1, Y); Geo g;
        const auto ring = [&](double k, double y0, double y1) { const double x = a + k, y = b + k; g.put(Geo().extrude({{x - c, -y}, {x, c - y}, {x, y - c}, {x - c, y}, {c - x, y}, {-x, y - c}, {-x, c - y}, {c - x, -y}}, l * y0, l * y1), at); };
        ring(0, 0, 1); ring(B * 0.035, 0.44, 0.52); for (double y : {0.64, 0.82}) ring(B * 0.035, y, y + 0.08); return g;
    }
};

inline void moveIntake(Body& m, const Pose& st) {
    if (m.plate.it) { const V3 d = m.plate.d, x = m.plate.x; const double a = (6 + 80 * clamp(st.throttle < 0 ? st.load : st.throttle)) * RAD; const V3 y = d * std::cos(a) + cross(x, d) * std::sin(a); m.plate.it->home = frame(m.plate.at, x, y, cross(x, y)); }
    if (m.disc.it) { const V3 d = m.disc.d, x = m.disc.x; const double a = 88 * clamp(st.flap) * RAD; const V3 y = d * std::cos(a) + cross(x, d) * std::sin(a); m.disc.it->home = frame(m.disc.at, x, y, cross(x, y)); }
    if (m.boost) m.boost->fill(static_cast<float>(clamp(st.blow) * 0.55));                              // the wheel's speed says how hard it blows
    const double v = std::sqrt(st.vent); for (const auto& q : m.poppets) { const V3 p = q.by * clamp(v * 1.5); for (int k = 0; k < 3; ++k) q.it->home[12 + k] = static_cast<float>(p[k]); }
    for (auto& t : m.breath) { t.it->hide = v < 0.14 || !st.vents; if (!t.it->hide) { Body::blow(t, m.B * (0.5 + 1.3 * v) * (0.85 + 0.3 * m.flicker(7)), 0.7 + 0.5 * v); t.it->color = COLD * v; } }
}

}  // namespace draw
