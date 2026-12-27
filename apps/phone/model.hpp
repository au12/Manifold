// SPDX-License-Identifier: MIT
// Builds a working drawing of any engine from the same numbers the simulation uses, and moves it. valves.hpp adds the valves, pipes.hpp the exhaust, intake.hpp the way in.
// This is web/public/js/model.js in C++, part by part: change both together, check.cpp compares them.
// Lengths are meters times a scale that makes a motorcycle and a truck engine fill the same stage.
#pragma once
#include "gas.hpp"
#include "intake.hpp"
#include "valves.hpp"

namespace draw {

class Model : public Body {
public:
    explicit Model(const Look& look) : Body(look) { if (s.kind == Kind::Rotary) rotary(); else build(); engineLow = low; for (std::size_t i = 0; i < place.size(); ++i) fires.push_back(gas[i].tip + place[i].u * (B * -0.4)); if (fires.empty()) fires.push_back({}); }

private:
    struct PistonRod { const Place* c; double longer, hang; Item *piston, *rod; }; std::vector<PistonRod> pistons;
    struct Wankel { double x, phase; Item* it; int r; }; std::vector<Wankel> wankel;
    struct Banked { double sign; std::vector<const Place*> list; V3 u, w; };
    V3 plenum; double engineLow = 0, rotScale = 1, reach = 1, thick = 1, run = 0, more = 0, deg = 0; bool begun = false; Pose st;

    static double angle(double a) { return std::fabs(std::fmod(std::fmod(a + 540, 360) + 360, 360) - 180); }                    // between two directions, 0..180
    // Something round about the crank's axis, turned from {radius, place along x} pairs. What turns with the crank is drawn along x.
    static Geo& round(Geo& g, double x, double dir, const Outline& profile, int seg) { return g.put(Geo().lathe(profile, seg), frame({x, 0, 0}, Y, X * dir, Z)); }

    void build() {
        const int n = static_cast<int>(s.cyl.size()); const bool isV = s.layout == Layout::V; vr = isV && s.bankAngle < 30; flat = s.layout == Layout::Flat; radial = s.layout == Layout::Radial; two = s.kind == Kind::TwoStroke && !s.uniflow; vee = isV && !vr; const bool sided = isV || flat, w = s.narrow > 0; tight = vr || w;
        int slots = 0; for (auto& c : s.cyl) slots = std::max(slots, c.slot + 1);
        half = sided ? s.bankAngle / 2 : 0; const double L = s.rod, r0 = s.stroke / 2, bore = s.bore, pitch = bore * (vr ? 1.6 : w ? 0.8 : 1.2), deck = r0 + L + bore * 0.28, tall = deck + bore * 0.62;

        // ---- how it lies ----------------------------------------------------------------
        // Two rods share a crankpin when both pistons reach the top as the firing order says: that decides which bank is on which side.
        const auto gap = [&](double sign) { double g = 0; for (auto& c : s.cyl) { if (c.side) continue; for (auto& d : s.cyl) if (d.slot == c.slot && d.side) { g = std::max(g, angle(-2 * half * sign - c.fire + d.fire)); break; } } return g; };
        const auto near = [&](int side) { double h = 1e9; for (auto& c : s.cyl) if (c.side == side) h = std::min(h, c.header); return h; };
        const bool flip = flat ? s.blown == Blown::Turbo && near(0) < near(1) : vee && gap(-1) < gap(1) - 1;       // a flat engine shows the side its turbo is on
        // A car carries its crank lengthwise. A motorcycle carries it across, cylinder 1 in front, and a single is best seen along its crank too.
        across = s.bike || n == 1; S = !across ? Z : s.bike && (!isV || flip) ? X * -1 : X; A = cross(Y, S);
        lean = across && n == 2 && half >= 40 ? 35 : 0;                                                   // an L-twin: one cylinder lies forward, the other stands
        const bool below = flat && s.train == Valvetrain::Pushrods; const double top = deck + bore * 1.06, foot = below ? r0 + bore * 0.81 : (r0 + bore * 0.323) * 1.18, tilt = (vr ? 0 : half) * RAD, high = radial ? tall * 1.72 : flat ? bore * 3 : top * std::cos(tilt) + bore * (w ? 1.2 : 0.57) * std::sin(tilt) + std::max(foot, bore * s.wheels);
        const double width = flat || radial ? tall * 2 : isV ? tall * 1.5 : bore * 2.6; k = std::min(1.62 / std::max({slots * pitch * 1.25, width * 0.86, bore * 2.2}), 1.30 / high);
        B = bore * k; P = pitch * k; R = r0 * k; LL = L * k; D = deck * k; cr = R + B * 0.323; span = slots * P; under = foot * k; low = radial ? -(D + B * 1.06) : -std::max(under, B * s.wheels);
        face = B * (tight ? 1.14 : two ? (s.finned ? 0.67 : 0.575) : s.train == Valvetrain::SideValves ? 1.07 : 0.56);

        // ---- each cylinder's place ---------------------------------------------------
        for (int i = 0; i < n; ++i) {
            const auto& c = s.cyl[i]; Place p; const double sign = (c.side ? 1 : -1) * (flip ? -1 : 1), at = c.slot % 2 ? 1 : -1, mid = radial ? (c.num - 1) * 360.0 / n : sided ? sign * half + lean : 0, a = mid + (w ? at * s.narrow / 2 : 0), out = vee || flat ? sign : 1; p.i = i; p.a = a; p.sign = sign; p.lane = w ? sign * 2 + at : sign; p.off = vr ? sign * B * 0.154 : w ? at * B * 0.19 : 0; p.fire = c.fire; p.bank = c.bank; p.slot = c.slot;
            p.u = Y * std::cos(a * RAD) + S * std::sin(a * RAD); p.w = cross(A, p.u); p.x = -span / 2 + P * (c.slot + 0.5) + (vr ? sign * P * 0.25 : sided ? sign * B * 0.15 : 0); p.axis = A * p.x; p.ex = p.w * out; p.hu = vr ? Y : w ? Y * std::cos(mid * RAD) + S * std::sin(mid * RAD) : p.u; p.hw = vr ? S : w ? cross(A, p.hu) : p.w; p.hx = p.hw * out; p.o = mad(p.axis, p.w, p.off); p.pin = a + std::asin(p.off / (R + LL)) / RAD - c.fire; place.push_back(p);
        }
        double most = 0; for (auto& c : place) most = std::max(most, std::fabs(c.x));
        length = radial ? B * 0.6 : most + B * 0.545; xEnd = span / 2 + B * (radial ? 0.45 : 0.3); nose = across && vee && s.train == Valvetrain::Pushrods ? length + B * 0.50 : xEnd + (s.geared ? B * 0.12 : 0);      // in front of the gears if there are any
        cam = camAt();
        crankshaft();
        if (radial) star(); else rods();
        casings();
        if (!two) fitValves(*this);
        sparks();
        ends();
        if (radial) breathers(); else if (!s.flap) inlet();
        if (s.blown == Blown::Roots && !s.propeller) { if (s.wheel) scroll(); else blower(); }
        this->near = place[0].bank; for (auto& c : place) if (c.sign > 0) { this->near = c.bank; break; }
        const bool side = s.train == Valvetrain::SideValves; for (auto& c : place) port.push_back({tight ? head(c, D + B * 0.217, face) : by(c, D + B * (two ? -0.34 : side ? -0.26 : 0.217), face, side ? B * 0.235 : 0), c.hx, c});
        fitGas(*this); for (auto& p : pistons) gas[p.c->i].under = p.piston;
    }

    // Where a camshaft in the block turns: in the valley of a V, under a boxer, beside a row of cylinders, round the crank of a star.
    V3 camAt() const {
        const double far = cr + B * 0.25, side = s.train == Valvetrain::SideValves ? 1 : -1; if (s.train == Valvetrain::Overhead || radial) return {};
        return vee && across ? Y * (B * 0.45) : vee ? Y * (far + std::max(0.0, R - B * 0.55) * 2.2) : flat ? Y * -far : S * (side * B * 0.80) + Y * std::sqrt(std::max(B * B * 0.1, far * far - B * B * 0.64));
    }

