// SPDX-License-Identifier: MIT
// Builds a working drawing of any engine from the same numbers the simulation uses, and moves it.
// This is web/public/js/model.js in C++, part by part: change both together, check.cpp compares them.
// Lengths are metres times a scale that makes a motorcycle and a truck engine fill the same stage.
#pragma once
#include <map>
#include <set>
#include <string>
#include "../../core/garage.hpp"
#include "shape.hpp"

namespace draw {

constexpr V3 STEEL{0.46, 0.49, 0.50}, ALLOY{0.62, 0.64, 0.63}, DARK{0.20, 0.22, 0.235}, IRON{0.30, 0.31, 0.32}, BRASS{0.66, 0.56, 0.38}, COLD{0.30, 0.37, 0.41}, TITAN{0.50, 0.49, 0.53}, RUST{0.40, 0.33, 0.29};

// An engine as the drawing needs it: core/garage.hpp's numbers, with bore and stroke worked out.
struct Look {
    struct Cyl { int num, side, slot; double fire; int bank; double header; };
    std::string id; Kind kind; Layout layout; Blown blown; bool diesel, flap, propeller, bike, cats, fixed;
    double bankAngle, litres, bore, stroke, rod, compression, evo, evc, ivo, ivc, camRpm, idle, redline, propGear, boost; int blades, gears;
    std::vector<Cyl> cyl;
    double cycle() const { return kind == Kind::TwoStroke ? 360 : kind == Kind::Rotary ? 1080 : 720; }
    int rotors() const { return static_cast<int>(cyl.size()) / 3; }
    int banks() const { std::set<int> b; for (auto& c : cyl) b.insert(c.bank); return static_cast<int>(b.size()); }

    static Look of(const EngineSpec& s) {
        Look e; const int n = static_cast<int>(s.cyl.size()); const bool rot = s.kind == Kind::Rotary;
        e.id = s.id; e.kind = s.kind; e.layout = s.layout; e.blown = s.blown; e.diesel = s.diesel; e.flap = s.flap; e.propeller = s.propeller; e.bike = s.family == "Bikes"; e.fixed = s.line.fixed; e.cats = s.line.cats && !s.line.fixed;
        e.bankAngle = s.bankAngle; e.litres = s.litres; const double shown = rot ? s.litres * 1e-3 / (n / 3.0) : s.litres * 1e-3 / n;
        e.bore = std::cbrt(4 * shown * s.boreStroke / PI); e.stroke = e.bore / s.boreStroke; e.rod = e.stroke * s.rodRatio; e.compression = s.compression;
        e.evo = s.evo; e.evc = s.evc; e.ivo = s.ivo; e.ivc = s.ivc; e.camRpm = s.camRpm; e.idle = s.idle; e.redline = s.redline; e.propGear = s.propGear; e.blades = s.propBlades; e.gears = s.propeller ? 0 : s.gears; e.boost = Tune::of(s).boost;
        for (int k = 0; k < n; ++k) { const int num = s.order[k]; e.cyl.push_back({num, rot ? 0 : sideOf(s, num, n), rot ? num - 1 : slotOf(s, num, n), s.cyl[k].fireDeg, s.cyl[k].bank, s.cyl[k].headerLen}); }
        return e;
    }
};

enum class Layer { Solid, Shell, Glow };
using Wave = std::array<float, 8>;

struct Item {
    std::shared_ptr<Mesh> mesh; M4 home, m; V3 color = STEEL, out, emit, at; Layer layer = Layer::Solid;
    float rough = 0.6f, soft = 1; double hot0 = 0, hot1 = 0, fresh = 0, sgn = 1; const Wave* wave = nullptr;
    bool cold = false, hide = false, heats = false, line = false, turbine = false, picked = false; int header = -1, slot = -1;
};
// How a new part looks, chained: Item o; o.color = ...
struct Style {
    Item it;
    Style& color(V3 c) { it.color = c; return *this; } Style& rough(double r) { it.rough = static_cast<float>(r); return *this; } Style& out(V3 o) { it.out = o; return *this; }
    Style& shell() { it.layer = Layer::Shell; return *this; } Style& glow(double soft) { it.layer = Layer::Glow; it.soft = static_cast<float>(soft); it.color = {}; return *this; }
    Style& wave(const Wave* w) { it.wave = w; return *this; } Style& cold() { it.cold = true; return *this; } Style& heats() { it.heats = true; return *this; } Style& hide() { it.hide = true; return *this; }
};

// What the parts should be doing now.
struct Pose { double deg = 0, heat = 0, load = 0, fuel = 0, late = 0, spool = 0, explode = 0, rock = 0; const float* glow = nullptr; const float* pipe = nullptr; };

class Model {
public:
    struct Place { int i; double x, a; V3 u, w, ex, o; double fire, pin; int side; };
    struct Port { V3 p, d; int i; V3 ex, u, o; int side; };
    struct Tip { Item* it; V3 p, x, y, z; double r; int bank; double life = 0, size = 0; };
    struct Section { PipeSpec q; V3 a, b; double r; Item* it; Wave* wave; int bank, j; };
    Look s; std::vector<std::unique_ptr<Item>> items, exhaustItems; std::vector<Tip> tips; std::vector<Section> line; std::vector<Wave> pulse, suck; std::vector<double> flash;
    double B = 0, D = 0, H = 0, k = 0, span = 0, low = 0; int crossAt = -1;

    explicit Model(const Look& look) : s(look), pulse(look.cyl.size()), suck(look.cyl.size()), flash(look.cyl.size()) { for (auto& w : pulse) w.fill(0); for (auto& w : suck) w.fill(0); if (s.kind == Kind::Rotary) rotary(); else build(); }

private:
    std::vector<Place> place; std::vector<Port> port; std::vector<std::unique_ptr<Wave>> waves; std::vector<Item*> wheels, blowers;
    struct PistonRod { const Place* c; Item *piston, *rod; }; std::vector<PistonRod> pistons;
    struct Gas { Item *plug, *glow; }; std::vector<Gas> gas;
    struct ValveGear { const Place* c; int e; Item *v, *sp, *cam; V3 seat, up, z, top; }; std::vector<ValveGear> valves;
    struct Wankel { double x, phase; Item *it, *glow; int r; }; std::vector<Wankel> wankel;
    Item *crank = nullptr, *fly = nullptr, *pulley = nullptr, *prop = nullptr; double R = 0, LL = 0, rotScale = 1;

    // where: out says which way a part flies in the exploded view, and how far.
    Item* add(std::shared_ptr<Mesh> mesh, const M4& m, const Style& o = {}, bool pipe = false) { auto it = std::make_unique<Item>(o.it); it->mesh = std::move(mesh); it->home = it->m = m; auto& list = pipe ? exhaustItems : items; list.push_back(std::move(it)); return list.back().get(); }
    static M4 still() { return frame({}, X, Y, Z); }