    // ---- the crank: a pin for every rod, or one for two where their angles meet, and a web on either side ------------
    void crankshaft() {
        const bool pairs = vee || flat; Geo g; const double jr = B * 0.17, pr = B * 0.146; back = across ? (A.z > 0 ? -1 : 1) : flat && s.rear ? -1 : 1; const double e0 = back > 0 ? -nose : -xEnd, e1 = back > 0 ? xEnd : nose;
        const double w0 = B * (radial ? 0.27 : pairs ? 0.25 : vr ? 0.11 : 0.12), th = B * (vr ? 0.12 : 0.13), rw = std::min({R + B * 0.19, LL - R - B * 0.24, cr - B * 0.07}); std::vector<double> journals{e0 - B * 0.12}; Outline cheek;
        for (int j = 0; j <= 8; ++j) { const double a = (0.5 - j / 8.0) * PI; cheek.push_back({std::sin(a) * pr * 1.3, R + std::cos(a) * pr * 1.3}); }
        cheek.push_back({-jr * 1.3, 0}); for (int j = 0; j <= 10; ++j) { const double a = (200 + j * 14) * RAD; cheek.push_back({std::cos(a) * rw, std::sin(a) * rw}); } cheek.push_back({jr * 1.3, 0});
        const auto at = [&](double x, double d) { return V3{x, std::cos(d * RAD) * R, std::sin(d * RAD) * R}; }; const auto web = [&](double x, double a) { const V3 d = norm(at(0, a)); g.put(Geo().extrude(cheek, -th / 2, th / 2, true, P2{0, 0}), frame({x, 0, 0}, cross(X, d), d, X)); };
        std::vector<std::vector<const Place*>> throws; for (auto& c : place) { if (radial && !throws.empty()) break; auto t = throws.end(); if (pairs) t = std::find_if(throws.begin(), throws.end(), [&](auto& q) { return q[0]->slot == c.slot; }); if (t != throws.end()) t->push_back(&c); else throws.push_back({&c}); }
        for (auto& t : throws) std::stable_sort(t.begin(), t.end(), [](auto* a, auto* b) { return a->x < b->x; });
        std::stable_sort(throws.begin(), throws.end(), [](auto& a, auto& b) { return a[0]->x < b[0]->x; });
        for (auto& t : throws) {
            const Place &a = *t[0], &last = *t.back(); const bool more2 = t.size() > 1; const double x = more2 ? (a.x + t[1]->x) / 2 : a.x, more = w0 + B * 0.02; const bool split = more2 && angle(a.pin - t[1]->pin) > 1;
            g.rod(at(x - more, a.pin), at(split ? x : x + more, a.pin), pr, 18);
            if (split) {                                                                  // two pins, and a thin web between them
                const Place& b = *t[1]; g.rod(at(x, b.pin), at(x + more, b.pin), pr, 18);
                const V3 p = at(x, a.pin), q = at(x, b.pin); const double h = std::atan2(q.y - p.y, q.z - p.z); Outline pts; for (int j = 0; j < 18; ++j) { const V3 e = j < 9 ? q : p; const double r = h - PI / 2 + (j < 9 ? j : j - 1) / 8.0 * PI; pts.push_back({e.z + std::cos(r) * pr * 1.25, e.y + std::sin(r) * pr * 1.25}); }
                g.put(Geo().extrude(pts, -B * 0.05, B * 0.05), frame({x, 0, 0}, Z, Y, X));
            }
            web(x - w0 - th / 2, a.pin); web(x + w0 + th / 2, last.pin); journals.push_back(x - w0 - th * 0.9); journals.push_back(x + w0 + th * 0.9);
        }
        journals.push_back(e1 + B * 0.12); for (size_t j = 0; j + 1 < journals.size(); j += 2) if (journals[j + 1] > journals[j]) g.rod({journals[j], 0, 0}, {journals[j + 1], 0, 0}, jr, 20);
        turns(add("crank", g.mesh(), still(), Style().rough(0.25).out({0, -0.55, 0})), 1);
    }

    // ---- pistons and rods ------------------------------------------------------------
    std::shared_ptr<Mesh> pistonMesh() const {
        const double r = B * 0.485, h = B * (radial ? 0.27 : 0.42); Outline p = s.diesel ? Outline{{0, -B * 0.04}, {r * 0.40, -B * 0.09}, {r * 0.58, 0}} : Outline{{0, 0}};
        for (P2 q : Outline{{r * 0.95, 0}, {r, -B * 0.02}, {r, -B * 0.08}, {r * 0.965, -B * 0.08}, {r * 0.965, -B * 0.11}, {r, -B * 0.11}, {r, -B * 0.16}, {r * 0.965, -B * 0.16}, {r * 0.965, -B * 0.19}, {r, -B * 0.19}, {r, -h}, {r * 0.86, -h}}) p.push_back(q);
        return Geo().lathe(p, 28).mesh();
    }
    // A rod of length l up from the origin: an eye of radius r there and a small one with the piston's pin at the top. from: where its shank starts.
    Geo shank(double l, double r, double wide, double from) const {
        Geo g; const auto eye = [&](double y, double a, double b) { g.put(Geo().lathe({{a, -wide}, {b, -wide}, {b, -wide}, {b, wide}, {b, wide}, {a, wide}, {a, wide}, {a, -wide}}, 20), frame({0, y, 0}, Z, X, Y)); }; const double to = l - B * 0.12, z0 = std::min(r * 0.55, B * 0.12), z1 = B * 0.07;
        if (r > 0) eye(0, r * 0.64, r);
        eye(l, B * 0.085, B * 0.15); g.rod({-B * 0.36, l, 0}, {B * 0.36, l, 0}, B * 0.08, 14);
        g.put(Geo().extrude({{z0, from}, {z1, to}, {-z1, to}, {-z0, from}}, -B * 0.03, B * 0.03), frame({}, Z, Y, X));
        const double side = std::hypot(to - from, z0 - z1); for (int q : {-1, 1}) g.put(Geo().box(0, 0, 0, B * 0.13, side, B * 0.03), frame({0, (from + to) / 2, q * (z0 + z1) / 2}, X, {0, (to - from) / side, q * (z1 - z0) / side}, {0, -q * (z1 - z0) / side, (to - from) / side}));
        return g;
    }
    void rods() {
        const auto piston = pistonMesh(); Geo g = shank(LL, B * 0.235, B * 0.075, B * 0.18);
        for (int q : {-1, 1}) g.box(0, 0, q * B * 0.205, B * 0.10, B * 0.20, B * 0.06);              // the bolts that hold the cap on
        const auto mesh = g.mesh(); for (auto& c : place) hangPiston(c, piston, mesh, LL, 0);
    }
    void hangPiston(const Place& c, const std::shared_ptr<Mesh>& piston, const std::shared_ptr<Mesh>& mesh, double longer, double hang) {
        Item* p = add("piston", piston, frame(c.o, A, c.u, c.w), Style().color(ALLOY).rough(0.35).out(c.u * 0.18).quick().lamp().cyl(c.i)); pistons.push_back({&c, longer, hang, p, add("rod", mesh, frame(c.o, A, c.u, c.w), Style().color(IRON).out(c.u * (radial ? 0 : 0.02)).quick().cyl(c.i))});
    }
    // A star of cylinders has one crankpin: a master rod sits on it, and the others hang on pins around its big end.
    void star() {
        const auto piston = pistonMesh(); const double hang = B * 0.36, rim = hang + B * 0.115; const int n = static_cast<int>(place.size()); Geo g = shank(LL, 0, B * 0.055, B * 0.22); const auto link = shank(LL - hang, B * 0.105, B * 0.055, B * 0.08).mesh();
        for (int q : {-1, 1}) g.put(Geo().lathe({{B * 0.23, 0}, {B * 0.23, B * 0.065}, {B * 0.23, B * 0.065}, {rim, B * 0.065}, {rim, B * 0.065}, {rim, B * 0.10}, {rim, B * 0.10}, {B * 0.155, B * 0.10}, {B * 0.155, B * 0.10}, {B * 0.155, 0}, {B * 0.23, 0}}, 36), frame({}, Z, X * q, Y));
        for (int j = 1; j < n; ++j) { const double a = static_cast<double>(j) * TURN / n; const V3 p{0, std::cos(a) * hang, std::sin(a) * hang}; g.rod(p + V3{-B * 0.12, 0, 0}, p + V3{B * 0.12, 0, 0}, B * 0.055, 10); }
        const auto master = g.mesh(); const Place* first = &place[0]; for (auto& c : place) if (c.a < first->a) first = &c;
        hangPiston(*first, piston, master, LL, 0); for (auto& c : place) if (&c != first) hangPiston(c, piston, link, LL - hang, hang);
    }