    void build() {
        const int n = static_cast<int>(s.cyl.size()); const bool two = s.kind == Kind::TwoStroke, radial = s.layout == Layout::Radial, vee = s.layout == Layout::V, flat = s.layout == Layout::Flat, vr = vee && s.bankAngle < 30;
        int slots = 0; for (auto& c : s.cyl) slots = std::max(slots, c.slot + 1);
        const double bore = s.bore, stroke = s.stroke, pitch = bore * (vr ? 0.62 : 1.2), L = s.rod, r0 = stroke / 2, deck = r0 + L + bore * 0.28, headH = bore * 0.62, tall = deck + headH;
        const double width = flat || radial ? tall * 2 : vee ? tall * 1.5 : bore * 2.6, high = radial ? tall * 1.72 : flat ? bore * 3 : tall * 1.05 + stroke;
        k = std::min(1.62 / std::max({slots * pitch * 1.25, width * 0.86, bore * 2.2}), 1.30 / high);
        B = bore * k; D = deck * k; H = headH * k; R = r0 * k; LL = L * k; const double P = pitch * k; span = slots * P; const double x0 = -span / 2 + P / 2;
        low = radial || flat ? -std::max(D + H, 0.0) * (radial ? 1 : 0.35) : -R * 2.1;

        // ---- each cylinder's place ---------------------------------------------------
        for (int i = 0; i < n; ++i) {
            const auto& c = s.cyl[i]; const double a = radial ? (c.num - 1) * 360.0 / n : vee ? (c.side ? s.bankAngle / 2 : -s.bankAngle / 2) : flat ? (c.side ? 90 : -90) : 0;
            const double sn = std::sin(a * RAD), cs = std::cos(a * RAD); const V3 u{0, cs, sn}, w{0, -sn, cs};           // u: up the bore, w: across it
            const double ex = s.layout == Layout::Inline || c.side || radial ? 1 : -1, x = x0 + c.slot * P + (vee || flat ? (c.side ? 1 : -1) * B * (vr ? 0.25 : 0.10) : 0);
            place.push_back({i, x, a, u, w, w * (vr ? 1 : ex), {x, 0, 0}, c.fire, a - c.fire, c.side});
        }

        // ---- crankshaft ---------------------------------------------------------------
        Geo cg; const double jr = B * 0.17, xEnd = span / 2 + P * 0.25; cg.rod({-xEnd, 0, 0}, {xEnd + P * 0.15, 0, 0}, jr, 20);
        for (const auto& c : place) {
            if (radial && c.i) continue;
            const double t = c.pin * RAD; const V3 d{0, std::cos(t), std::sin(t)}, e = cross(X, d); const double half = radial ? B * 0.34 : B * (s.layout == Layout::Inline ? 0.24 : 0.12);
            cg.rod(c.o + d * R + V3{-half, 0, 0}, c.o + d * R + V3{half, 0, 0}, jr * 0.86, 18);
            for (int q : {-1, 1}) {
                Geo web; const double th = B * 0.07; std::vector<P2> pts;
                for (int j = 0; j < 22; ++j) { const double g = j / 22.0 * TURN, y = std::cos(g), z = std::sin(g); const bool heavy = y < -0.1; pts.push_back({z * (heavy ? R * 0.92 + jr * 0.9 : jr * 1.28), y > 0 ? y * (R + jr * 1.25) : y * (R * 0.75 + jr * 1.3)}); }
                cg.put(web.extrude(pts, -th, th), frame(c.o + V3{q * (half + th), 0, 0}, e, d, X));
            }
        }
        crank = add(cg.mesh(), still(), Style().color(STEEL).rough(0.25).out({0, -0.55, 0}));

        // ---- pistons and rods ------------------------------------------------------------
        const double pr = B * 0.485, ph = B * 0.42;
        const auto piston = Geo().lathe({{0, 0}, {pr * 0.8, 0}, {pr, -B * 0.02}, {pr, -B * 0.08}, {pr * 0.965, -B * 0.08}, {pr * 0.965, -B * 0.11}, {pr, -B * 0.11}, {pr, -B * 0.16}, {pr * 0.965, -B * 0.16}, {pr * 0.965, -B * 0.19}, {pr, -B * 0.19}, {pr, -ph}, {pr * 0.86, -ph}}, 30).mesh();
        Geo conrod; conrod.box(0, LL * 0.5, 0, B * 0.12, LL * 0.8, B * 0.16);
        for (auto [y, r, w] : {std::array<double, 3>{0, jr * 1.4, B * 0.08}, std::array<double, 3>{LL, B * 0.15, B * 0.08}}) conrod.put(Geo().lathe({{r * 0.55, -w}, {r, -w}, {r, -w}, {r, w}, {r, w}, {r * 0.55, w}}, 20), frame({0, y, 0}, Z, X, Y));
        const auto rodMesh = conrod.mesh();
        for (const auto& c : place) { Item* p = add(piston, frame(c.o, X, c.u, c.w), Style().color(ALLOY).rough(0.35).out(c.u * 0.18)); pistons.push_back({&c, p, add(rodMesh, frame(c.o, X, c.u, c.w), Style().color(IRON).out(c.u * 0.02))}); }

        // ---- casings, drawn as ghosts --------------------------------------------------------
        const auto liner = Geo().lathe({{B * 0.52, R * 0.9 + LL - R - ph * 0.6}, {B * 0.52, D}}, 32).mesh();
        for (const auto& c : place) add(liner, frame(c.o, X, c.u, c.w), Style().shell().out(c.u * 0.36));
        const bool fins = s.id.find("993") != std::string::npos || s.id.find("beetle") != std::string::npos || radial || s.id == "harley";
        if (fins) {
            Geo f; const double y0 = R * 0.4 + LL - R, y1 = D + H * 0.7;
            for (int j = 0; j < 11; ++j) { const double y = mix(y0 + B * 0.1, y1, j / 10.0); f.lathe({{B * 0.53, y}, {B * 0.66, y}, {B * 0.66, y}, {B * 0.66, y + B * 0.018}, {B * 0.66, y + B * 0.018}, {B * 0.53, y + B * 0.018}}, 30); }
            const auto fm = f.mesh(); for (const auto& c : place) add(fm, frame(c.o, X, c.u, c.w), Style().shell().out(c.u * 0.36));
        }
        struct Head { const Place* c; double l, x; }; std::vector<Head> heads;
        if (radial) for (const auto& c : place) heads.push_back({&c, B * 1.05, c.x});
        else { std::vector<int> seen; for (const auto& c : place) { if (std::find(seen.begin(), seen.end(), c.side) != seen.end()) continue; seen.push_back(c.side); double lo = 1e9, hi = -1e9; for (const auto& q : place) if (q.side == c.side) { lo = std::min(lo, q.x); hi = std::max(hi, q.x); } heads.push_back({&c, hi - lo + P * 0.98, (hi + lo) / 2}); } }
        if (vr) heads.resize(1);
        for (const auto& h : heads) {
            const V3 u = vr ? Y : h.c->u, w = vr ? Z : h.c->w; const double wide = vr ? B * 2.0 : B * 1.12;
            add(Geo().box(0, D + H * 0.42, 0, h.l, H * 0.84, wide).mesh(), frame({h.x, 0, 0}, X, u, w), Style().shell().out(u * 0.62));
            if (!two) add(Geo().extrude({{-wide * 0.46, 0}, {wide * 0.46, 0}, {wide * 0.40, H * 0.42}, {wide * 0.2, H * 0.52}, {-wide * 0.2, H * 0.52}, {-wide * 0.40, H * 0.42}}, -h.l * 0.49, h.l * 0.49).mesh(), frame(V3{h.x, 0, 0} + u * (D + H * 0.86), w, u, X), Style().shell().out(u * 1.05));
            if (!radial && !fins) add(Geo().box(0, (D + R * 0.6) / 2, 0, h.l, D - R * 0.6, wide * 1.02).mesh(), frame({h.x, 0, 0}, X, u, w), Style().shell().out(u * 0.3));
        }
        const double cr = R + jr * 1.9;
        if (radial) add(Geo().lathe({{0, -B * 0.6}, {cr * 1.05, -B * 0.6}, {cr * 1.15, 0}, {cr * 1.05, B * 0.6}, {0, B * 0.6}}, 36).mesh(), frame({}, Y, X, Z), Style().shell());
        else add(Geo().extrude({{cr * 1.05, cr * 0.7}, {cr * 1.12, -cr * 0.1}, {cr * 0.86, -cr * 1.18}, {-cr * 0.86, -cr * 1.18}, {-cr * 1.12, -cr * 0.1}, {-cr * 1.05, cr * 0.7}}, -span * 0.5, span * 0.5, true).mesh(), frame({}, Z, Y, X * -1), Style().shell().out({0, -0.9, 0}));

        // ---- valves, cams, plugs ------------------------------------------------------------------
        if (!two) {
            const double vl = H * 0.95, cb = B * 0.10, cw = B * 0.075;
            const auto valve = Geo().lathe({{0, 0}, {B * 0.20, 0}, {B * 0.20, 0}, {B * 0.19, B * 0.03}, {B * 0.035, B * 0.12}, {B * 0.03, vl}, {B * 0.03, vl}, {B * 0.07, vl}, {B * 0.07, vl + B * 0.04}, {0, vl + B * 0.04}}, 18).mesh();
            std::vector<V3> coil; for (int j = 0; j <= 36; ++j) { const double a = j / 36.0 * TURN * 4.5; coil.push_back({std::cos(a) * B * 0.085, vl * (0.52 + 0.44 * j / 36), std::sin(a) * B * 0.085}); }
            const auto spring = n <= 8 ? Geo().tube(coil, B * 0.012, 5, 90).mesh() : nullptr;
            std::vector<P2> pts; for (int j = 0; j < 30; ++j) { const double a = j / 30.0 * TURN, q = std::cos(a), rr = cb + (q > 0 ? std::pow(q, 5) * B * 0.10 : 0); pts.push_back({std::sin(a) * rr, std::cos(a) * rr}); }
            const auto lobe = Geo().extrude(pts, -cw, cw).mesh();
            for (const auto& c : place) for (int e : {0, 1}) {                                         // 0 intake, 1 exhaust
                const V3 across = c.ex * (e ? 1 : -1), up = norm(mad(c.u, across, 0.20)), z = norm(cross(X, up)), seat = c.o + c.u * D + across * (B * 0.23), top = mad(seat, up, vl + B * 0.04 + cb);
                Item* v = add(valve, frame(seat, X, up, z), Style().color(e ? RUST : COLD).rough(0.3).out(c.u * 0.75));
                Item* sp = spring ? add(spring, frame(seat, X, up, z), Style().color(STEEL).out(c.u * 0.75)) : nullptr;
                valves.push_back({&c, e, v, sp, add(lobe, frame(top, Y, Z, X), Style().color(BRASS).rough(0.3).out(c.u * 0.95)), seat, up, z, top});
            }
            std::set<std::pair<int, int>> shafts;
            for (const auto& v : valves) {
                if (radial || !shafts.insert({v.c->side, v.e}).second) continue;
                double lo = 1e9, hi = -1e9; for (const auto& q : valves) if (q.c->side == v.c->side && q.e == v.e) { lo = std::min(lo, q.top.x); hi = std::max(hi, q.top.x); }
                add(Geo().rod({lo - P * 0.4, v.top.y, v.top.z}, {hi + P * 0.4, v.top.y, v.top.z}, B * 0.05, 12).mesh(), still(), Style().color(STEEL).rough(0.3).out(v.c->u * 0.95));
            }
        }
        const auto plug = Geo().lathe({{0, 0}, {B * 0.05, 0}, {B * 0.05, B * 0.12}, {B * 0.10, B * 0.14}, {B * 0.10, B * 0.30}, {B * 0.07, B * 0.32}, {B * 0.07, B * 0.56}, {B * 0.12, B * 0.58}, {B * 0.12, B * 0.70}, {0, B * 0.70}}, 14).mesh();
        const auto spark = ball();
        for (const auto& c : place) { Item* p = add(plug, frame(c.o + c.u * (D + H * (two ? 0.05 : 0.22)), X, c.u, c.w), Style().color(s.diesel ? STEEL : ALLOY).out(c.u * 0.85)); gas.push_back({p, add(spark, frame(c.o, X, c.u, c.w), Style().glow(1).out(c.u * 0.36))}); }

        // ---- flywheel, pulley, propeller ----------------------------------------------------------------
        const double fr = std::max(R * 2.1, B * 0.9) * (radial || s.propeller ? 0.6 : 1); Geo wheel;
        wheel.lathe({{jr, 0}, {fr * 0.96, 0}, {fr * 0.96, 0}, {fr, B * 0.03}, {fr, B * 0.12}, {fr * 0.96, B * 0.15}, {fr * 0.96, B * 0.15}, {jr, B * 0.15}}, 48);
        for (int j = 0; j < 6; ++j) { const double a = j / 6.0 * TURN; wheel.put(Geo().lathe({{0, 0}, {fr * 0.13, 0}, {fr * 0.13, 0}, {fr * 0.13, B * 0.03}, {fr * 0.13, B * 0.03}, {0, B * 0.03}}, 14), frame({std::cos(a) * fr * 0.62, B * 0.15, std::sin(a) * fr * 0.62}, X, Y, Z)); }
        fly = add(wheel.mesh(), frame({xEnd, 0, 0}, Y, X, Z), Style().color(IRON).rough(0.35).out({0.35, 0, 0})); fly->at = {xEnd, 0, 0};
        if (s.propeller) {
            Geo pg; const double len0 = std::min(1.9, (D + H) * 1.25); pg.lathe({{0, -B * 0.9}, {B * 0.16, -B * 0.74}, {B * 0.30, -B * 0.4}, {B * 0.34, 0}, {B * 0.34, 0}, {0, 0}}, 28);
            for (int j = 0; j < s.blades; ++j) {
                const double a = static_cast<double>(j) / s.blades * TURN; const V3 d{std::cos(a), 0, std::sin(a)}, t = cross(Y, d); Geo g; const int N = 12;
                for (int q = 0; q <= N; ++q) { const double f = static_cast<double>(q) / N, w = B * (0.12 + 0.30 * std::sin(PI * std::min(1.0, f * 0.8 + 0.15))) * (f > 0.92 ? 0.6 : 1), tw = mix(0.95, 0.35, f); const V3 c = d * (B * 0.25 + f * len0), e = t * (std::cos(tw) * w) + V3{0, std::sin(tw) * w, 0}, nn = norm(cross(d, e)); g.vert(c - e, nn, f); g.vert(c + e, nn, f); }
                for (uint32_t q = 0; q < static_cast<uint32_t>(N); ++q) { const uint32_t b = q * 2; g.tri(b, b + 1, b + 2); g.tri(b + 2, b + 1, b + 3); }
                pg.put(g, still());
            }
            prop = add(pg.mesh(), frame({-xEnd - B * 0.35, 0, 0}, Y, X, Z), Style().color(DARK).rough(0.5).out({-0.5, 0, 0})); prop->at = {-xEnd - B * 0.35, 0, 0};
        } else {
            const double q = B * 0.42; pulley = add(Geo().lathe({{0, 0}, {q, 0}, {q, 0}, {q * 0.85, B * 0.05}, {q, B * 0.10}, {q, B * 0.10}, {0, B * 0.10}}, 30).box(q * 0.5, -B * 0.012, 0, q * 0.7, B * 0.02, B * 0.05).mesh(), frame({-xEnd - B * 0.1, 0, 0}, Y, X, Z), Style().color(IRON).out({-0.3, 0, 0})); pulley->at = {-xEnd - B * 0.12, 0, 0};
        }

        inlet(P, vr, radial, two);
        if (s.blown == Blown::Roots) blower();
        for (const auto& c : place) port.push_back({c.o + c.u * (D + H * (two ? -0.55 : 0.35)) + c.ex * (B * 0.50), norm(mad(c.ex, c.u, two ? -0.2 : 0.15)), c.i, c.ex, c.u, c.o, c.side});
    }

    static std::shared_ptr<Mesh> ball() { return Geo().lathe({{0, -1}, {0.55, -0.8}, {0.95, -0.3}, {1, 0}, {0.95, 0.3}, {0.55, 0.8}, {0, 1}}, 16).mesh(); }

    // ---- intake: a plenum and a runner to each port, on the cool side --------------------------------
    void inlet(double, bool vr, bool radial, bool two) {
        if (radial || s.flap) return;
        const bool flat = s.layout == Layout::Flat, v = s.layout == Layout::V && !vr; std::vector<std::pair<int, std::vector<const Place*>>> groups;
        for (const auto& c : place) { const int key = v || flat ? 0 : c.side; auto g = std::find_if(groups.begin(), groups.end(), [&](auto& q) { return q.first == key; }); if (g == groups.end()) { groups.push_back({key, {}}); g = groups.end() - 1; } g->second.push_back(&c); }
        for (const auto& [key, list] : groups) {
            const Place& c = *list[0]; const auto mouth = [&](const Place& q) { return q.o + q.u * (D + H * (two ? -0.75 : 0.35)) + q.ex * (-B * 0.50); };
            const V3 centre = v ? V3{0, (D + H) * 0.92, 0} : flat ? V3{0, D * 0.62 + B * 0.45, 0} : c.u * (D * 0.95 + H * 0.3) + c.ex * (-B * 1.55);
            const double l = std::max(span * 0.94, B * 1.1), rr = B * (list.size() == 1 ? 0.26 : 0.34);
            if (s.blown != Blown::Roots) add(Geo().lathe({{0, -l / 2}, {rr * 0.75, -l / 2}, {rr, -l / 2 + rr * 0.4}, {rr, l / 2 - rr * 0.4}, {rr * 0.75, l / 2}, {0, l / 2}}, 24).mesh(), frame(centre, Y, X, Z), Style().color(DARK).rough(0.7).out(v || flat ? V3{0, 0.9, 0} : c.ex * -0.6));
            for (const Place* q : list) {
                const V3 a = mouth(*q), out = mad(a, norm(mad(q->ex * -1, q->u, v || flat ? 0.9 : 0.25)), B * 0.4), e{q->x, centre.y, centre.z}, dd = norm(e - out), end = mad(e, dd, -rr * 0.6);
                add(Geo().tube({end, mix(end, out, 0.55), out, a}, B * 0.13, 12, 22).mesh(), still(), Style().color(COLD).rough(0.5).wave(&suck[q->i]).cold().out(v || flat ? V3{0, 0.8, 0} : q->ex * -0.45));
            }
        }
    }