    // ---- casings, drawn as ghosts --------------------------------------------------------
    void shell(const char* name, const Geo& g, const M4& m, V3 out, int cyl = -1) { add(name, g.mesh(), m, Style().shell().out(out).cyl(cyl)); }
    M4 slab() const { return frame({}, S, Y, A * -1); }
    static Outline both(Outline p) { for (size_t k = p.size(); k-- > 0;) p.push_back({-p[k].x, p[k].y}); return p; }
    void block(const Outline& p, P2 mid) { shell("block", Geo().extrude(p, -length, length, true, mid), slab(), {0, flat ? 0 : 0.3, 0}); }
    void casings() {
        const bool rods = s.train == Valvetrain::Pushrods, side = s.train == Valvetrain::SideValves, end = rods && (radial || (vee && across)); const double l = length, hw = B * (tight ? 1.08 : 0.571), sn = std::sin(half * RAD), cs = std::cos(half * RAD); const int n = static_cast<int>(place.size()); const double meet = radial ? std::tan(PI / n) : vee ? sn / cs : 0;
        const double foot = std::max({LL - R - B * 0.05, meet > 0 ? B * 0.54 / meet : 0, flat ? cr * 1.02 : 0}); const auto liner = Geo().lathe({{B * 0.52, foot}, {B * 0.52, D}}, 32).mesh();
        for (auto& c : place) add("liner", liner, frame(c.o, A, c.u, c.w), Style().shell().out(c.u * 0.36).cyl(c.i));
        if (s.finned) {
            Geo g; const double y0 = flat ? cr * 1.36 : meet > 0 ? std::max(foot, B * 0.68 / meet) : foot + B * 0.05, y1 = D - B * 0.05; const int many = static_cast<int>(std::lround(clamp((y1 - y0) / (B * 0.11), 6, 11)));
            for (int j = 0; j < many; ++j) { const double y = mix(y0, y1, static_cast<double>(j) / (many - 1)); g.lathe({{B * 0.53, y}, {B * 0.66, y}, {B * 0.66, y}, {B * 0.66, y + B * 0.018}, {B * 0.66, y + B * 0.018}, {B * 0.53, y + B * 0.018}}, 30); }
            const auto m = g.mesh(); for (auto& c : place) add("fins", m, frame(c.o, A, c.u, c.w), Style().shell().out(c.u * 0.36).cyl(c.i));
        }
        // heads and covers, one to a bank
        std::vector<Banked> banks; for (auto& c : place) { auto b = banks.end(); if (!radial) b = std::find_if(banks.begin(), banks.end(), [&](auto& q) { return vr || q.sign == c.sign; }); if (b != banks.end()) b->list.push_back(&c); else banks.push_back({c.sign, {&c}, c.hu, c.hw}); }
        const auto reach = [](const Banked& b) { double lo = 1e9, hi = -1e9; for (auto* c : b.list) { lo = std::min(lo, c->x); hi = std::max(hi, c->x); } return P2{lo, hi}; };
        for (auto& b : banks) {
            const auto [lo, hi] = reach(b); const double len0 = radial ? B * 1.05 : hi - lo + B * (vr ? 0.98 : 1.17), wide = B * (tight ? 2.24 : side ? 1.63 : 1.12), cw = wide / 2 + B * (tight ? 0.12 : 0.04), top = two || side ? 0.36 : s.narrow > 0 ? 0.47 : 0.52; const V3 at = A * ((lo + hi) / 2);
            shell("head", Geo().box(0, D + B * top / 2, side ? B * 0.255 : 0, len0, B * top, wide), frame(at, A, b.u, b.w), b.u * 0.62, radial ? b.list[0]->i : -1);
            const double z = len0 / 2 - std::min(len0 * 0.01, B * 0.072), z0 = end && !radial ? (lo + hi) / 2 - l - B * 0.44 : -z, z1 = radial && end ? B * 0.90 : z;                        // a star's rocker boxes reach forward to the pushrods, a motorcycle's toward you
            if (!two && !side) shell("cover", Geo().extrude({{-cw, 0}, {cw, 0}, {cw, B * 0.36}, {cw - B * 0.21, B * 0.53}, {-cw + B * 0.21, B * 0.53}, {-cw, B * 0.36}}, z0, z1), frame(mad(at, b.u, D + B * (top + 0.01)), b.w, b.u, A * -1), b.u * 1.05, radial ? b.list[0]->i : -1);
        }
        // the block, and the crankcase under it
        if (radial) {
            Outline pts; for (int j = n - 1; j >= 0; --j) { const double a = (0.25 - (j + 0.5) / n) * TURN, r = foot / std::cos(PI / n); pts.push_back({std::cos(a) * r, std::sin(a) * r}); } shell("case", Geo().extrude(pts, -l, l), slab(), {});
            Geo g; shell("case", round(g, -l, -1, {{B * 1.24, 0}, {B * 1.24, B * 0.32}, {B * 0.44, B * 0.58}, {B * 0.24, B * 0.58}}, 36), still(), {-0.25, 0, 0}); return;
        }
        if (flat) {
            const double z = s.finned ? cr * 1.34 : D - B * 0.01, y = s.finned ? B * 0.45 : hw; Outline p{{cr * 0.86, -under}}; if (!s.finned) p.push_back({cr * 1.05, -hw}); p.push_back({z, -y}); p.push_back({z, y}); if (!s.finned) p.push_back({cr * 1.05, hw}); p.push_back({cr * 0.8, cr * 1.02}); block(both(p), {0, 0}); return;
        }
        if (across && vee) {                                                       // a round crankcase; finned barrels stand on two faces of it
            Outline pts; for (int j = 0; j < 20; ++j) { const double a = (j + 0.5) / 20 * TURN; pts.push_back({std::cos(a) * cr * 1.13, std::max(-cr * 1.12, std::sin(a) * cr * 1.13)}); }
            if (s.finned) { for (auto& c : place) for (int q : {-1, 1}) { const V3 p = mad(c.u * (foot + B * 0.04), c.w, q * B * 0.60); pts.push_back({dot(p, S), p.y}); } pts = hull(pts); }
            shell("case", Geo().extrude(pts, -l, l), slab(), {});
            if (end) { Outline o; for (int j = 0; j < 24; ++j) { const double a = j / 12.0 * PI; o.push_back({std::cos(a) * B * 0.27, std::sin(a) * B * 0.27}); o.push_back({std::cos(a) * B * 0.38, B * 0.45 + std::sin(a) * B * 0.38}); } shell("case", Geo().extrude(hull(o), -l - B * 0.44, -l), slab(), A * 0.4); }          // the cams' own chest
            if (!s.finned) for (auto& b : banks) { const auto [lo, hi] = reach(b); shell("block", Geo().box(0, (D + cr * 0.95) / 2, 0, hi - lo + B * 1.17, D - cr * 0.95, hw * 2), frame(A * ((lo + hi) / 2), A, b.u, b.w), b.u * 0.3); }
            return;
        }
        if (vee) {
            const double wide = std::max(cr * 1.1, hw / cs), y = std::max(0.0, (wide - hw * cs) / sn * cs - hw * sn), floor = rods ? cr + B * 0.55 : cr - B * 0.07; const auto p = [&](double t, double e) { return P2{t * sn + e * cs, t * cs - e * sn}; }; const P2 inner = rods || floor > hw / sn ? P2{(floor - hw * sn) / cs * sn - hw * cs, floor} : P2{0.0001, hw / sn};       // the valley, with a floor over the camshaft, or over the crank where the V is wide
            block(both({{wide, 0}, {wide, y}, p(D, hw), p(D, -hw), inner}), {0, hw / sn * 0.4}); sump(wide); return;
        }
        // A long stroke swings its rods out further than the bore is wide: there the wall comes in higher up.
        const auto swing = [&](double y) { double far = 0; for (int a = 30; a <= 120; a += 5) { const double q = R * std::sin(a * RAD); far = std::max(far, q * (1 - (y - R * std::cos(a * RAD)) / std::sqrt(LL * LL - q * q))); } return far + B * 0.14; }; double neck = cr * 1.05; while (swing(neck) > hw) neck += B * 0.05;
        const double sk = std::max(cr * 1.1, hw), c = s.train == Valvetrain::Overhead ? 0 : cam.y; const Outline plain = s.finned ? Outline{{sk, 0}, {sk, cr * 0.35}, {B * 0.6, foot + B * 0.03}} : sk > hw ? Outline{{sk, 0}, {sk, cr * 0.35}, {hw, neck}, {hw, D}} : Outline{{sk, 0}, {hw, D}};
        Outline right = side ? Outline{{sk, 0}, {face, std::max(B * 0.1, c - B * 0.24)}, {face, D}} : plain; const Outline left = rods ? Outline{{sk, 0}, {std::max(sk, B * 1.04), std::max(B * 0.1, c - B * 0.24)}, {B * 1.04, c + B * 0.14}, {B * 0.86, c + B * 0.42}, {B * 0.60, D - B * 0.10}, {hw, D}} : plain;
        for (size_t j = left.size(); j-- > 0;) right.push_back({-left[j].x, left[j].y});
        block(right, {0, cr}); sump(sk);
    }
    void sump(double w) { shell("case", Geo().extrude({{-w, 0}, {-w, -cr * 0.35}, {-cr * 0.8, -cr * 1.18}, {cr * 0.8, -cr * 1.18}, {w, -cr * 0.35}, {w, 0}}, -length, length), slab(), {0, -0.9, 0}); }

    void sparks() {
        Geo g = Geo().lathe({{0, 0}, {B * 0.05, 0}, {B * 0.05, B * 0.12}, {B * 0.09, B * 0.14}, {B * 0.09, B * 0.30}, {B * 0.06, B * 0.32}, {B * 0.06, B * 0.54}, {B * 0.10, B * 0.56}, {B * 0.10, B * 0.68}, {0, B * 0.68}}, 14); const bool side = s.train == Valvetrain::SideValves, beside = row && !side;
        g.rod({0, 0, 0}, {0, -B * 0.022, 0}, B * (s.diesel ? 0.022 : 0.012), 8); if (!s.diesel) g.box(B * 0.042, -B * 0.028, 0, B * 0.014, B * 0.056, B * 0.022).box(B * 0.018, -B * 0.051, 0, B * 0.062, B * 0.012, B * 0.022);      // the wire in the middle, and the strap the spark jumps to
        const auto plug = g.mesh();
        for (auto& c : place) {
            const V3 u = beside ? norm(mad(c.u, c.ex, -to * 0.25)) : c.u, at = by(c, D + B * (two || side ? 0.05 : tight ? 0.13 : 0.10), beside ? -to * B * 0.18 : side ? B * 0.40 : 0, s.valves == 2 && !row ? B * 0.14 : 0);                 // beside a row of valves, or between two rows
            add("plug", plug, frame(at, A, u, cross(A, u)), Style().color(s.diesel ? STEEL : ALLOY).out(c.u * 0.85).quick().lamp().cyl(c.i)); gas.emplace_back(); gas.back().tip = at; gas.back().lit = {items.back().get()};                  // it stands still, but its light comes and goes
        }
    }

    // ---- flywheel, pulley, propeller ----------------------------------------------------------------
    void ends() {
        const double jr = B * 0.17, fr = cr * 1.15, e = B * 0.03, t = back;
        if (s.propeller) {
            Geo pg; const double reach = std::min(1.9, (D + B * 0.62) * 1.25), ahead = B * (radial ? 0.75 : 0.35);
            pg.lathe({{0, -B * 0.9}, {B * 0.16, -B * 0.74}, {B * 0.30, -B * 0.4}, {B * 0.34, 0}, {B * 0.34, 0}, {B * 0.12, 0}, {B * 0.12, 0}, {B * 0.12, ahead - B * 0.1}}, 28);
            for (int j = 0; j < s.blades; ++j) {
                const double a = static_cast<double>(j) / s.blades * TURN; const V3 d{std::cos(a), 0, std::sin(a)}, c = cross(Y, d); Geo g; const int N = 12;
                for (int q = 0; q <= N; ++q) { const double f = static_cast<double>(q) / N, w = B * (0.12 + 0.30 * std::sin(PI * std::min(1.0, f * 0.8 + 0.15))) * (f > 0.92 ? 0.6 : 1), tw = mix(0.95, 0.35, f); const V3 m = d * (B * 0.25 + f * reach) + V3{0, -B * 0.3, 0}, v = c * (std::cos(tw) * w) + V3{0, std::sin(tw) * w, 0}, nn = norm(cross(d, v)); g.vert(m - v, nn, f); g.vert(m + v, nn, f); }
                for (uint32_t q = 0; q < static_cast<uint32_t>(N); ++q) { const uint32_t b = q * 2; g.tri(b, b + 1, b + 2); g.tri(b + 2, b + 1, b + 3); }
                pg.put(g, here());
            }
            turns(add("prop", Geo().put(pg, frame({-xEnd - ahead, 0, 0}, Y, X, Z)).mesh(), still(), Style().color(STEEL).rough(0.5).out({-0.5, 0, 0})), s.propGear);
            return impeller(radial ? length + B * 0.03 : xEnd - B * 0.10);
        }
        if (s.wheels > 0) {                                                          // two big ones on spokes, heavy at the rim, where weight does most
            const double r = B * s.wheels, w = B * 0.40; for (double q : {t, -t}) {
                Geo g; const double x = q * (q == t ? xEnd : nose); round(g, x, q, {{r * 0.90, 0}, {r, 0}, {r, 0}, {r, w}, {r, w}, {r * 0.90, w}, {r * 0.90, w}, {r * 0.90, 0}}, 72); round(g, x, q, {{0, w * 0.1}, {B * 0.34, 0}, {B * 0.34, 0}, {B * 0.34, w}, {B * 0.34, w}, {0, w}}, 28);
                for (int j = 0; j < 6; ++j) { const double a = j / 6.0 * TURN; const V3 d{0, std::cos(a), std::sin(a)}, m{x + q * w / 2, 0, 0}; g.rod(mad(m, d, B * 0.25), mad(m, d, r * 0.93), B * 0.09, 12); }
                turns(add("flywheel", g.mesh(), still(), Style().color(IRON).rough(0.5).out(A * (0.35 * q))), 1);
            }
            return;
        }
        Geo g; round(g, xEnd * t, t, {{jr, 0}, {fr * 0.96, 0}, {fr * 0.96, 0}, {fr, e}, {fr, e * 4}, {fr * 0.96, e * 5}, {fr * 0.96, e * 5}, {fr * 0.80, e * 5}, {fr * 0.78, e * 3.6}, {fr * 0.46, e * 3.6}, {fr * 0.44, e * 5}, {jr, e * 5}}, 48);
        for (int j = 0; j < 6; ++j) { const double a = j / 6.0 * TURN; g.put(Geo().lathe({{0, 0}, {fr * 0.07, 0}, {fr * 0.07, 0}, {fr * 0.07, e}, {fr * 0.07, e}, {0, e}}, 10), frame({t * (xEnd + e * 5), std::cos(a) * fr * 0.33, std::sin(a) * fr * 0.33}, Y, X * t, Z)); }
        turns(add("flywheel", g.mesh(), still(), Style().color(IRON).rough(0.35).out(A * (0.35 * t))), 1);
        const auto belt = rotors(); const double q = belt && belt->r0 > 0 ? belt->r0 : B * (across ? 0.26 : 0.42); Geo p; Style look = Style().color(IRON).out(A * ((nose > xEnd ? -0.6 : -0.3) * t)); if (belt && belt->r0 > 0) { look.it.part = Group::Drive; look.apart(X * (-t * (belt->o.L + 191) * belt->k)); } round(p, -t * nose, -t, {{0, 0}, {q, 0}, {q, 0}, {q * 0.88, B * 0.05}, {q, B * 0.10}, {q, B * 0.10}, {q * 0.7, B * 0.10}, {q * 0.66, B * 0.07}, {0, B * 0.07}}, 30);
        p.box(-t * (nose + B * 0.09), q * 0.42, 0, B * 0.04, q * 0.5, B * 0.045); turns(add("pulley", p.mesh(), still(), look), 1);
    }
    // An aircraft engine's blower: a wheel in a drum behind the crankcase. Gears spin the real one seven times faster than this.
    void impeller(double x) {
        const double r = drum = cr * 1.2; drumX = x; Geo o, g;
        add("drum", round(o, x, 1, {{0, 0}, {r, 0}, {r, 0}, {r * 1.04, B * 0.1}, {r * 1.04, B * 0.5}, {r * 0.9, B * 0.6}, {r * 0.9, B * 0.6}, {r * 0.42, B * 0.6}, {r * 0.38, B * 0.9}}, 36).mesh(), still(), Style().shell().out({0.4, 0, 0}).apart({B * 1.4, 0, 0}));
        round(g, x + B * 0.14, 1, {{0, 0}, {r * 0.80, 0}, {r * 0.80, 0}, {r * 0.80, B * 0.03}, {r * 0.34, B * 0.12}, {r * 0.20, B * 0.38}, {0, B * 0.42}}, 32);
        const int blades = s.wheel ? s.pockets : 12; for (int j = 0; j < blades; ++j) { const double a = j / static_cast<double>(blades) * TURN, c = std::cos(a), q = std::sin(a); g.put(Geo().extrude({{r * 0.24, B * 0.10}, {r * 0.79, B * 0.02}, {r * 0.79, B * 0.12}, {r * 0.34, B * 0.40}, {r * 0.22, B * 0.38}}, -B * 0.012, B * 0.012), frame({x + B * 0.14, 0, 0}, {0, c, q}, X, {0, q, -c})); }
        turns(add("impeller", g.mesh(), still(), Style().color(ALLOY).rough(0.25).out({0.4, 0, 0})), s.wheel ? s.drive : 1);
    }