    void blower() {
        const double l = span * 0.86, r = B * 0.36, y = (D + H) * 0.94; std::vector<P2> lob; for (int j = 0; j < 48; ++j) { const double a = j / 48.0 * TURN, q = r * (0.72 + 0.28 * std::cos(3 * a)); lob.push_back({std::cos(a) * q, std::sin(a) * q}); }
        Geo g; for (int j = 0; j < 8; ++j) { const double a = j * 0.13; g.put(Geo().extrude(lob, -l / 2 + j * l / 8, -l / 2 + (j + 1) * l / 8, j == 0 || j == 7), frame({}, {std::cos(a), std::sin(a), 0}, {-std::sin(a), std::cos(a), 0}, Z)); }
        const auto m = g.mesh(); for (int q : {-1, 1}) { Item* it = add(m, frame({0, y, q * r * 0.82}, Z, Y, X), Style().color(ALLOY).rough(0.25).out({0, 0.9, 0})); it->at = {0, y, q * r * 0.82}; it->sgn = q; blowers.push_back(it); }
        std::vector<P2> pts; for (int j = 0; j < 40; ++j) { const double a = j / 40.0 * TURN; pts.push_back({std::cos(a) * r * 2.0, std::sin(a) * r * 1.22}); }
        add(Geo().extrude(pts, -l / 2, l / 2).mesh(), frame({0, y, 0}, Z, Y, X * -1), Style().shell().out({0, 1.0, 0}));
    }