    // ---- intake: a plenum, and a runner to each port on the cool side --------------------------------
    Geo tank(double r, double l) const { return Geo().lathe({{0, -l}, {r * 0.75, -l}, {r, -l + r * 0.4}, {r, l - r * 0.4}, {r * 0.75, l}, {0, l}}, 24); }
    void inlet() {
        const int n = static_cast<int>(place.size()); const double flow = B * 0.13, rr = B * (n < 3 ? 0.27 : 0.33); const auto size = rotors(); const bool wheel = s.wheel && !s.propeller, roots = size && !size->low, side = s.train == Valvetrain::SideValves; const double reach = std::max(span * (s.narrow > 0 ? 1 : 0.94), B * 1.1); const V3 M = Y * std::cos(lean * RAD) + S * std::sin(lean * RAD), N = cross(A, M); const double hi = s.uniflow ? D - R * 2 + B * 0.12 : D + B * (two ? -0.46 : 0.217), f = B * (tight ? 1.14 : two ? (s.finned ? 0.67 : 0.575) : 0.56);
        const double h = (D + B * 0.217) * std::cos(half * RAD) + B * (tight ? 1.14 : 0.56) * std::sin(half * RAD) + B * 0.62, cool = -f - B * 1.06; const V3 up = vee || flat ? M : side ? S : S * -1;
        const V3 middle = vee ? M * (roots ? size->y - size->half + B * 0.1 : h) : flat ? Y * (B * 1.62) : side ? Y * (D + B * 0.34) + S * (face + B * 0.62) : Y * (D + B * (two ? 0.1 : 0.5)) + S * cool;
        // where the air comes in: at the end away from the flywheel, or next to a turbo that sits behind the engine; on a motorcycle behind the plenum or above it, on a Harley at your side
        std::set<int> all; for (auto& c : s.cyl) all.insert(c.bank); const bool beside = vee || flat; const double e = s.blown == Blown::Turbo && beside && all.size() < 2 ? 1 : -1; const V3 fly = roots ? Y * 0.9 : up * (beside ? 0.9 : side ? 0.7 : 0.6);
        if (!s.propeller && !size) mouth = wheel && across ? Mouth{mad(middle, Y, -rr * 0.9), Y * -1, {}, fly, 0, true} : !across ? Mouth{mad(middle, X, e * reach / 2), X * e, beside ? Z : Y * -1, fly, beside ? std::max(B * 0.34, length + B * 0.16 - reach / 2) : 0, true}
            : !vee ? Mouth{mad(middle, S, -rr * 0.9), norm(S * -1 + Y * 0.35), {}, fly, 0, true} : s.train == Valvetrain::Pushrods ? Mouth{mad(middle, A, -back * reach / 2), A * -back, {}, fly, 0, true} : Mouth{mad(middle, M, rr * 0.9), M, {}, fly, 0, true};
        plenum = middle; if (!roots) add("plenum", tank(rr, reach / 2).mesh(), frame(middle, Y, A, S), Style().color(DARK).rough(0.7).out(fly));
        if (s.propeller) add("trunk", Geo().pipe({{drumX + B * 0.30, drum, 0}, {drumX + B * 0.30, h, 0}, {reach / 2 - rr * 0.1, h, 0}}, B * 0.22, B * 0.4, 16).mesh(), here(), Style().color(DARK).rough(0.7).out(M * 0.9));
        for (auto& c : place) {
            const V3 at = c.axis + middle; std::vector<V3> way;
            if (side) { const V3 p = by(c, D - B * 0.26, face, -B * 0.235); way = {p, mad(p, S, B * 0.22), p + V3{0, B * 0.42, B * 0.40}, p + V3{0, B * 0.55, B * 0.46}}; }
            else {
                const V3 p = tight ? head(c, hi, -f) : by(c, hi, -f), o = c.hx * -1; if (!c.i) let0 = p;
                way = roots ? std::vector<V3>{p, mad(p, o, B * 0.27), mad(mad(at, N, c.sign * B * 0.34), M, -B * 0.35), mad(mad(at, N, c.sign * B * 0.34), M, -B * 0.05)}
                    : vee ? std::vector<V3>{p, mad(p, o, B * 0.27), mad(mad(at, N, c.sign * rr * 0.62), M, -rr * 0.75), mad(at, N, c.sign * rr * 0.3)} : flat ? std::vector<V3>{p, mad(p, o, B * 0.62), mad(at, N, c.sign * (hi - B * 0.8)), mad(at, N, c.sign * rr * 0.7)} : std::vector<V3>{p, mad(p, o, B * 0.40), mad(at, S, rr + B * 0.22), mad(at, S, rr * 0.7)};
            }
            runner(c.i, way, flow, B * 0.3, up * (vee || flat ? 0.8 : side ? 0.5 : 0.45));
        }
    }
    void runner(int i, const std::vector<V3>& way, double r, double bend, V3 out, double rough = 0.5) { add("runner", Geo().pipe(way, r, bend, 12).mesh(), here(), Style().color(COLD).rough(rough).wave(&suck[i]).cold().out(out).cyl(i)); }
    void breathers() {                                                                // a star breathes from the drum behind it, one pipe to each head
        const double x = drumX + B * 0.30, r = drum * 1.02, h = D + B * 0.217;
        for (auto& c : place) runner(c.i, {by(c, h, -face), by(c, h, -B * 0.86), by(c, D + B * 0.05, -B * 0.86, B * 0.75), by(c, r + B * 0.3, -B * 0.42, x), by(c, r, -B * 0.32, x)}, B * 0.11, B * 0.25, c.u * 0.5 + V3{0.3, 0, 0});
    }

    // How big the rotors are follows from the air one turn of them moves: an M45's are 82 mm across and 121 long, for 737 cc. The old kind on a dragster or a truck
    // is longer and slimmer, and breathes through its top. Four lobes are twisted by 160 degrees, three by 60, and a screw's by more.
    struct Rotary { BlowerSize o; double k, half, r0, y, z; bool low; };
    std::optional<Rotary> rotors() const {
        if (s.blown != Blown::Roots || s.wheel || s.propeller) return {};
        const bool low = s.layout == Layout::Inline, old = s.geared || (!low && s.pockets == 6); const double wide = old ? 2.6 : 1.476, d = std::cbrt(s.liters * (s.kind == Kind::TwoStroke ? 1e6 : 5e5) * 1.05 * (1 + s.boost) / s.drive / 0.9056 / wide), mm = 0.001 * B / s.bore, small = std::cbrt(d / 82); const int n = s.screw ? s.pockets : s.pockets / 2;
        const double p = s.geared ? 0 : old ? d * 0.42 : 32.75 * small, h = (d / 2 + 14) * mm;
        return Rotary{{d, d * wide, n, s.screw ? 3 : n, s.screw ? 170.0 : n > 3 ? 160.0 : 60.0, p, old && !low, low ? 1.0 : -1.0}, mm, h, p * s.drive * mm, low ? D - std::max(B * 1.05, (d * 0.84 + 9) * mm - B * 0.09) : (D + B * 0.62) * 0.94 - B * 0.42 + h, low ? -(B * 0.62 + h) : 0, low};
    }
    // On top of a V, blowing down, or beside a row of cylinders, one rotor above the other, blowing out and up into the plenum.
    void blower() {
        const Rotary size = *rotors(); const BlowerSize& o = size.o; const bool low = size.low; const double mm = size.k, r0 = size.r0, y = size.y, rate = s.drive, x0 = -back * (xEnd + B * 0.05), far = (xEnd + B * 0.05) / mm - o.L / 2 - 43; const V3 fly = low ? V3{0, 0, -0.6} : V3{0, 0.9, 0};      // far: from the case to the belt
        const Supercharger t = makeSupercharger(o, low && o.pulley > 0 ? std::min(far, 78.0) : far); const V3 ez = X * back, ey = low ? Z * -1 : Y * -1, ex = cross(ey, ez), c{x0 - back * t.plane * mm, y, size.z}; const M4 at0 = frame({}, ex * mm, ey * mm, ez * mm); const auto turn = [&](V3 p) { return ex * (p.x * mm) + (ey * (p.y * mm) + ez * (p.z * mm)); }; const auto to = [&](V3 p) { return c + turn(p); };
        for (auto& q : t.parts) { Style o1 = Style().color(q.color).rough(q.rough).out(fly).apart(turn(q.apart)); if (std::string(q.name) == "blower") o1.shell(); o1.opens(std::string(q.name) == "bypass"); Item* it = add(q.name, Geo().put(q.g, at0).mesh(), q.turns ? still() : frame(c, X, Y, Z), o1); if (q.turns) turns(it, rate * q.rate * back, to({q.x, 0, 0}), true); }
        const V3 gone = turn({0, 0, -o.L - 191}), out = to(t.outlet), drive = to({t.xa, 0, t.plane}); if (low) { const double w = out.z - B * 0.24; add("duct", Geo().pipe({out, {out.x, y, w}, {out.x, plenum.y, w}, {out.x, plenum.y, plenum.z - B * 0.2}}, B * 0.17, B * 0.24, 14).mesh(), here(), Style().color(COLD).rough(0.5).out(fly).apart(turn({0, 60, 0}))); }
        // the air goes round the outside of the rotors, never between them
        const double a = t.c / 2, h = o.L / 2, r = t.r; const auto way = [&](double q) { Points l{{0, 0, h + 110}, {0, 0, h + 30}, {q * a, -r * 0.6, h - 4}, {q * (a + r * 0.5), -r * 0.66, h * 0.5}, {q * (a + r * 0.83), 0, 0}, {q * (a + r * 0.5), r * 0.66, -h * 0.4}, {0, r + 4, 24 - h}, {0, r + 60, 22 - h}}; for (V3& p : l) p = to(p); return spread(l, mm * 8); }; ways.air = way(1); ways.pair = way(-1);
        if (!t.loop.empty()) {                                                  // the flap in the pipe round the rotors
            Geo d; d.lathe({{0, -0.6}, {11.4, -0.6}, {11.4, -0.6}, {11.4, 0.6}, {11.4, 0.6}, {0, 0.6}}, 24); d.rod({-13, 0, 0}, {13, 0, 0}, 1.6, 10); disc = {add("disc", Geo().put(d, frame({}, X * mm, Y * mm, Z * mm)).mesh(), frame(to(t.flap), X, Y, Z), Style().color(BRASS).rough(0.3).out(fly).apart(turn(t.flapApart))), to(t.flap), ez, ex}; Points l = t.loop; for (V3& p : l) p = to(p); ways.loop = spread(l, mm * 14);
        }
        if (o.top) mouth = {to({0, -size.half / mm, 0}), Y, X * -1, fly, 0, true}; else mouth = {to({0, 0, t.mouth}), ez, {}, fly, 0, true, turn({0, 0, 60})};
        if (s.geared) return gears({0, drive.y, drive.z}, rate, fly, gone);
        const double r1 = t.pulley * mm, yc = drive.y, zc = drive.z, over = std::atan2(yc, zc), part = std::acos((r0 - r1) / std::hypot(zc, yc));
        const auto belt = [&](double e) { Outline l; for (int j = 0; j <= 20; ++j) { const double q = over + part + (PI - part) * j / 10; l.push_back({std::cos(q) * (r0 + e), std::sin(q) * (r0 + e)}); } for (int j = 0; j <= 10; ++j) { const double q = over - part + part * j / 5; l.push_back({zc + std::cos(q) * (r1 + e), yc + std::sin(q) * (r1 + e)}); } return l; };
        add("belt", Geo().band(belt(B * 0.035), belt(B * 0.005), -mm * 11, mm * 11).mesh(), frame({x0, 0, 0}, Z, Y, X * -1), Style().color(DARK).rough(0.8).out({-0.5 * back, 0.2, 0}).apart(gone));
    }

    // A row of gears from the crank to what turns rate times as fast at at: the last is that much smaller, and one or three in between fill the way. They mesh as they turn.
    void gears(V3 at, double rate, V3 fly, V3 apart = {}) {
        const double x = -back * (xEnd + B * 0.05), s0 = dot(at, S), to = std::hypot(at.y, s0), way = std::atan2(s0, at.y), all = to / (B * 0.01); const int z0 = 40, z1 = static_cast<int>(std::lround(z0 / std::min(rate, 4.0))), many = all - z0 - z1 > 170 ? 3 : 1, zi = std::max(8, static_cast<int>(std::lround((all - z0 - z1) / (2 * many)))); const double one = 2 * to / (z0 + z1 + 2 * many * zi);
        double turn = 1, far = 0, first = way; int was = 0; for (int k = 0; k < many + 2; ++k) {                       // one: how much wider a gear gets for each tooth. first: where one of its teeth stands
            const int z = !k ? z0 : k > many ? z1 : zi; const double r = z * one / 2, step = TURN / z; Outline line; Geo g; if (k) { far += (was + z) * one / 2; first = way + PI - ((first - way) / (TURN / was) + 0.5) * step; turn *= -static_cast<double>(was) / z; }
            for (int j = 0; j < z; ++j) for (const P2 e : {P2{-0.34, -1.1}, P2{-0.15, 0.9}, P2{0.15, 0.9}, P2{0.34, -1.1}}) { const double t = first + (j + e.x) * step, q = r + e.y * one / 2; line.push_back({std::sin(t) * q, std::cos(t) * q}); }
            g.put(Geo().extrude(line, -B * 0.045, B * 0.045, true, P2{0, 0}), frame({x, 0, 0}, Z, Y, X)); round(g, x - B * 0.07, 1, {{0, 0}, {B * 0.07, 0}, {B * 0.07, 0}, {B * 0.07, B * 0.14}, {B * 0.07, B * 0.14}, {0, B * 0.14}}, 14);
            turns(add("gear", g.mesh(), still(), Style().color(k % 2 ? BRASS : STEEL).rough(0.3).apart(apart).out(A * (-0.55 * back) + fly * (0.4 * k / (many + 1)))), turn, Y * (std::cos(way) * far) + S * (std::sin(way) * far)); was = z;
        }
    }
    // A supercharger that throws the air outward: a wheel in a scroll like a turbo's, but on gears. Behind a motorcycle's cylinders, or in front of a V. It blows into the throttle.
    void scroll() {
        const V3 axis = across ? A * -back : X, at = across ? Y * (D - B * 1.16) + S * (-B * 1.22) : V3{-xEnd - B * 0.34, B * 1.35, 0}, away = across ? S * -1 : Z, fly = across ? S * -0.6 + Y * -0.5 : V3{-0.7, 0.2, 0}; const double mm = B * 0.0105; const V3 c = mad(at, axis, mm * 60);
        const ColdSide h = coldSide(0); const M4 at0 = frame(c, axis * mm, Y * mm, away * mm); const auto to = [&](V3 p) { return c + (axis * (p.x * mm) + (Y * (p.y * mm) + away * (p.z * mm))); }; const double dir = dot(cross(away, Y), A) > 0 ? 1 : -1, gear = -back * (xEnd + B * 0.05);
        add("compressor", Geo().put(h.g, at0).put(h.plate, at0).mesh(), here(), Style().color(ALLOY).rough(0.25).out(fly).apart(axis * (mm * -110)).opens(true));
        turns(add("impeller", Geo().put(coldWheel(), frame({}, away * mm, axis * -mm, Y * mm)).mesh(), still(), Style().color(BRIGHT).rough(0.2).out(fly)), s.drive * dir, mad(c, axis, mm * -49.4), true);
        Geo q; q.rod({gear, 0, 0}, {dot(mad(c, axis, -B * 0.45), A), 0, 0}, B * 0.05, 12); gears(across ? mad(at, A, -dot(at, A)) : V3{0, at.y, 0}, s.drive, fly, axis * (mm * 50)); turns(add("snout", q.mesh(), still(), Style().color(IRON).out(fly).apart(axis * (mm * 50))), s.drive, mad(at, A, -dot(at, A)), true);
        fed = Cold{to({-96, 0, 0}), to(h.way.back()), Y, axis, mm * 26, true, mad(fly, axis, -0.25)};
    }