    // ---- rotary: housings, rotors, eccentric shaft ----------------------------------------------------------
    void rotary() {
        const int n = s.rotors(); const double e = 0.10, Rr = e * 7.0, wide = Rr * 0.62, gap = wide * 1.32; k = 9; span = n * gap; B = Rr * 0.62; D = Rr; H = 0; low = -Rr * 1.25; const double x0 = -span / 2 + gap / 2, scale = std::min(0.80, 1.9 / span); const auto S = [&](double v) { return v * scale; }; rotScale = scale;
        std::vector<P2> house, outer, tri; for (int j = 0; j < 72; ++j) { const double t = j / 72.0 * TURN; house.push_back({S(Rr * 1.03 * std::sin(t) + e * std::sin(3 * t)), S(Rr * 1.03 * std::cos(t) + e * std::cos(3 * t))}); }
        for (auto& q : house) outer.push_back({q.x * 1.13, q.y * 1.10});
        for (int f = 0; f < 3; ++f) for (int j = 0; j < 24; ++j) {
            const double a0 = f * 120 * RAD, u = j / 24.0, m = mix(std::cos(a0), std::cos(a0 + 120 * RAD), u), o = mix(std::sin(a0), std::sin(a0 + 120 * RAD), u), bulge = std::sin(u * PI) * 0.235 - 0.05 * std::exp(-std::pow((u - 0.5) / 0.17, 4));
            tri.push_back({S(Rr * 0.985 * (m + std::cos(a0 + 60 * RAD) * bulge)), S(Rr * 0.985 * (o + std::sin(a0 + 60 * RAD) * bulge))});
        }
        const auto hm = Geo().extrude(house, S(-wide / 2), S(wide / 2), false).mesh(), om = Geo().extrude(outer, S(-wide / 2), S(wide / 2), true).mesh();
        Geo rg; rg.extrude(tri, S(-wide * 0.46), S(wide * 0.46)); rg.put(Geo().lathe({{S(Rr * 0.30), -1}, {S(Rr * 0.36), -1}, {S(Rr * 0.36), 1}, {S(Rr * 0.30), 1}}, 40), frame({}, X, Z * S(wide * 0.50), Y)); const auto rm = rg.mesh(), spark = ball();
        Geo shaft; shaft.rod({S(-span / 2 - gap * 0.2), 0, 0}, {S(span / 2 + gap * 0.25), 0, 0}, S(Rr * 0.13), 20);
        for (int r = 0; r < n; ++r) {
            double fire = 0; for (auto& c : s.cyl) if (c.num == r + 1) { fire = c.fire; break; }
            const double x = S(x0 + r * gap), phase = std::fmod(fire, 360); const V3 out{(r - (n - 1) / 2.0) * 0.45, 0, 0};
            add(hm, frame({x, 0, 0}, Z, Y, X), Style().shell().out(out)); add(om, frame({x, 0, 0}, Z, Y, X), Style().shell().out(out));
            Item* it = add(rm, frame({x, 0, 0}, Z, Y, X), Style().color(STEEL).rough(0.3).out(out));
            const double al = (270 - phase) * RAD; const V3 c{x, S(e) * std::cos(al), S(e) * std::sin(al)}; shaft.rod(c + V3{S(-wide * 0.42), 0, 0}, c + V3{S(wide * 0.42), 0, 0}, S(Rr * 0.26), 26);
            wankel.push_back({x, phase, it, add(spark, frame({x, 0, S(-Rr * 0.72)}, X, Y, Z), Style().glow(1).out(out)), r});
            port.push_back({{x, S(-Rr * 0.52), S(Rr * 0.80)}, norm({0, -0.25, 1}), r, Z, Y, {x, 0, 0}, 0});
            add(Geo().tube({{x, S(Rr * 1.28), S(Rr * 1.45)}, {x, S(Rr * 0.95), S(Rr * 1.32)}, {x, S(Rr * 0.52), S(Rr * 0.80)}}, S(Rr * 0.11), 12, 20).mesh(), still(), Style().color(COLD).wave(&suck[r]).cold().out({0, 0.5, 0.2}));
        }
        add(Geo().lathe({{0, S(-span * 0.45)}, {S(Rr * 0.22), S(-span * 0.45)}, {S(Rr * 0.22), S(span * 0.45)}, {0, S(span * 0.45)}}, 24).mesh(), frame({0, S(Rr * 1.40), S(Rr * 1.58)}, Y, X, Z), Style().color(DARK).out({0, 0.6, 0.2}));
        crank = add(shaft.mesh(), still(), Style().color(STEEL).rough(0.2));
        const double fr = S(Rr * 0.95); const V3 at{S(span / 2 + gap * 0.18), 0, 0};
        fly = add(Geo().lathe({{0, 0}, {fr, 0}, {fr, 0}, {fr, S(0.10)}, {fr, S(0.10)}, {0, S(0.10)}}, 44).mesh(), frame(at, Y, X, Z), Style().color(IRON).out({0.35, 0, 0})); fly->at = at;
        B *= scale; D *= scale; low *= scale; span *= scale;
    }

public:
    // ---- the exhaust, rebuilt every time a part changes ---------------------------------------------------------
    void exhaust(const std::vector<PipeSpec>& sections, const Parts& parts) {
        exhaustItems.clear(); tips.clear(); wheels.clear(); line.clear(); waves.clear();
        const V3 metal = parts.metal == 1 ? TITAN : parts.metal == 2 ? RUST : ALLOY; const auto put = [&](const Geo& g, const Style& o) { return add(g.mesh(), still(), o, true); };
        const bool radial = s.layout == Layout::Radial, rot = s.kind == Kind::Rotary; const auto bankOf = [&](const Port& q) { return rot ? 0 : s.cyl[q.i].bank; };
        if (s.banks() > 2) {                                                                   // a stub for every cylinder
            for (const auto& q : port) { const V3 a = q.p, b = mad(a, q.d, B * 0.35), e = b + V3{B * 0.42, B * 0.02, q.d.z * B * 0.12}; Item* it = put(Geo().tube({a, b, e}, [&](double t) { return B * mix(0.15, 0.13, t); }, 12, 18), Style().color(metal).wave(&pulse[q.i]).heats().out(q.ex * 0.4)); it->header = q.i; tips.push_back(flame(e, {0.9, 0.05, q.d.z * 0.35}, B * 0.13, q.i)); }
            return;
        }
        std::vector<int> sides; for (const auto& q : port) if (std::find(sides.begin(), sides.end(), bankOf(q)) == sides.end()) sides.push_back(bankOf(q));
        const double drop = radial ? 0 : s.layout == Layout::Flat ? low - B * 0.15 : std::max(low + B * 0.15, -B * 1.3); double maxSide = 0; for (const auto& q : port) maxSide = std::max(maxSide, std::fabs(q.p.z));
        for (size_t which = 0; which < sides.size(); ++which) {
            std::vector<const Port*> mine; for (const auto& q : port) if (bankOf(q) == sides[which]) mine.push_back(&q);
            const bool many = sides.size() > 1; const double sgn = many ? (mine[0]->side ? 1 : -1) : 1, reach = parts.manifold == 2 ? 1.35 : parts.manifold == 1 ? 1.12 : 1; const int cnt = static_cast<int>(mine.size());
            double xm = -1e9; for (auto* q : mine) xm = std::max(xm, q->p.x);
            const double zc = radial ? 0 : sgn * (maxSide + B * (many ? 0.55 : 0.85)) * (s.layout == Layout::Flat ? 0.55 : 1), cx = std::min(radial ? span * 0.5 + B * 0.9 : xm + B * (cnt == 1 ? 0.9 : 0.55) * reach, span / 2 + B * 1.1 * reach);
            const V3 P0 = radial ? V3{cx, -(D + H) * 0.72, 0} : V3{cx, drop, zc};
            for (int j = 0; j < cnt; ++j) {
                const Port& q = *mine[j]; const V3 a = q.p, d = q.d; const double fan = (j - (cnt - 1) / 2.0) * B * 0.17, h = q.i < static_cast<int>(s.cyl.size()) ? s.cyl[q.i].header : 0.4, last = std::max(1, cnt - 1); std::vector<V3> pts;
                if (radial) pts = {a, mad(a, X, B * 0.4), q.u * (D + H * 0.4) + V3{B * 0.85, 0, 0}};
                else {
                    const V3 out = mad(a, d, B * 0.42); const double loop = parts.manifold == 1 ? j / last * B * 0.55 : std::max(0.0, h - 0.7) * B * 0.7, turn = fan > 0 ? 1 : fan < 0 ? -1 : 0;
                    pts = {a, out, {mix(a.x, cx, 0.30), mix(a.y, drop, 0.42) - loop * 0.2, mix(out.z, zc, 0.7) + sgn * (B * 0.10 + loop)}, {cx - B * 0.55 * reach, drop + B * 0.16 + std::fabs(fan) * 0.4, zc + fan * 0.8}, {cx, drop + (j % 2 ? 1 : -1) * B * 0.05, zc + turn * B * 0.05}};
                }
                Item* it = put(Geo().tube(pts, B * (parts.manifold ? 0.145 : 0.135), 14, 44), Style().color(metal).rough(parts.manifold ? 0.25 : 0.55).wave(&pulse[q.i]).heats().out(q.ex * 0.42)); it->header = q.i; it->slot = 0;
                const V3 x = norm(cross(std::fabs(d.y) > 0.9 ? X : Y, d)); put(Geo().put(Geo().lathe({{0, 0}, {B * 0.20, 0}, {B * 0.20, 0}, {B * 0.20, B * 0.06}, {B * 0.20, B * 0.06}, {0, B * 0.06}}, 18), frame(mad(a, d, -B * 0.03), x, d, cross(x, d))), Style().color(STEEL).out(q.ex * 0.36))->slot = 0;
            }
            if (radial) { std::vector<V3> pts; const double rr = D + H * 0.4; for (int j = 0; j <= 24; ++j) { const double a = (180 + 12 + j / 24.0 * 336) * RAD; pts.push_back({B * 0.85, std::cos(a) * rr, std::sin(a) * rr}); } put(Geo().tube(pts, B * 0.16, 12, 80), Style().color(metal).heats()); }
            run(put, sections, P0, sgn, static_cast<int>(which), metal);
        }
        // X- or H-pipe between the two sides
        const size_t half = line.size() / 2;
        if (sides.size() == 2 && crossAt >= 0 && crossAt < static_cast<int>(line.size()) && crossAt + half < line.size()) {
            const V3 a = line[crossAt].b, b = line[crossAt + half].b; put(Geo().tube({a, {a.x + B * 0.12, a.y, a.z * 0.4}, {b.x + B * 0.12, b.y, b.z * 0.4}, b}, B * 0.12, 12, 30), Style().color(metal).out({0.3, -0.1, 0}))->slot = 2;
        }
        for (auto& it : exhaustItems) it->fresh = 1;
    }

private:
    template <class Put> void run(const Put& put, const std::vector<PipeSpec>& sections, V3 p, double sgn, int bankNo, V3 metal) {
        const double unit = k * 0.5 * (s.kind == Kind::Rotary ? 0.52 : 1) * 0.92; const auto weigh = [](const PipeSpec& q) { return q.part == Part::Turbo ? 0.42 : 0.10 + 0.72 * std::pow(q.len, 0.62); };
        double sum = 0; bool chamber = false; for (auto& q : sections) { sum += weigh(q); chamber = chamber || q.part == Part::Chamber; } const double total = clamp(sum * 0.52, 0.35, std::max(0.6, std::min(1.62, 2.12 - p.x)));
        V3 at = p; const PipeSpec* main = &sections[0]; for (auto& q : sections) if (q.part == Part::Pipe || q.part == Part::Collector) { main = &q; break; }
        // A truck's pipe and a scooter's are drawn at sizes that suit the picture; sections keep their proportions.
        const double base = clamp(main->dia * unit, B * 0.15, B * 0.24) / main->dia; const auto rad = [&](const PipeSpec& q) { return clamp(q.dia * base, B * 0.07, B * 0.72); }; const int count = static_cast<int>(sections.size());
        for (int j = 0; j < count; ++j) {
            const PipeSpec& q = sections[j]; const double l = weigh(q) / sum * total, r = rad(q), prev = j ? rad(sections[j - 1]) : r, next = j + 1 < count ? rad(sections[j + 1]) : r; const V3 b = mad(at, X, l); const M4 M = frame(at, Y, X, Z);
            waves.push_back(std::make_unique<Wave>()); Wave* wave = waves.back().get(); wave->fill(0); Style o = Style().color(metal).wave(wave).heats().out({0.12 + j * 0.10, -0.05, sgn * 0.30}).rough(0.35); Geo g; Item* it = nullptr;
            if (q.part == Part::Turbo) turbo(put, at, l, sgn);
            else if (q.part == Part::Tip) {
                g.lathe({{prev * 0.95, 0}, {r, l * 0.25}, {r * 1.02, l}, {r * 1.02, l}, {r * 0.86, l}, {r * 0.86, l}, {r * 0.80, l * 0.3}, {r * 0.80, l * 0.3}, {0, l * 0.3}}, 28);
                it = put(Geo().put(g, M), o.rough(0.15).wave(nullptr)); it->slot = 4; tips.push_back(flame(b, X, r, bankNo));
            } else if (q.part == Part::Muffler || q.part == Part::Resonator || q.part == Part::Cat) {
                const double e = std::min(l * 0.22, r * 0.8);
                if (r <= prev * 1.05) g.lathe({{r, 0}, {r, l}}, 30); else g.lathe({{std::min(prev, r), 0}, {r * 0.92, e * 0.7}, {r, e}, {r, e}, {r, l - e}, {r, l - e}, {r * 0.92, l - e * 0.7}, {std::min(next, r), l}}, 30);
                if (q.part == Part::Cat) for (int c = 0; c < 3; ++c) g.put(Geo().lathe({{r * 1.0, 0}, {r * 1.05, 0}, {r * 1.05, l * 0.05}, {r * 1.0, l * 0.05}}, 28), frame({0, l * (0.3 + c * 0.18), 0}, X, Y, Z));
                it = put(Geo().put(g, M), o.color(q.part == Part::Cat ? RUST : q.part == Part::Muffler ? mix(metal, {0.75, 0.76, 0.75}, 0.3) : metal).rough(q.part == Part::Muffler ? 0.2 : 0.45)); it->slot = q.part == Part::Cat ? 1 : q.part == Part::Resonator ? 2 : 3;
            } else if (chamber && q.part == Part::Chamber) { const double nr = j + 1 < count ? next : r; g.lathe({{j ? (prev + r) / 2 : r, 0}, {r, l * 0.5}, {(r + nr) / 2, l}}, 30); it = put(Geo().put(g, M), o); }
            else { g.lathe({{r, 0}, {r, l}}, 22); it = put(Geo().put(g, M), o); }
            line.push_back({q, at, b, r, it, wave, bankNo, j}); at = b;
        }
    }