    // ---- rotary: housings, rotors, eccentric shaft ----------------------------------------------------------
    void rotary() {
        const int n = s.rotors(); const double e = 0.10, Rr = e * 7.0, wide = Rr * 0.62, gap = wide * 1.32, scale = std::min(0.80, 1.9 / (n * gap)); const auto V = [&](double v) { return v * scale; }; span = V(n * gap); const double x0 = -span / 2 + V(gap / 2);
        k = 9; B = V(Rr * 0.62); D = V(Rr); low = -V(Rr * 1.29); rotScale = scale; length = span / 2;
        Outline house, outer, flank; for (int j = 0; j < 72; ++j) { const double t = j / 72.0 * TURN; house.push_back({V(Rr * 1.03 * std::sin(t) + e * std::sin(3 * t)), V(Rr * 1.03 * std::cos(t) + e * std::cos(3 * t))}); }
        for (P2 q : house) outer.push_back({q.x * 1.13, q.y * 1.10});
        P2 bulge{0, 0}; for (P2 q : outer) if (q.x > bulge.x + 1e-9 && q.y > 0) bulge = q;
        face = bulge.x;        // bulge: where the housing reaches out furthest, and the ports are
        for (int f = 0; f < 3; ++f) for (int j = 0; j < 24; ++j) {
            const double a0 = f * 120 * RAD, u = j / 24.0, m = mix(std::cos(a0), std::cos(a0 + 120 * RAD), u), o = mix(std::sin(a0), std::sin(a0 + 120 * RAD), u), rise = std::sin(u * PI) * 0.235 - 0.05 * std::exp(-std::pow((u - 0.5) / 0.17, 4));
            flank.push_back({V(Rr * 0.985 * (m + std::cos(a0 + 60 * RAD) * rise)), V(Rr * 0.985 * (o + std::sin(a0 + 60 * RAD) * rise))});
        }
        const auto hm = Geo().extrude(house, V(-wide / 2), V(wide / 2), false).mesh(), om = Geo().extrude(outer, V(-wide / 2), V(wide / 2), true).mesh(); Geo rg; rg.extrude(flank, V(-wide * 0.46), V(wide * 0.46));
        rg.put(Geo().lathe({{V(Rr * 0.30), -1}, {V(Rr * 0.36), -1}, {V(Rr * 0.36), 1}, {V(Rr * 0.30), 1}}, 40), frame({}, X, Z * V(wide * 0.50), Y));
        const auto rm = rg.mesh(), tin = can().mesh(), spark = ball().mesh(); Geo shaft; reach = V(Rr * 1.03 + e); thick = V(wide); xEnd = span / 2 + V(gap * 0.18); shaft.rod({-span / 2 - V(gap * 0.2), 0, 0}, {xEnd + V(gap * 0.1), 0, 0}, V(Rr * 0.13), 20);
        for (int r = 0; r < n; ++r) {
            double fire = 0; for (auto& c : s.cyl) if (c.num == r + 1) { fire = c.fire; break; }
            const double x = x0 + V(r * gap), phase0 = std::fmod(fire, 360); const V3 out{(r - (n - 1) / 2.0) * 0.45, 0, 0}; const M4 at = frame({x, 0, 0}, Z, Y, X);
            add("chamber", hm, at, Style().shell().out(out).cyl(r)); add("housing", om, at, Style().shell().out(out).cyl(r));
            Item* it = add("rotor", rm, at, Style().rough(0.3).out(out).quick().lamp().cyl(r));
            const double al = (phase0 - 90) * RAD; const V3 c{x, V(e) * std::cos(al), V(e) * std::sin(al)}; shaft.rod(c + V3{V(-wide * 0.42), 0, 0}, c + V3{V(wide * 0.42), 0, 0}, V(Rr * 0.26), 26);
            wankel.push_back({x, phase0, it, r}); fitChambers(*this, tin, spark, x, r, bulge.x, bulge.y, reach, thick, out);
            Place p; p.i = r; p.x = x; p.ex = p.hx = Z; p.u = p.hu = Y; port.push_back({{x, -bulge.y, bulge.x}, Z, p});
            runner(r, {{x, bulge.y, bulge.x}, {x, bulge.y, V(Rr * 1.42)}, {x, V(Rr * 0.95), V(Rr * 1.55)}, {x, V(Rr * 1.30), V(Rr * 1.55)}}, V(Rr * 0.11), V(Rr * 0.24), {0, 0.5, 0.2}, 0.6);
        }
        add("plenum", tank(V(Rr * 0.22), span * 0.45).mesh(), frame({0, V(Rr * 1.42), V(Rr * 1.55)}, Y, X, Z), Style().color(DARK).rough(0.7).out({0, 0.6, 0.2})); mouth = {{-span * 0.45, V(Rr * 1.42), V(Rr * 1.55)}, X * -1, Y * -1, {0, 0.6, 0.2}, 0, true};
        turns(add("crank", shaft.mesh(), still(), Style().rough(0.2)), -1);                   // it turns so that a chamber passes the way in, then the plugs, then the way out
        const double fr = V(Rr * 0.95); Geo fly; round(fly, xEnd, 1, {{0, 0}, {fr, 0}, {fr, 0}, {fr, V(0.10)}, {fr, V(0.10)}, {fr * 0.8, V(0.10)}, {fr * 0.78, V(0.07)}, {fr * 0.4, V(0.07)}, {fr * 0.38, V(0.10)}, {0, V(0.10)}}, 44); cr = fr / 1.15;
        turns(add("flywheel", fly.mesh(), still(), Style().color(IRON).rough(0.35).out({0.35 + (n - 1) * 0.225, 0, 0})), -1);
    }

    // Which choice in Build a part of the exhaust or the intake was made for. Of the pipes, the first belongs to the catalyst, then come the middle and the tail.
    static int madeFor(const std::string& name, int n, const Parts& p) {
        const auto is = [&](std::initializer_list<const char*> l) { return std::any_of(l.begin(), l.end(), [&](const char* s) { return name == s; }); };
        if (is({"turbine", "hotwheel", "shaft", "core", "backplate", "compressor", "wheel", "actuator", "gate", "diverter", "poppet", "throttle", "plate", "charge", "blowoff", "breath"})) return 0;
        if (is({"filter", "airbox", "hose", "scoop"})) return p.intake;
        return p.metal * 100 + (name == "pipe" ? (n % 3 == 0 ? p.cat : n % 3 == 1 ? p.mid * 10 + p.exit : p.exit) : name == "cat" ? p.cat : is({"resonator", "crossover"}) ? p.mid : is({"muffler", "can", "chamberpipe"}) ? p.muffler : is({"tip", "flame", "bag", "neck", "lip", "puff"}) ? p.exit : p.manifold);
    }

public:
    // ---- the exhaust and the way in, rebuilt every time a part changes ---------------------------------------------
    void exhaust(const std::vector<PipeSpec>& sections, const Parts& parts) {
        std::map<size_t, double> had; for (auto& it : exhaustItems) had[it->key] = it->fresh; std::map<std::string, int> count; std::vector<Item*> made; const auto last = [](const Item& it) { return std::max(0.0, it.out.x); };
        exhaustItems.clear(); tips.clear(); wheels.clear(); poppets.clear(); cold.clear(); if (fed) cold.push_back(*fed); line.clear(); logs.clear(); waves.clear(); cushion = {}; low = engineLow; down = {}; if (s.blown == Blown::Turbo) ways = {};
        Pipes(*this, sections, parts).fit(); Intake(*this, parts).fit();
        // Only what was not there before drops in: the front ones first, each from its own side. A slider stretches parts, it doesn't make new ones.
        for (auto& it : exhaustItems) {
            const int n = count[it->name]++; const V3 o = it->out; it->key = std::hash<std::string>()(std::string(it->name) + ' ' + std::to_string(n) + ' ' + std::to_string(madeFor(it->name, n, parts)));
            const auto old = had.find(it->key); if (old == had.end()) made.push_back(it.get()); else it->fresh = old->second; if (len(it->from) == 0) it->from = norm(std::hypot(o.y, o.z) > 0.02 ? V3{0, o.y, o.z} : o);
        }
        double first = 1e9; for (Item* it : made) first = std::min(first, last(*it)); for (Item* it : made) it->fresh = 1 + 1.6 * (last(*it) - first);
    }