    template <class Put> void turbo(const Put& put, V3 at, double l, double sgn) {
        const double r = B * 0.62; const V3 c = at + V3{l * 0.5, r * 0.45, 0};
        Geo scroll; { std::vector<V3> pts; for (int i = 0; i <= 26; ++i) { const double a = -PI / 2 + i / 26.0 * PI * 1.9; pts.push_back({std::cos(a) * r * 0.80, std::sin(a) * r * 0.80, 0}); }
            scroll.tube(pts, [&](double t) { return r * mix(0.13, 0.30, t); }, 14, 60); const double q = PI * 1.4; const V3 e = pts[26]; scroll.tube({e, e + V3{-std::sin(q) * r * 0.5, std::cos(q) * r * 0.5, 0}, e + V3{-std::sin(q) * r * 1.0, std::cos(q) * r * 0.9, 0}}, r * 0.28, 14, 12); }
        put(Geo().put(scroll, frame(c + V3{0, 0, -sgn * B * 0.30}, X, Y, Z)), Style().color(RUST).rough(0.7).heats().out({0.1, 0, sgn * 0.35}))->turbine = true;
        put(Geo().put(scroll, frame(c + V3{0, 0, sgn * B * 0.34}, X * -1, Y, Z * -1)), Style().color(ALLOY).rough(0.25).out({0.1, 0, sgn * 0.75}));
        Geo g; g.lathe({{0, -B * 0.28}, {r * 0.12, -B * 0.26}, {r * 0.16, 0}, {r * 0.5, B * 0.16}, {r * 0.5, B * 0.18}, {0, B * 0.18}}, 24);
        for (int i = 0; i < 9; ++i) { const double a = i / 9.0 * TURN; const V3 d{std::cos(a), 0, std::sin(a)}, t = cross(Y, d); g.put(Geo().box(r * 0.32, -B * 0.02, 0, r * 0.36, B * 0.30, B * 0.018), frame({}, norm(d + t * 0.25), Y, norm(t - d * 0.25))); }
        Item* w = put(g, Style().color(STEEL).rough(0.2).out({0.1, 0, sgn * 0.95})); w->at = c + V3{0, 0, sgn * B * 0.44}; w->sgn = sgn; wheels.push_back(w);
        put(Geo().rod(c + V3{0, 0, -sgn * B * 0.3}, c + V3{0, 0, sgn * B * 0.4}, B * 0.10, 14), Style().color(IRON).out({0.1, 0, sgn * 0.5}));
    }

    Tip flame(V3 p, V3 d, double r, int bank) {
        d = norm(d); const V3 y = d, x = norm(cross(std::fabs(y.y) > 0.9 ? X : Y, y)), z = cross(x, y); Geo g;
        for (int j = 0; j <= 1; ++j) g.lathe({{r * (0.8 - j * 0.3), 0}, {r * (1.15 - j * 0.45), 0.25}, {r * (0.75 - j * 0.35), 0.62}, {0.001, 1 - j * 0.3}}, 14);
        return {add(g.mesh(), frame(p, x, y, z), Style().glow(2).hide(), true), p, x, y, z, r, bank};
    }

    static double flashOf(double ph) { return ph > -8 && ph < 75 ? std::pow(std::sin(clamp((ph + 8) / 83) * PI), 0.7) * (ph < 20 ? 1 : 1 - (ph - 20) / 75) : 0; }
    static uint32_t dice() { static uint32_t s = 0x2545F491u; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    static double chance() { return dice() * (1.0 / 4294967296.0); }

public:
    // ---- motion ----------------------------------------------------------------------------------------------------
    void update(const Pose& st, double dt) {
        const double cyc = s.cycle(), deg = st.deg, th = deg * RAD, ct = std::cos(th), sn = std::sin(th), explode = st.explode;
        const auto turn = [](Item* it, double a) { const double c = std::cos(a), q = std::sin(a); it->home = frame(it->at, {0, c, q}, X, {0, -q, c}); };
        if (fly) turn(fly, th);
        if (pulley) turn(pulley, th);
        if (prop) turn(prop, th * s.propGear);
        if (crank) crank->home = frame({}, X, {0, ct, sn}, {0, -sn, ct});
        for (Item* it : blowers) { const double a = th * 2.15 * it->sgn, c = std::cos(a), q = std::sin(a); it->home = frame(it->at, {0, q, c}, {0, c, -q}, X); }
        const auto phase = [&](double fire) { double a = std::fmod(deg - fire, cyc); return a < 0 ? a + cyc : a; };

        if (s.kind == Kind::Rotary) {
            const double S = rotScale, ecc = 0.10 * S;
            for (auto& w : wankel) {
                const double a = (270 + deg - w.phase) * RAD, spin = (90 + (deg - w.phase) / 3) * RAD, q = std::cos(spin), n = std::sin(spin); w.it->home = frame({w.x, ecc * std::cos(a), ecc * std::sin(a)}, {0, q, n}, {0, -n, q}, X);
                double f = 0; for (int j = 0; j < 3; ++j) { const double p = phase(w.phase + j * 360) * 2 / 3, ph = p > 360 ? p - 720 : p; f = std::max(f, flashOf(ph)); shape(pulse[w.r], p, s.evo, s.evc, st, j > 0); }
                f *= st.fuel * (0.35 + 0.65 * st.load); flash[w.r] = f; const double r = 0.27 * S; w.glow->home = frame({w.x, 0, -0.60 * S}, X * (0.18 * S), Y * (r * (1.0 + f * 0.4)), Z * (0.09 * S * (1 + f))); w.glow->color = heat(0.55 + 0.45 * f) * (f * 1.1);
            }
        } else {
            for (auto& p : pistons) {
                const Place& c = *p.c; const double a = phase(c.fire), t = a * RAD, d = R * std::cos(t) + std::sqrt(LL * LL - R * R * std::sin(t) * std::sin(t)), pinA = (c.pin + deg) * RAD; const V3 pin = c.o + V3{0, R * std::cos(pinA), R * std::sin(pinA)}, wrist = mad(c.o, c.u, d), y = norm(wrist - pin);
                p.rod->home = frame(pin, X, y, cross(X, y)); p.piston->home = frame(mad(wrist, c.u, B * 0.24), X, c.u, c.w);
                const double ph = cyc == 360 ? (a > 180 ? a - 360 : a) : a > 360 ? a - 720 : a, f = (st.glow ? st.glow[std::min(c.i, 11) * 4] : flashOf(ph) * st.fuel) * (0.30 + 0.70 * st.load); flash[c.i] = f;
                Gas& g = gas[c.i]; const double crown = d + B * 0.24, h = std::max(B * 0.05, D - crown);
                g.glow->home = frame(mad(c.o, c.u, crown + h / 2), X * (B * 0.44), c.u * (h * 0.62 + B * 0.02), c.w * (B * 0.44)); g.glow->color = heat(0.50 + 0.48 * f) * (f * 0.95); g.glow->hide = f < 0.01;
                p.piston->emit = heat(0.45 + 0.4 * f) * (f * 0.55); g.plug->emit = !s.diesel && ph > -14 && ph < 26 && st.fuel > 0.05 ? V3{0.55, 0.66, 0.85} : V3{};
                shape(pulse[c.i], a, s.evo, cyc == 360 ? 360 - s.evo : s.evc, st, false);
                const double io = cyc == 360 ? 200 : s.ivo - 10, ic = cyc == 360 ? 330 : s.ivc + 30, u = (a - io) / (ic - io); for (int j = 0; j < 8; ++j) { const double q = u * 1.7 - 0.3 - j / 8.0; suck[c.i][j] = static_cast<float>(u > 0 && u < 1 ? std::exp(-q * q * 22) * (0.25 + 0.75 * st.load) : 0); }
            }
            for (auto& v : valves) {
                const double a = phase(v.c->fire), o = v.e ? s.evo : s.ivo, c = v.e ? s.evc : s.ivc, u = (a - o) / (c - o), lift = u > 0 && u < 1 ? std::pow(std::sin(PI * u), 2) * B * 0.16 : 0;
                v.v->home = frame(mad(v.seat, v.up, -lift), X, v.up, v.z); if (v.sp) v.sp->home = frame(mad(v.seat, v.up, -lift * 0.5), X, v.up, v.z);
                const double q = (a - (o + c) / 2) / 2 * RAD; const V3 y = v.up * -std::cos(q) + v.z * std::sin(q); v.cam->home = frame(v.top, cross(y, X), y, X);
            }
        }
        for (Item* w : wheels) { const double c = std::cos(st.spool), q = std::sin(st.spool); w->home = frame(w->at, {c, q, 0}, {0, 0, -w->sgn}, {-q, c, 0}); }

        // heat and pressure in the pipes
        const double Ht = st.heat;
        for (auto& it : exhaustItems) {
            if (it->header >= 0) { it->hot0 = Ht * 0.78; it->hot1 = Ht * 0.62; } else if (it->turbine) it->hot0 = it->hot1 = Ht * 0.70; else if (it->heats) it->hot0 = it->hot1 = Ht * 0.35;
            if (it->fresh > 0) it->fresh = std::max(0.0, it->fresh - dt * 2.2);
        }
        const bool twin = !line.empty() && line.back().bank; const double per = line.size() / (twin ? 2.0 : 1.0);
        for (auto& l : line) {
            if (l.it) { const double base = l.q.part == Part::Cat ? 0.66 : 0.55 - l.j / std::max(1.0, per) * 0.55; l.it->hot0 = Ht * std::max(0.0, base); l.it->hot1 = Ht * std::max(0.0, base - 0.06); }
            const int o = (l.bank * 12 + l.j) * 4; for (int j = 0; j < 8; ++j) (*l.wave)[j] = st.pipe && l.j < 12 ? st.pipe[o + (j >> 1)] * 3.4f : static_cast<float>(follow(l, j, st, twin));
        }
        for (auto& t : tips) {
            t.life = std::max(0.0, t.life - dt * 9); const double p = t.life; t.it->hide = p <= 0; if (p > 0) { const double l = t.size * (0.45 + 0.55 * p) * (0.85 + 0.3 * chance()), w = 0.7 + 0.5 * p; t.it->home = frame(t.p, t.x * w, t.y * l, t.z * w); t.it->color = heat(0.45 + 0.5 * p) * (0.9 * p); }
        }
        // take it apart, rock it on its mounts, drop new parts in
        const float cr = static_cast<float>(std::cos(st.rock)), sr = static_cast<float>(std::sin(st.rock));
        const auto settle = [&](Item& it) {
            M4& m = it.m; m = it.home; const double f = it.fresh > 0 ? smooth(it.fresh) : 0;
            m[12] += static_cast<float>(it.out.x * explode + f * 0.25); m[13] += static_cast<float>(it.out.y * explode - f * 0.30); m[14] += static_cast<float>(it.out.z * explode + f * (it.out.z > 0 ? 0.4 : 0.1));
            if (st.rock != 0) for (int c = 0; c < 4; ++c) { const float y = m[c * 4 + 1], z = m[c * 4 + 2]; m[c * 4 + 1] = y * cr - z * sr; m[c * 4 + 2] = y * sr + z * cr; }
        };
        for (auto& it : items) settle(*it);
        for (auto& it : exhaustItems) settle(*it);
    }
    void pop(int bank, double size) { for (auto& t : tips) if (t.bank == bank || tips.size() == 1 || (tips.size() == 2 && chance() < 0.5)) { t.life = 1; t.size = std::max(0.12, size) * 0.42; } }

private:
    // A pulse leaving the port and running down its header, timed from the exhaust valve.
    static void shape(Wave& w, double a, double o, double c, const Pose& st, bool more) {
        const double u = (a - o) / (c - o) * 1.25; if (!more) w.fill(0);
        if (u < 0 || u > 1.5) return;
        for (int k = 0; k < 8; ++k) { const double q = u * 1.25 - 0.1 - k / 8.0; w[k] = std::max(w[k], static_cast<float>(std::exp(-q * q * 26) * (0.18 + 0.95 * st.load) * std::max(st.fuel, 0.15) + (q > 0 && q < 0.8 ? st.late * 0.5 * chance() : 0))); }
    }
    // Further down, the pulses of one bank follow one another.
    double follow(const Section& l, int k, const Pose& st, bool twin) const {
        double y = 0; const double cyc = s.cycle(), f = (l.j + (k + 0.5) / 8) * 0.55 / std::max<double>(3, static_cast<double>(line.size()));
        for (auto& c : s.cyl) { if (s.kind != Kind::Rotary && twin && (c.side ? 1 : 0) != l.bank) continue; double a = std::fmod(std::fmod(st.deg - c.fire, cyc) + cyc, cyc) / cyc - s.evo / 720 - 0.20 - f; a -= std::floor(a); if (a > 0.5) a -= 1; y += std::exp(-a * a * 900); }
        return y * (0.10 + 0.60 * st.load) * std::max(st.fuel, 0.1) * (1 - l.j * 0.06);
    }
};

}  // namespace draw