    // ---- motion ----------------------------------------------------------------------------------------------------
    // What only shines is averaged here over the moments of the picture; pose() moves what turns.
    void update(const Pose& now, double dt) {
        const double cyc = s.cycle(); const bool first = !begun; begun = true; st = now; at = st.at;
        went = first ? 0 : st.by >= 0 ? st.by : st.deg - deg - std::round((st.deg - deg) / cyc) * cyc; deg = st.deg; run += (first ? st.deg : went) * RAD; more += went * RAD * (st.pulley - 1); time += dt; swept = std::fabs(went) / static_cast<double>(at.size()); fresh = st.fresh;
        readGas(*this, st, dt); shine(); moveLine(*this, st, dt); moveIntake(*this, st);
        each([&](Item& it) { if (it.opens) it.layer = st.close > 0.5 ? Layer::Shell : Layer::Solid; if (!it.quick) stand(it); }); pose(static_cast<int>(at.size()) - 1);
    }
    // Everything that turns with the crank, where it is at one of the picture's moments.
    void pose(int k) {
        const double back = went * (1 - at[k]), now = deg - back, turn = run - back * RAD, ahead = more - back * RAD * (st.pulley - 1);
        for (auto& t : turning) { const double a = (t.belt ? turn + ahead : turn) * t.rate, c = std::cos(a), q = std::sin(a); M4& m = t.it->home; set(m, 1, {S.x * q, c, S.z * q}); set(m, 2, {S.x * c, -q, S.z * c}); set(m, 3, t.at); }
        if (s.kind == Kind::Rotary) turnRotors(now); else { movePistons(now); moveValves(*this, now, s.hitMiss && st.gas && st.gas[snap::propped] > 0); }
        turnWheels(*this, 1 - at[k]); flapLips(*this, st, 1 - at[k]); each([&](Item& it) { if (it.quick) stand(it); if (it.off) it.hide = true; });
    }
    void pop(int bank, double size) { for (auto& t : tips) if (t.bank == bank || tips.size() == 1 || (tips.size() == 2 && flicker(100 + t.bank) < 0.5)) { t.life = 1; t.size = std::max(0.12, size) * 0.42; } }

private:
    template <class G> void each(const G& f) { for (auto& it : items) f(*it); for (auto& it : exhaustItems) f(*it); }
    // Take it apart from the outside in, drop new parts in the same way, rock it on its mounts.
    void stand(Item& it) const {
        const double e = smooth(st.explode * 1.6 - 0.6 * std::max(0.0, 1 - len(it.out))), f = smooth(it.fresh) * 0.45; const V3 o = it.out * e + it.apart * st.open + it.from * f + it.go;
        M4& m = it.m; m = it.home; m[12] += static_cast<float>(o.x); m[13] += static_cast<float>(o.y); m[14] += static_cast<float>(o.z); if (st.rock == 0) return;
        const float c = static_cast<float>(std::cos(st.rock)), q = static_cast<float>(std::sin(st.rock) * (S.z != 0 ? S.z : S.x)); const int z = S.z != 0 ? 2 : 0; for (int k = 0; k < 16; k += 4) { const float a = m[k + 1], b = m[k + z]; m[k + 1] = a * c - b * q; m[k + z] = a * q + b * c; }
    }

    // What only shines, as it is on average over all of the picture: how brightly the cylinders burn, and the pulses in the pipes.
    void shine() {
        const bool rotary = s.kind == Kind::Rotary; const int each = rotary ? 3 : 1; const double turn = rotary ? 2.0 / 3 : 1, way = swept * turn, part = lift(each * 0.07) / static_cast<double>(at.size()), load = 0.25 + 0.75 * st.load;
        const double evc = two ? 360 - s.evo : s.evc, io = two ? 200 : s.ivo - 10, ic = two ? 330 : s.ivc + 30;
        const auto blend = [&](Wave& w, const Wave& v) { for (int j = 0; j < 8; ++j) w[j] = static_cast<float>(w[j] * (1 - fresh) + v[j] * fresh); };
        const auto one = [&](int i, double fire) {
            Wave hot{}, cool{};
            for (double k : at) {
                const double now = st.deg - went * (1 - k); Wave out{}, in{};
                for (int j = 0; j < each; ++j) { const double a = phase(now, fire + j * 360) * turn; if (!st.pipe) shape(out, a, s.evo, evc, way); draws(in, (a - io) / (ic - io), way * 1.7 / (ic - io), load); }
                for (int j = 0; j < 8; ++j) { hot[j] = static_cast<float>(hot[j] + out[j] * part); cool[j] = static_cast<float>(cool[j] + in[j] * part); }
            }
            if (st.pipe) for (int j = 0; j < 8; ++j) hot[j] = st.gas[snap::header + i * 8 + j] * 2.6f;                       // in slow motion the simulation's own waves
            flash[i] = shineGas(*this, st, i, each, st.deg - fire, hot) * gain; if (!rotary) { double& f = gas[i].fire; f += (flash[i] - f) * fresh; } blend(pulse[i], hot); blend(suck[i], cool);
        };
        for (auto& w : wankel) one(w.r, w.phase);
        for (auto& p : pistons) one(p.c->i, p.c->fire);
    }

    void movePistons(double now) {
        double leans = 0;                                                            // how far a star's master rod does
        for (auto& p : pistons) {
            const Place& c = *p.c; const V3 u = c.u, w = c.w; const double t = (c.pin + now - c.a) * RAD; double pu = R * std::cos(t), pw = R * std::sin(t);
            if (p.hang > 0) { pu += p.hang * std::cos(leans); pw += p.hang * std::sin(leans); }
            const double x = c.off - pw, d = pu + std::sqrt(p.longer * p.longer - x * x), up = (d - pu) / p.longer, over = x / p.longer; if (!(p.hang > 0)) leans = std::atan2(over, up);
            M4& m = p.rod->home; set(m, 1, u * up + w * over); set(m, 2, w * up - u * over); set(m, 3, c.axis + u * pu + w * pw);
            const double crown = d + B * 0.24; set(p.piston->home, 3, mad(c.o, u, crown)); moveGas(*this, st, c, crown, now);
        }
    }
    void turnRotors(double now) {
        const double ecc = 0.10 * rotScale;
        for (auto& w : wankel) {
            const double a = (w.phase - 90 - now) * RAD, spin = (90 - (now - w.phase) / 3) * RAD, q = std::cos(spin), n = std::sin(spin); w.it->home = frame({w.x, ecc * std::cos(a), ecc * std::sin(a)}, {0, q, n}, {0, n, -q}, X);
            moveChambers(*this, st, w.r, w.it, w.phase, {w.x, ecc * std::cos(a), ecc * std::sin(a)}, spin + PI, reach, thick, now);
        }
    }
    // A pulse leaving the port and running down its header, timed from the exhaust valve.
    void shape(Wave& w, double a, double o, double c, double by) {
        const double u = (a - o) / (c - o) * 1.25; if (u < 0 || u > 1.5) return;
        smear(26, by * 1.5625 / (c - o));
        for (int j = 0; j < 8; ++j) { const double q = u * 1.25 - 0.1 - j / 8.0; w[j] = std::max(w[j], static_cast<float>(std::exp(-q * q * thin) * faint * (0.18 + 0.95 * st.load) * std::max(st.fuel, 0.15) + (q > 0 && q < 0.8 ? st.late * 0.5 * flicker(j) : 0))); }
    }
    // Air on its way in, down the runner to its valve, k of the way through the time that is open.
    void draws(Wave& w, double k, double by, double load) { if (k <= 0 || k >= 1) return; smear(22, by); for (int j = 0; j < 8; ++j) { const double q = k * 1.7 - 1.3 + j / 8.0; w[j] = std::max(w[j], static_cast<float>(std::exp(-q * q * thin) * faint * load)); } }
};

}  // namespace draw
