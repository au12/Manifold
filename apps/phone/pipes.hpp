// SPDX-License-Identifier: MIT
// The exhaust: where the pipes run on each kind of engine, the turbo, and the sections the simulation works with laid end to end.
// A pipe leaves its port, clears the engine and its flywheel, and never crosses another. This is web/public/js/pipes.js in C++.
#pragma once
#include "boosters.hpp"
#include "cushion.hpp"

namespace draw {

class Pipes {
public:
    using Port = Body::Port; using Section = Body::Section;

    Pipes(Body& body, const std::vector<PipeSpec>& list, const Parts& p) : m(body), sections(list), parts(p), B(body.B), A(body.A), S(body.S), metal(p.metal == 1 ? TITAN : p.metal == 2 ? RUST : ALLOY) {
        r = B * (parts.manifold ? 0.150 : 0.140); gap = r * 2.12; bend = B * 0.32; clear = m.cr * 1.15 + B * 0.07;                       // clear: past the crankcase and the flywheel
        kind = m.crossAt >= 0 ? (parts.mid == 2 ? 1 : parts.mid == 3 ? 2 : m.s.cross) : 0;                                                  // 1 an X between the two sides, 2 an H
        const PipeSpec* big = &sections[0]; for (auto& q : sections) if (q.part == Part::Pipe || q.part == Part::Collector) { big = &q; break; }
        std::set<int> all; for (auto& q : m.port) all.insert(q.c.bank);
        lanes = m.across && !m.vee && all.size() > 2;                                                                                     // lanes: a motorcycle with a pipe for each cylinder
        double fat = 0; for (auto& q : sections) if (q.part == Part::Chamber || lanes) fat = std::max(fat, q.dia);
        unit = fat > 0 ? B * 0.56 / fat : B * clamp(0.30 * big->dia / m.s.bore, 0.16, 0.33) / big->dia; main = rad(*big);
    }

    void fit() {
        std::set<int> all; for (auto& q : m.port) all.insert(q.c.bank);
        const bool many = all.size() > 1, turbo = sections[0].part == Part::Turbo;
        if (lanes) return sideBySide();
        if (all.size() > 2) return stubs();
        if (m.radial) return ring();
        if (m.across) return m.place.size() > 1 && !m.vee ? underneath() : m.vee ? astride() : single();
        if (m.flat && !many) return turbo ? boxerTurbo() : crosswise();
        if (m.vee && !many) return center();
        for (int bank : all) {
            Bank b; b.no = bank; for (auto& q : m.port) if (q.c.bank == bank) b.list.push_back(&q);
            std::stable_sort(b.list.begin(), b.list.end(), [](auto* a, auto* c) { return a->c.x < c->c.x; }); const auto& c = b.list[0]->c; b.u = c.hu; b.ex = c.hx; b.side = many ? c.sign : 1;
            double mean = 0; for (auto* q : b.list) mean += header(q->c.i) / static_cast<double>(b.list.size());
            b.log = !parts.manifold && mean < m.s.bore * 4 && b.list.size() > 1; b.up = dot(b.list[0]->p, b.u); b.out = dot(b.list[0]->p, b.ex); b.wall = m.s.kind == Kind::Rotary || m.tight || m.s.train == Valvetrain::SideValves ? m.face : B * 0.571; b.first = c.x; b.last = b.list.back()->c.x;
            fly = b.ex * 0.42; if (turbo && m.s.turbos > 3) blownTwice(b); else if (turbo) blown(b); else if (b.log) cast(b); else fan(b);
        }
        join(static_cast<int>(all.size()));
    }

private:
    struct Bank { int no = 0; std::vector<const Port*> list; V3 u, ex; double side = 1, up = 0, out = 0, wall = 0, first = 0, last = 0; bool log = false, inner = false; };
    struct Inlet { V3 inlet, outlet; double r; };
    Body& m; const std::vector<PipeSpec>& sections; const Parts& parts; double B; V3 A, S, metal; double r, gap, bend, clear, unit, main; int kind; bool lanes = false; V3 fly, trail{0, -0.05, 0.30};          // how the pipes at the engine, and those behind it, move in the exploded view

    double rad(const PipeSpec& q) const { return clamp(q.dia * unit, B * 0.07, B * 0.72); }
    double header(int i) const { const double h = i < static_cast<int>(m.s.cyl.size()) ? m.s.cyl[i].header : 0; return h > 0 ? h : 0.4; }
    static double sum(const Points& w) { double t = 0; for (size_t k = 1; k < w.size(); ++k) t += len(w[k] - w[k - 1]); return t; }
    Wave* wave() { m.waves.push_back(std::make_unique<Wave>()); m.waves.back()->fill(0); return m.waves.back().get(); }
    Item* put(const char* name, const Geo& g, const Style& o) { if (o.it.layer != Layer::Glow) for (V3 p : g.p) m.low = std::min(m.low, static_cast<double>(p.y)); Item* it = m.add(name, g.mesh(), Body::here(), o, true); if (it->part == Group::Down || it->part == Group::Muffler) it->apart = m.down; return it; }
    // In a bank's own terms: x along the crank, up its bores, out of its exhaust side.
    V3 at(const Bank& b, double x, double up, double out) const { return A * x + (b.u * up + b.ex * out); }

    void header(const Port& q, const Points& corners, double turn = 0) {
        flange(q.p, q.d, r, q.c.i, q.c.bank); put("header", Geo().pipe(corners, r, turn > 0 ? turn : bend, 14), Style().color(metal).rough(parts.manifold ? 0.25 : 0.55).wave(&m.pulse[q.c.i]).heats().out(fly).header(q.c.i).cyl(q.c.i).bank(q.c.bank));
    }
    void flange(V3 p, V3 d, double in, int cyl, int bank) { const double w = in + B * 0.055, t = B * 0.055; put("flange", Geo().put(Geo().lathe({{in, 0}, {w, 0}, {w, 0}, {w, t}, {w, t}, {in, t}}, 18), facing(p, d)), Style().color(STEEL).out(fly * 0.86).cyl(cyl).bank(bank)); }
    // Where n pipes lie together: near ones in rows, the rest on top of them. Row 0 is the lowest.
    struct Row { int row, lay, of; };
    static std::vector<Row> rows(int n) { const int k = n > 3 ? (n + 1) / 2 : n == 3 ? 2 : n; std::vector<Row> o; for (int j = 0; j < n; ++j) o.push_back(j < k ? Row{j, 0, k} : Row{j - k, 1, n - k}); return o; }

    // Pipes fanning down and back into one: the front ones next to the engine and lowest, so none has to cross another.
    // Two layers a pipe's width apart, and in each the pipes turn into the bundle one after the other, the steepest last.
    void fan(const Bank& b) {
        const auto& list = b.list; const V3 u = b.u, ex = b.ex; const double up = b.up, out = b.out, g = gap; const int n = static_cast<int>(list.size()); const auto row = rows(n); const bool deep = row.back().lay || std::any_of(row.begin(), row.end(), [](const Row& q) { return q.lay; }), far = parts.manifold == 2, equal = parts.manifold == 1, rotary = m.s.kind == Kind::Rotary;
        const double half = (deep ? g / 2 : 0) + r, z = m.flat ? B * 1.30 : rotary ? b.wall + B * 0.40 : clear + half + B * 0.03, y = m.flat ? -std::max(m.under, B * 0.86) - B * 0.02 - half : rotary ? up - B * 1.3 : -B * (far ? 1.0 : 0.72);
        const V3 C{0, y, z * b.side}; const double cu = dot(C, u), co = dot(C, ex), o1 = std::max(out + B * (far ? 0.42 : 0.34), b.wall + r + B * 0.1), t0 = cu - up, t1 = co - o1, drop = std::hypot(t0, t1); const P2 down{t0 / drop, t1 / drop}, off{down.y, -down.x};
        std::vector<P2> spot; for (auto& w : row) { const double q = ((w.of - 1) / 2.0 - w.row) * g, e = deep ? (w.lay - 0.5) * g : 0; spot.push_back({cu + down.x * q + off.x * e, co + down.y * q + off.y * e}); } const double wide = g / std::max(0.4, std::fabs(down.x));
        // where each pipe turns: far enough behind the one below it for both to bend side by side
        std::vector<double> xa(n); for (int k = 0; k < n; ++k) { if (!row[k].row) { xa[k] = b.last + B * (n == 1 ? 0.4 : 0.52) + (far ? B * 1.25 : equal ? B * 0.15 : 0); continue; } const double fall = std::hypot(spot[k].x - up, spot[k].y - o1 - row[k].lay * wide), way = xa[k - 1] - list[k]->c.x; xa[k] = xa[k - 1] + g * std::tan(std::atan2(fall, way) / 2); }
        const double xc = *std::max_element(xa.begin(), xa.end()) + B * 0.36; Points ends;
        const bool comb = m.flat && n > 4;      // too little room to fall slowly past many ports, so each goes to its own lane at once
        const auto way = [&](int k, double more) { const double o = o1 + row[k].lay * wide + more, x = dot(list[k]->p, A); return Points{list[k]->p, at(b, x, up, o), at(b, comb ? std::min(xa[k], x + (up - spot[k].x) * 0.9) : xa[k], spot[k].x, spot[k].y), at(b, xc + B * 0.03, spot[k].x, spot[k].y)}; };
        const double want = equal ? sum(way(0, 0)) + B * 0.25 : 0; double more = 0;
        for (int k = 0; k < n; ++k) {
            if (equal) { double lo = more, hi = B * 1.7; for (int j = 0; j < 24; ++j) { const double mid = (lo + hi) / 2; if (sum(way(k, mid)) < want) lo = mid; else hi = mid; } more = lo; }
            const Points w = way(k, more); header(*list[k], w); ends.push_back(mad(w[3], X, -B * 0.03));
        }
        lay(b.no, b.side, {at(b, xc, cu, co)}, 0, ends);
    }
    // A short cast manifold: every port opens into one log, which leads back and down.
    void cast(const Bank& b) {
        const double in = B * 0.19, e = std::max(b.out + B * 0.42, b.wall + in + B * 0.08), h = b.up - B * (m.s.train == Valvetrain::SideValves ? 0.40 : 0.10), y = -B * 0.60, z = (clear + main) * b.side, x = b.last + B * 0.42; log(b, e, h, in, x);
        lay(b.no, b.side, {at(b, x, h, e), at(b, b.last + B * 0.80, h, e), {std::max(m.xEnd + B * 0.75, b.last + B * 1.7), y, z}});
    }
    void log(const Bank& b, double e, double h, double in, double to, const std::pair<double, V3>* neck = nullptr, double wide = 0) {
        const Way w({at(b, b.first - B * 0.18, h, e), at(b, to, h, e)}, B); const double l = w.length(), c = in * 0.5 / l; Geo g; g.along(w, 0, l, neck ? std::vector<P2>{{0, 0}, {in * 0.7, 0}, {in, c}, {in, 1 - c}, {in * 0.7, 1}, {0, 1}} : std::vector<P2>{{0, 0}, {in * 0.7, 0}, {in, c}, {in, 1}}, 18);
        if (neck) g.pipe({at(b, neck->first, h, e), neck->second}, wide, B * 0.2, 14);
        Body::Log o; for (auto* q : b.list) { const double x = dot(q->p, A), dir = neck && neck->first < x ? -1 : 1; const bool near = neck && std::fabs(neck->first - x) < B * 0.1; header(*q, near ? Points{q->p, at(b, x, b.up, e)} : Points{q->p, at(b, x, b.up, e - B * 0.06), at(b, x + dir * B * 0.36, h, e)}, B * 0.24); o.from.push_back(q->c.i); }
        o.wave = wave(); o.it = put("log", g, Style().color(mix(metal, RUST, 0.55)).rough(0.7).wave(o.wave).heats().out(b.ex * 0.42).bank(b.no)); o.it->log = true; m.logs.push_back(o);
    }
    // A turbo hangs beside the block under the ports. Pipes come from the front and the back and drop into it, nearest ones innermost.
    V3 blown(const Bank& b, bool on = true) {
        const bool rotary = m.s.kind == Kind::Rotary; const double top = b.up, xt = (b.first + b.last) / 2, k = millimeter(), low = std::max(b.wall, m.vee || rotary ? 0 : m.cr * 1.1), eT = low + std::max(k * 73 + B * 0.05, k * 50 + B * 0.28), hT = top - std::max(B * (rotary ? 0.95 : 1.15), k * 66 + B * 0.45); const Inlet t = turbo(b.no, at(b, xt, hT, eT), b.u, b.ex, b.ex * 0.42, m.vee || rotary ? b.u : b.u * -1, m.s.turbos > 3 ? -80 : 0, !b.inner, b.inner);
        if (b.log) { const std::pair<double, V3> neck{xt, t.inlet}; log(b, std::max(b.out + B * 0.42, b.wall + B * 0.30), top - B * 0.10, B * 0.19, b.last + B * 0.18, &neck, t.r); }
        else {
            struct One { const Port* q; int dir, lay; }; const double g = gap, e0 = std::max(b.out + B * 0.34, b.wall + r + B * 0.1), hm = std::min(top - B * 0.40, hT + B * 0.75); const Port* mid = nullptr; for (auto* q : b.list) if (!mid && std::fabs(q->c.x - xt) < B * 0.3) mid = q;
            const int first = mid ? 1 : 0; std::vector<One> all; if (mid) all.push_back({mid, 0, 0}); int most[2] = {0, 0};
            for (int k = static_cast<int>(b.list.size()) - 1; k >= 0; --k) if (b.list[k] != mid && b.list[k]->c.x <= xt) all.push_back({b.list[k], -1, first + most[0]++});
            for (auto* q : b.list) if (q != mid && q->c.x > xt) all.push_back({q, 1, first + most[1]++});
            const auto way = [&](const One& o, double rise) { const double x = o.q->c.x, xi = xt + o.dir * g / 2, e = e0 + o.lay * g; Points w{o.q->p, at(b, x, top, e)}; if (o.dir && rise > B * 0.05) { w.push_back(at(b, x, top + rise, e)); w.push_back(at(b, xi, top + rise, e)); } else if (o.dir) w.push_back(at(b, xi, top, e)); w.push_back(at(b, xi, hm - B * 0.03, e)); return w; };
            double want = 0; if (parts.manifold == 1) { for (auto& o : all) want = std::max(want, sum(way(o, 0))); want += B * 0.4; }
            Points ends; for (auto& o : all) { const Points w = way(o, want > 0 ? clamp((want - sum(way(o, 0))) / 2, 0, B * 1.15) : 0); header(*o.q, w, B * 0.24); ends.push_back(mad(w.back(), b.u, B * 0.03)); }
            const Way w({at(b, xt, hm, e0 + (std::max(most[0], most[1]) + first - 1) * g / 2), t.inlet}, B); put("merge", Geo().merge(w, 0, w.length(), ends, r, t.r), Style().color(metal).rough(0.4).heats().out(b.ex * 0.40).header(b.list[0]->c.i).bank(b.no));
        }
        if (!on) return t.outlet;
        const V3 p = t.outlet; const double y = rotary ? p.y : -B * 0.50, z = std::max(std::fabs(p.z) * (m.vee ? 0.72 : 1), clear + main) * b.side, x = std::max(m.xEnd + B * 0.55, p.x + B * 0.4 + std::fabs(p.y - y) * 0.85);
        lay(b.no, b.side, {p, mad(p, X, B * 0.32), {x, y, z}}, 1); return p;
    }
    // Half of a W's bank on each of two turbos. The front one's pipe dives under the rear one and joins its pipe behind it.
    void blownTwice(const Bank& b) {
        const auto n = static_cast<long>(b.list.size() / 2); V3 ends[2]; for (int k : {0, 1}) { Bank h = b; h.list = k ? std::vector<const Port*>(b.list.begin() + n, b.list.end()) : std::vector<const Port*>(b.list.begin(), b.list.begin() + n); h.first = h.list[0]->c.x; h.last = h.list.back()->c.x; h.inner = k > 0; ends[k] = blown(h, false); }
        const V3 front = ends[0], rear = ends[1]; const double y = -B * 1.05, low = -B * 2.3, z = std::max(std::fabs(rear.z) * 0.72, clear + main) * b.side, x = std::max(m.xEnd + B * 0.55, rear.x + B * 0.4 + std::fabs(rear.y - y) * 0.85);
        lay(b.no, b.side, {rear, mad(rear, X, B * 0.32), {x, y, z}}, 1);
        put("join", Geo().pipe({front, mad(front, X, B * 0.34), {front.x + B * 1.2, low, z}, {x - B * 0.7, low, z}, {x + B * 0.2, y, z}}, main * 0.92, B * 0.40, 18), Style().color(metal).heats().out(b.ex * 0.42 + V3{0, -0.3, 0}).rough(0.4).bank(b.no));
    }

    // A turbo at c, its shaft along the crank and the turbine behind. up: where the exhaust comes in from; out: away from the engine. blow: which way the compressor
    // blows. On which side it does follows from the way the wheels turn. off: how it moves in the exploded view. hold: how much further back it all goes when it is taken apart. room: for a filter in front of it.
    Inlet turbo(int bank, V3 c, V3 up, V3 out, V3 off, V3 blow, double hold = 0, bool room = true, bool inner = false) {
        const double k = millimeter(), a0 = std::atan2(-dot(blow, out), dot(blow, up)); const Turbo t = std::fabs(a0) < 1 ? makeTurbo(a0, -1.21, -0.31) : up.y > 0 ? makeTurbo(a0, -0.6, 0.9) : makeTurbo(a0, 0.9, -0.6); const V3 x = X * k, y = up * k, z = out * k; const M4 place = frame(c, x, y, z);
        const auto turn = [&](V3 p) { return x * p.x + (y * p.y + z * p.z); }; const auto to = [&](V3 p) { return c + turn(p); }; const auto away = [&](V3 p) { return inner ? V3{} : turn({p.x + hold, p.y, p.z}); }; Body::Vent valve; const bool shown = bank == m.near && !inner;
        for (auto& q : t.parts) {
            const std::string name = q.name; if ((name == "diverter" || name == "poppet") && !m.s.bov) continue; const bool hot = name == "turbine", opens = hot || name == "core" || name == "backplate" || name == "compressor" || name == "diverter"; Style o = Style().color(q.color).rough(q.rough).out(off).bank(bank).inner(inner).apart(away(q.apart)).opens(opens); if (hot) o.heats();
            Item* it = put(q.name, Geo().put(q.g, place), o); it->turbine = hot; if (name == "poppet") m.poppets.push_back({it, turn({-16, 0, 0})}); if (name == "diverter") valve = {it, to(t.puff), norm(turn(t.dv))};
        }
        const auto wheel = [&](const char* name, const Geo& g, V3 color, double s, double at, double apart) { m.wheels.push_back({put(name, Geo().put(g, frame({}, X * k, Y * k, Z * k)), Style().color(color).rough(0.25).out(off).quick().bank(bank).inner(inner).apart(away({apart, 0, 0}))), to({at, 0, 0}), up, out, X * s}); }; wheel("wheel", coldWheel(), BRIGHT, -1, -49.4, -46); wheel("hotwheel", hotWheel(), TITAN, 1, -4.5, 26);
        m.cold.push_back({to({-96, 0, 0}), to(t.cold.out), blow, X, k * 26, room, {}, valve, away({-145, 0, 0}), bank, shown}); if (!inner) m.down = away({95, 0, 0});
        const V3 in = to(t.inlet), end = to({34, 0, 0}); if (shown) { m.ways = {}; for (V3 p : t.cold.way) m.ways.air.push_back(to(p)); Points gas{mad(in, up, B * 0.5)}; for (V3 p : t.gas) gas.push_back(to(p)); gas.push_back(mad(end, X, B)); m.ways.gas = spread(gas, k * 5); if (valve.it) { Points l; for (V3 p : t.loop) l.push_back(to(p)); m.ways.loop = spread(l, k * 14); } } return {in, end, std::min(B * 0.19, k * 17)};
    }
    // A millimeter, at the size the simulation reckons the wheel to have (wheelDia in engine.hpp). No wheel is wider than its cylinder.
    double millimeter() const { const Look& s = m.s; return B / 51 * std::min(0.95, 0.051 / s.bore * std::sqrt(s.hp * (s.diesel ? 1.5 : 1) / 220 / std::max(1, s.turbos))); }

    // A motorcycle's row of pipes: down in front, under the crankcase, together behind it and up to the muffler.
    void underneath() {
        std::vector<const Port*> list; for (auto& q : m.port) list.push_back(&q);
        std::stable_sort(list.begin(), list.end(), [](auto* a, auto* b) { return a->c.x < b->c.x; }); const int n = static_cast<int>(list.size()); const double cr = m.cr, g = gap, front = std::max(m.face + B * 0.30, cr * 1.1 + B * 0.08 + r), y0 = -m.under - B * 0.07 - r, xc = B * 0.70, mid = (n - 1) / 2.0; Points ends; const auto P = [&](double x, double y, double s) { return A * x + (Y * y + S * s); }; fly = {-0.15, -1.15, 0}; trail = {0, -1.15, 0};
        for (int k = 0; k < n; ++k) {
            const auto& q = *list[k]; const double lay = n > 2 && std::fabs(k - mid) > 0.75 ? 1 : 0, to = n == 3 ? (k - 1) * g / 2 : (k > mid ? 1 : k < mid ? -1 : 0) * g / 2, y = y0 - lay * g, s = front + lay * g;
            header(q, {q.p, P(q.c.x, q.p.y, s), P(mix(q.c.x, to, 0.42), y, s), P(to, y, -xc + B * 0.5), P(to, y, -xc - B * 0.03)}, B * 0.42); ends.push_back(P(to, y, -xc));
        }
        const double y = y0 - (n > 2 ? g / 2 : 0), x = std::max(xc + B * 0.7, cr * 1.3); lay(0, 1, {{xc, y, 0}, {x, y, 0}, {x + B * 1.1, B * 0.05, B * 0.9}}, 0, ends);
    }
    // A pipe for each of a motorcycle's cylinders: down in front, and back under the engine side by side, each in its own lane.
    void sideBySide() {
        const bool bellied = m.two; double fat = 0; for (auto& q : sections) fat = std::max(fat, rad(q));
        const double cr = m.cr, front = std::max(m.face + B * 0.30, cr * 1.1 + B * 0.10 + (bellied ? fat : r)), y = -m.under - B * 0.08 - fat, fall = bellied ? -1.4 : -1.15; fly = {-0.15, fall, 0}; trail = {0, fall, 0};
        for (auto& q : m.port) {
            const auto& c = q.c; const auto P = [&](double up, double s) { return A * c.x + (Y * up + S * s); }; const double up = q.p.y, y1 = up - B * 0.52; header(q, bellied ? Points{q.p, P(up, front), P(y1, front)} : Points{q.p, P(up, front), P(y, front), P(y, 0)}, B * 0.45);
            lay(c.bank, 1, bellied ? Points{P(y1, front), P(y, front), P(y, -B * 0.5)} : Points{P(y, 0)}, 0, {}, bellied ? 1e9 : 0);
        }
    }
    // A V across the frame: one pipe comes down in front and passes the crankcase, the other comes down behind and meets it.
    void astride() {
        std::vector<const Port*> front, rear; for (auto& q : m.port) (q.p.x < 0 ? front : rear).push_back(&q);
        const auto near = [](auto* a, auto* b) { return a->p.z < b->p.z; }; std::stable_sort(front.begin(), front.end(), near); std::stable_sort(rear.begin(), rear.end(), near);
        const double cr = m.cr, g = gap; const bool wide = m.port.size() > 2, beside = m.half < 40; Points ends; const double z = beside ? m.length + B * 0.08 + r : 0, low = beside ? -cr * 0.90 : -m.under - B * 0.08 - r; double rx = -1e9; for (auto* q : rear) rx = std::max(rx, q->p.x);
        const auto spread = [&](const std::vector<const Port*>& l, size_t k) { return z + (wide ? (static_cast<double>(k) - (static_cast<double>(l.size()) - 1) / 2) * g : 0); }; const double xc = rx + B * (beside ? 0.95 : 1.05), xf = -(cr * 1.13 + r + B * 0.10); fly = beside ? V3{0, 0, 0.75} : V3{0, -0.80, 0}; trail = fly;
        for (size_t k = 0; k < front.size(); ++k) {
            const auto& q = *front[k]; const V3 p = q.p, d = q.d; const double z1 = spread(front, k);
            header(q, d.y < -0.9 ? Points{p, mad(p, d, B * 0.22), {p.x - B * 0.10, low, mix(p.z, z1, 0.3)}, {cr * 0.6, low, z1}, {xc + B * 0.03, low, z1}}
                : beside ? Points{p, mad(p, d, B * 0.34), {xf, B * 0.55, z1 * 0.45}, {xf + r * 0.5, -B * 0.15, z1}, {-cr * 0.5, low, z1}, {xc + B * 0.03, low, z1}} : Points{p, mad(p, d, B * 0.34), {std::min(xf, p.x * 0.72), -cr * 0.7, mix(p.z, z1, 0.4)}, {-cr * 0.8, low, z1}, {xc - B * 0.4, low, z1}, {xc + B * 0.03, low, z1}}, B * 0.5); ends.push_back({xc, low, z1});
        }
        for (size_t k = 0; k < rear.size(); ++k) { const auto& q = *rear[k]; const V3 p = q.p; const double z1 = spread(rear, k), y = low + g; header(q, {p, mad(p, q.d, B * 0.36), {xc - B * 0.42, y + B * 0.8, mix(p.z, z1, 0.7)}, {xc - B * 0.34, y, z1}, {xc + B * 0.03, y, z1}}, B * 0.4); ends.push_back({xc, y, z1}); }
        lay(0, 1, {{xc, low + g / 2, z}}, 0, ends);
    }
    // One cylinder: a saw's muffler sits right on the port; a dirt bike's pipe drops in front, passes low beside the crankcase and climbs to the muffler.
    void single() {
        const double cr = m.cr; const auto& q = m.port[0]; const V3 p = q.p; const double z = m.length + B * 0.10 + r, sk = std::max(cr * 1.1, B * 0.571);
        if (p.x > 0) { fly = trail = {0.3, 0, 0}; const V3 e = mad(p, X, B * 0.34); header(q, {p, e}); return lay(0, 1, {e}); }
        fly = trail = {0, 0, 0.75}; const double low = -cr * 0.98, high = m.D * 0.62, x1 = cr * 1.1 + B * 0.2; const V3 t0{x1, low, z}, t1{x1 + B * 1.0, high, z};
        if (sections[0].part == Part::Chamber) {                                                                          // the belly of a two-stroke's pipe hangs in front
            const double xf = -(sk + B * 0.64), y1 = p.y - B * 0.52, y2 = -cr * 0.55; header(q, {p, {xf, p.y, 0}, {xf, y1, 0}}, B * 0.5);
            return lay(0, 1, {{xf, y1, 0}, {xf, low - B * 0.05, 0}, {-sk - B * 0.16, low, z}, t0, t1}, 0, {}, y1 - y2);
        }
        const double xf = -(sk + B * 0.10 + r); header(q, {p, {p.x - B * 0.40, p.y, 0}, {xf, B * 0.45, z * 0.45}, {xf + r * 0.5, -B * 0.20, z}, {-cr * 0.45, low, z}, {B * 0.1, low, z}}, B * 0.5);
        lay(0, 1, {{B * 0.1, low, z}, t0, t1});
    }
    // Two banks into one turbo behind the engine, up in the middle: each bank's pipes gather beside it and sweep in.
    void center() {
        const double g = gap, xm = m.span / 2 + B * 0.12, k0 = millimeter(), xt = m.span / 2 + std::max(B * 1.12, k0 * 98 + B * 0.23), yT = std::max(m.cr * 1.15 + k0 * 66 + B * 0.1, B * 1.45), in = B * 0.18; const Inlet t = turbo(0, {xt, yT, 0}, Y, Z, {0.55, 0, -0.15}, Y, 125, false); const V3 meet = t.inlet, high = meet + V3{0, B * 0.26, 0};
        for (int sign : {-1, 1}) {
            std::vector<const Port*> list; for (auto& q : m.port) if (q.c.sign == sign) list.push_back(&q);
            std::stable_sort(list.begin(), list.end(), [](auto* a, auto* b) { return a->c.x > b->c.x; }); const auto& c = list[0]->c; fly = c.ex * 0.42; Bank k; k.u = c.u; k.ex = c.ex; const double up = dot(list[0]->p, c.u), out = dot(list[0]->p, c.ex), n = static_cast<double>(list.size()), e = out + B * 0.34 + (n - 1) * g / 2; Points ends;
            for (size_t j = 0; j < list.size(); ++j) { const double o = out + B * 0.34 + static_cast<double>(j) * g; header(*list[j], {list[j]->p, at(k, list[j]->c.x, up, o), at(k, xm + B * 0.03, up, o)}, B * 0.24); ends.push_back(at(k, xm, up, o)); }
            const V3 a = at(k, xm, up, e); const Way w({a, mad(a, X, B * 0.75), {high.x, high.y, a.z * 0.42}, {high.x, high.y, high.z + sign * in * 0.5}}, B * 0.5); const double l = B * 0.55;
            put("merge", Geo().merge(w, 0, l, ends, r, in).along(w, l, w.length(), {{in, 0}, {in, 1}}, 18), Style().color(metal).rough(0.3).heats().out({0.1, 0.25, sign * 0.3}).header(c.i).bank(0));
        }
        const Way w({mad(high, Y, B * 0.20), meet}, B); const double q = B * 0.19; put("join", Geo().along(w, 0, w.length(), {{0, 0}, {q * 0.8, 0}, {q * 1.05, 0.15}, {q, 1}}, 18), Style().color(metal).heats().out({0.1, 0.25, 0}).header(0));
        lay(0, 1, {t.outlet}, 1);
    }
    // A boxer with one turbo: the far pipes cross under the crankcase, all four meet, and the turbo sits high behind the near bank.
    void boxerTurbo() {
        const double g = gap; std::vector<const Port*> near, far; for (auto& q : m.port) (q.c.sign > 0 ? near : far).push_back(&q);
        for (auto* l : {&near, &far}) std::stable_sort(l->begin(), l->end(), [](auto* a, auto* b) { return a->c.x < b->c.x; });
        const double z = B * 1.15, y1 = -std::max(m.under, B * 0.60) - B * 0.09 - r, xc = near.back()->c.x + B * 0.95; Points ends;
        // Seen along the way, the front pipe of each pair lies outside in the bend and the rear one turns inside it.
        const auto pair = [&](const std::vector<const Port*>& list, double y, double turn) { double xa = xc - B * 0.42; for (size_t k = 0; k < list.size(); ++k) { const V3 p = list[k]->p; const double zk = z + (static_cast<double>(k) - 0.5) * g * turn; if (k) xa += g * std::tan(std::atan2(std::fabs(zk - p.z), xa - p.x) / 2); header(*list[k], {p, {p.x, y, p.z}, {xa, y, zk}, {xc + B * 0.27, y, zk}}); ends.push_back({xc + B * 0.24, y, zk}); } };
        fly = {0, -0.80, 0}; pair(near, y1, 1); pair(far, y1 - g, -1);
        const double yT = B * 1.0, zT = z + B * 0.40, xt = xc + B * 1.62, l = B * 0.42, u = B * 0.19; const Inlet t = turbo(0, {xt, yT, zT}, {0, -1, 0}, Z, {0.08, 0.10, 0.3}, {0, 0, -1}, 28); const Way w({{xc + B * 0.24, y1 - g / 2, z}, {xt, y1 - g / 2, z}, t.inlet}, B * 0.38);
        put("merge", Geo().merge(w, 0, l, ends, r, u).along(w, l, w.length(), {{u, 0}, {u, 1}}, 18), Style().color(metal).rough(0.4).heats().out({0.1, -0.55, 0.3}).header(near[0]->c.i).bank(0));
        const V3 p = t.outlet; lay(0, 1, {p, mad(p, X, B * 0.32), {p.x + B * 1.35, -B * 0.55, zT}}, 1);
    }
    // A Beetle: two pipes from each side into a muffler that lies across the back, with two tips.
    void crosswise() {
        const double in = B * 0.20; fly = {0, -0.42, 0}; const double xc = m.xEnd + B * 0.62, y = -std::max(m.under, B * 0.62) - B * 0.10 - in, reach = B * 1.55; const V3 out{0.2, -0.05, 0};
        for (int sign : {-1, 1}) {
            std::vector<const Port*> list; for (auto& q : m.port) if (q.c.sign == sign) list.push_back(&q);
            std::stable_sort(list.begin(), list.end(), [](auto* a, auto* b) { return a->c.x < b->c.x; });
            for (size_t k = 0; k < list.size(); ++k) { const auto& q = *list[k]; const V3 p = q.p; const double z = sign * (k ? reach - B * 0.10 : reach - B * 0.62), h = y - (k ? 0 : gap * 0.4), up = std::min(mad(p, q.d, B * (k ? 0.36 : 0.62)).y, k ? y + B * 0.1 : h); header(q, {p, {p.x, up, p.z}, {xc - B * 0.75, h, z}, {xc, y, z}}); }
        }
        const auto across = [&](const char* name, double x, double h, double l, double R, V3 color, double rough, const PipeSpec& q, int j) {
            const Way w({{x, h, l}, {x, h, -l}}, B); const double e = R * 0.35 / (l * 2); Wave* v = wave(); Item* it = put(name, Geo().along(w, 0, l * 2, {{0, 0}, {R * 0.72, 0}, {R, e}, {R, 1 - e}, {R * 0.72, 1}, {0, 1}}, 26), Style().color(color).rough(rough).wave(v).heats().out(out)); m.line.push_back({q, {x, h, l}, {x, h, -l}, R, it, v, 0, j}); };
        double x = xc; for (int j = 0; j < static_cast<int>(sections.size()); ++j) {
            const PipeSpec& q = sections[j]; const double R = rad(q);
            if (q.part == Part::Collector) across("collector", xc, y, reach, in, metal, 0.35, q, j);
            else if (q.part != Part::Tip) { const double RR = std::max(R, B * 0.34), xm = xc + in + RR + B * 0.12, h = y + (RR - in) * 0.5; across("muffler", xm, h, reach * 0.92, RR, mix(metal, {0.75, 0.76, 0.75}, 0.3), 0.2, q, j); for (double z : {-0.6, 0.6}) put("join", Geo().pipe({{xc, y, z * B}, {xm - RR * 0.7, h, z * B}}, B * 0.12, B, 12), Style().color(metal).out(out)); x = xm + RR; }
            else for (int s : {1, -1}) { const double h = y + B * 0.02, z = s * B * 0.72; const V3 a{x - B * (x > xc ? 0.10 : 0), h, z}, b{x + B * 0.85, h, z}; const Way w({a, b}, 1); tip(w, 0, w.length(), a, b, R, R, 0, j, s > 0 ? &q : nullptr); }
        }
    }
    // A star's pipes run back into a ring behind it.
    void ring() {
        const double in = B * 0.17, x = B * 1.34, rr = m.D + B * 0.02, from = 128 * PI / 180, up = m.D + B * 0.217, e = m.face + B * 0.30; Points pts;
        for (auto& q : m.port) { fly = q.c.u * 0.30 + V3{0.45, 0, 0}; header(q, {q.p, m.by(q.c, up, e), m.by(q.c, up, e, B * 0.92), m.by(q.c, rr * 0.955, e * 0.9, x)}, B * 0.28); }
        for (int j = 0; j <= 48; ++j) { const double a = from + j / 48.0 * TURN; pts.push_back({x, std::cos(a) * rr, std::sin(a) * rr}); }
        put("ring", Geo().tube(pts, in, 12, 96), Style().color(metal).rough(0.5).heats().out({0.45, 0, 0}).header(0));
        lay(0, 1, {{x, std::cos(from) * rr, std::sin(from) * rr}});
    }
    void stubs() {                                                                                                                  // a short pipe for every cylinder, swept back. A dragster's are long and point up
        const bool raised = m.s.raised;
        for (auto& q : m.port) {
            fly = q.c.ex * 0.42; const V3 d = q.d, a = q.p, b = mad(a, d, B * (raised ? 0.50 : 0.36)), e = b + (raised ? (q.c.u + (X * 0.62 + d * 0.10)) * (B * 1.95) : X * (B * 0.46) + d * (B * 0.10)); const Way w({a, b, e}, B * (raised ? 0.40 : 0.30)); const double in = r * (raised ? 1.45 : 1.05); flange(a, d, in, q.c.i, q.c.bank);
            const Item* it = put("stub", Geo().along(w, 0, w.length(), {{in, 0}, {in, 0.6}, {in * 0.92, 1}, {in * 0.92, 1}, {in * 0.80, 1}, {in * 0.80, 1}, {in * 0.80, 0.55}, {0, 0.55}}, 16), Style().color(metal).wave(&m.pulse[q.c.i]).heats().out(q.c.ex * 0.4).header(q.c.i).cyl(q.c.i).bank(q.c.bank)); flame(e, norm(e - b), in * 0.9, q.c.bank, it);
        }
    }

    V3 behind(int j, double side) const { return {trail.x + 0.12 + j * 0.10, trail.y, trail.z * side}; }

    // Lays the sections end to end along a way: corners lead to its last straight, which runs on to the right.
    // first: the section to start with. ends: the pipes that become one in it. belly: how far a two-stroke's chambers reach.
    void lay(int bank, double side, const Points& corners, int first = 0, const Points& ends = {}, double belly = 0) {
        const std::vector<PipeSpec> list(sections.begin() + first, sections.end()); const int n = static_cast<int>(list.size()); const V3 last = corners.back(); const double soften = B * 0.55, turned = side < 0 ? -1 : 1; if (first) m.line.push_back({sections[0], corners[0], corners[0], B * 0.4, nullptr, wave(), bank, 0});
        const auto weigh = [](const PipeSpec& q) { return 0.10 + 0.72 * std::pow(q.len, 0.62); }; const auto chamber = [&](const PipeSpec& q) { return belly > 0 && q.part == Part::Chamber; }; double sum = 0, cl = 0; for (auto& q : list) if (chamber(q)) cl += q.len; else sum += weigh(q);
        const double total = clamp(sum * 0.52, 0.35, std::max(0.6, std::min(1.62, 2.12 - last.x))); const auto run = [&](Points p) { if (p.size() < 2) return 0.0; p.push_back(mad(p.back(), X, B * 1.2)); return Way(p, soften).length() - B * 1.2; }; const double lead = run(corners); belly = std::min(belly, lead);
        int soft = 0; for (int i = n - 1; i >= 0; --i) if (list[i].part == Part::Pipe || list[i].part == Part::Collector) soft = i;
        std::vector<double> big; for (auto& q : list) big.push_back(chamber(q) ? q.len / cl * belly : weigh(q) / sum * total);
        // what has to be longer than its share takes the room from the plain pipes; a muffler and a catalyst keep their proportions up to a length
        const auto packed = [&](const PipeSpec& q) { return q.part == Part::Muffler && (!m.s.fixed || m.s.bike); };
        const auto boxed = [](const PipeSpec& q) { return q.part == Part::Muffler || q.part == Part::Resonator || q.part == Part::Cat; };
        const auto room = [&](const std::map<int, double>& need) {
            double more = 0, rest = 0; for (auto& [i, l] : need) { more += std::max(0.0, l - big[i]); big[i] = std::max(big[i], l); }
            const auto spare = [&](int i) { return !need.count(i) && (list[i].part == Part::Pipe || list[i].part == Part::Collector) && (i || ends.empty()); };
            for (int i = 0; i < n; ++i) if (spare(i)) rest += big[i];
            const double k = std::max(0.6, 1 - more / rest); for (int i = 0; i < n; ++i) if (spare(i)) big[i] *= k;
        };
        if (!ends.empty()) big[0] = std::max(big[0], B * 0.95);
        std::map<int, double> own; for (int i = 0; i < n; ++i) if (const double most = list[i].part == Part::Muffler ? 1.8 : list[i].part == Part::Cat ? 0.55 : 0; most > 0) own[i] = std::min(2 * rad(list[i]) * list[i].len / list[i].dia, B * most);
        room(own);
        // an X: both sides lean in until they touch, and part again, no further than their mufflers need
        Points points = corners; const int cx = kind == 1 && std::any_of(m.port.begin(), m.port.end(), [&](const Port& q) { return q.c.bank != bank; }) ? m.crossAt - first : -1;
        if (cx > 0 && cx + 1 < n) {
            double fat = 0; for (auto& q : list) fat = std::max(fat, rad(q));
            const double z = std::fabs(last.z), touch = std::max(rad(list[cx]), rad(list[cx + 1])) * 0.99, z2 = std::min(z, fat * 1.12 + B * 0.06), d1 = z - touch, d2 = z2 - touch, lean = 0.62, flat = B * 0.16, l1 = B * 0.1 + std::hypot(d1, d1 * lean) + flat, l2 = flat + std::hypot(d2, d2 * lean) + B * 0.1;
            room({{cx, l1}, {cx + 1, l2}}); double x = last.x; for (int i = 0; i <= cx; ++i) x += big[i];
            x -= flat + d1 * std::hypot(1, lean) - d1 * lean; const auto to = [&](double dx, double w) { points.push_back({x + dx, last.y, w * turned}); }; to(-d1 * lean, z); to(0, touch); to(flat * 2, touch); to(flat * 2 + d2 * lean, z2);
        }
        big[soft] += lead - belly;
        // out of the side: the last pipe turns away from the car
        double all = 0; for (double l : big) all += l; const double done = run(points); int tail = -1; if (parts.exit == 1) for (int i = 0; i < n; ++i) if (list[i].part == Part::Pipe) tail = i;
        double left = std::max(B * 0.3, all - done);
        if (tail > 0) { double s = -done; for (int j = 0; j < tail; ++j) s += big[j]; s = std::max(B * 0.3, s + std::min(big[tail] * 0.45, B * 0.6)); points.push_back(mad(points.back(), X, s)); left = std::max(B * 0.4, left - s); }
        points.push_back(points.back() + (tail > 0 ? norm({0.62, 0, 0.78 * turned}) : X) * left);
        const Way way(points, soften); double s = 0;
        for (int i = 0; i < n; ++i) {
            const PipeSpec& q = list[i]; const int j = i + first; const double l = big[i], in = rad(q), prev = i ? rad(list[i - 1]) : in, next = i + 1 < n ? rad(list[i + 1]) : in, s0 = s, s1 = std::min(way.length(), s + l); Wave* v = wave(); Geo g; const V3 a = way.at(s0).p, b = way.at(s1).p; Style o = Style().color(metal).wave(v).heats().out(behind(j, turned)).rough(0.35).bank(bank); Item* it; s = s1;
            if (q.part == Part::Tip) it = tip(way, s0, s1, a, b, i && boxed(list[i - 1]) ? std::min(prev, in) : prev, in, bank, j, nullptr);
            else if (packed(q) && in > prev * 1.2) {                                  // a can, drawn see-through: the pipe runs on through it, full of holes, with a plate at either end
                const double c = std::min(prev, next), R = in * 0.95, at = std::min(0.16, in * 0.5 / l), w = B * 0.02 / l, step = (1 - 2 * at) / 7; std::vector<P2> core{{prev * 0.98, 0}, {c, at}};
                for (int k = 1; k < 7; ++k) { const double t = at + k * step; core.insert(core.end(), {{c, t - w}, {c, t - w}, {c * 1.12, t - w}, {c * 1.12, t - w}, {c * 1.12, t + w}, {c * 1.12, t + w}, {c, t + w}, {c, t + w}}); }
                core.insert(core.end(), {{c, 1 - at}, {next * 0.98, 1}}); g.along(way, s0, s1, core, 20); for (double t : {at, 1 - at}) g.along(way, s0, s1, {{c, t - w}, {R, t - w}, {R, t - w}, {R, t + w}, {R, t + w}, {c, t + w}}, 24);
                put("can", Geo().along(way, s0, s1, {{0, 0}, {in * 0.9, 0}, {in, 0.05}, {in, 0.95}, {in * 0.9, 1}, {0, 1}}, 28), Style().shell().out(behind(j, turned)).bank(bank)); it = put("muffler", g, o);
            } else if (boxed(q)) {
                const double e = std::min(0.22, in * 0.8 / l), i0 = std::min(prev, in), i1 = std::min(next, in); g.along(way, s0, s1, in <= prev * 1.05 ? std::vector<P2>{{in, 0}, {in, 1}} : std::vector<P2>{{i0, 0}, {in * 0.92, e * 0.7}, {in, e}, {in, e}, {in, 1 - e}, {in, 1 - e}, {in * 0.92, 1 - e * 0.7}, {i1, 1}}, 26);
                if (q.part == Part::Cat) for (int c = 0; c < 3; ++c) { const double t = 0.30 + c * 0.18; g.along(way, s0, s1, {{in, t}, {in * 1.05, t}, {in * 1.05, t + 0.05}, {in, t + 0.05}}, 26); }
                it = put(q.part == Part::Cat ? "cat" : q.part == Part::Muffler ? "muffler" : "resonator", g, o.color(q.part == Part::Cat ? RUST : q.part == Part::Muffler ? mix(metal, {0.75, 0.76, 0.75}, 0.3) : metal).rough(q.part == Part::Muffler ? 0.2 : 0.45));
            } else if (q.part == Part::Chamber) { const double of = i + 1 < n && list[i + 1].part == Part::Chamber ? (in + next) / 2 : next; g.along(way, s0, s1, {{i ? (prev + in) / 2 : r, 0}, {in, 0.5}, {of, 1}}, 28); it = put("chamberpipe", g, o); }
            else if (!ends.empty() && !i) { const double cone = std::min(l * 0.62, B * 0.62); g.merge(way, s0, s0 + cone, ends, r, in).along(way, s0 + cone, s1, {{in, 0}, {in, 1}}, 20); it = put("collector", g, o); }
            else { g.along(way, s0, s1, {{in, 0}, {in, 1}}, 20); it = put("pipe", g, o); }
            m.line.push_back({q, a, b, in, it, v, bank, j});
        }
    }
    Item* tip(const Way& w, double from, double to, V3 a, V3 b, double prev, double in, int bank, int j, const PipeSpec* q) {
        if (m.s.flap) { const Outlet o = fitCushion(m, a, in, behind(j, 1)); flame(o.far, X, o.t, bank, o.bag); return o.bag; }
        Item* it = put("tip", Geo().along(w, from, to, {{prev * 0.95, 0}, {in, 0.25}, {in * 1.02, 1}, {in * 1.02, 1}, {in * 0.86, 1}, {in * 0.86, 1}, {in * 0.80, 0.3}, {in * 0.80, 0.3}, {0, 0.3}}, 26), Style().color(metal).heats().out(behind(j, a.z < -1e-6 ? -1 : 1)).rough(0.15).bank(bank));
        flame(b, w.at(to).d, in, bank, it); if (q) m.line.push_back({*q, a, b, in, it, wave(), bank, j}); return it;
    }
    // Where the two sides meet: a sleeve over an X, a tube between them for an H.
    void join(int banks) {
        const size_t i = static_cast<size_t>(std::max(0, m.crossAt)), k = i + m.line.size() / 2; if (banks != 2 || !kind || k >= m.line.size()) return;
        const Section &a = m.line[i], &b = m.line[k]; Geo g; const double in = std::min(a.r, b.r);
        if (kind == 2) g.pipe({a.b, b.b}, in * 0.92, B, 16);
        else { std::vector<P2> o; const double w = std::fabs(a.b.z), R = in * 1.08; for (int j = 0; j < 28; ++j) { const double t = (j + 0.5) / 28 * TURN; o.push_back({(std::cos(t) > 0 ? w : -w) + std::cos(t) * R, std::sin(t) * R}); } g.put(Geo().extrude(o, -B * 0.15, B * 0.15), frame({mix(a.b.x, b.b.x, 0.5), a.b.y, 0}, Z, Y, X * -1)); }
        put("crossover", g, Style().color(metal).heats().out({0.12 + m.crossAt * 0.10, -0.05, 0}).rough(0.4));
    }
    void flame(V3 p, V3 d, double in, int bank, const Item* of) { m.tips.push_back(m.plume("flame", of, p, d, {{{in * 0.8, 0}, {in * 1.15, 0.25}, {in * 0.75, 0.62}, {0.001, 1}}, {{in * 0.5, 0}, {in * 0.7, 0.25}, {in * 0.4, 0.62}, {0.001, 0.7}}}, in, bank)); }
};

// ---- motion: heat and pressure in the pipes, the turbo's wheel, flames ------------------------------------------------
// Further down, the pulses of one bank follow one another.
inline double follow(const Body& m, const Body::Section& l, int k, const Pose& st, int banks) {
    double y = 0; int count = 0; const Look& s = m.s; const double cyc = s.cycle(), f = (l.j + (k + 0.5) / 8) * 0.55 / std::max(3.0, static_cast<double>(m.line.size()));
    for (auto& c : s.cyl) { if (s.kind != Kind::Rotary && banks > 1 && c.bank != l.bank) continue; ++count; for (double at : m.at) { double a = m.phase(st.deg - m.went * (1 - at), c.fire) / cyc - s.evo / 720 - 0.20 - f; a -= std::floor(a); if (a > 0.5) a -= 1; y += std::exp(-a * a * m.thin); } }
    return y / static_cast<double>(m.at.size()) * m.lift(count * 0.0555) * m.faint * (0.10 + 0.60 * st.load) * std::max(st.fuel, 0.1) * (1 - l.j * 0.06);
}
// The turbo's wheels, a part of the way back to where they were in the last picture. They turn from away from the engine to where the exhaust comes in.
inline void turnWheels(Body& m, double back) {
    const double a = m.spool - m.whirl * back, c = std::cos(a), q = std::sin(a); for (auto& e : m.wheels) e.it->home = frame(e.at, e.out * c + e.up * q, e.nose, e.up * c - e.out * q);
}
inline void moveLine(Body& m, const Pose& st, double dt) {
    m.whirl = std::max(0.0, st.spool - m.spool); m.spool = st.spool;
    const Look& s = m.s; const double H = st.heat; moveCushion(m, st);
    for (auto& it : m.exhaustItems) {
        if (it->header >= 0) { it->hot0 = H * 0.78; it->hot1 = H * 0.62; } else if (it->turbine) it->hot0 = it->hot1 = H * 0.70; else if (it->log) it->hot0 = it->hot1 = H * 0.72; else if (it->heats) it->hot0 = it->hot1 = H * 0.35;
        if (it->fresh > 0) it->fresh = std::max(0.0, it->fresh - dt * 2.2);
    }
    for (auto& l : m.logs) for (int k = 0; k < 8; ++k) { float y = 0; for (int i : l.from) y = std::max(y, m.pulse[i][std::min(7, 4 + (k >> 1))]); (*l.wave)[k] = y * 0.8f; }
    const int banks = m.line.empty() ? 1 : m.line.back().bank + 1; const double per = static_cast<double>(m.line.size()) / banks; m.smear(900, m.swept / s.cycle());
    for (auto& l : m.line) {
        if (l.it) { const double base = l.q.part == Part::Cat ? 0.66 : 0.55 - l.j / std::max(1.0, per) * 0.55; l.it->hot0 = H * std::max(0.0, base); l.it->hot1 = H * std::max(0.0, base - 0.06); }
        const int o = (l.bank * 12 + l.j) * 4; for (int k = 0; k < 8; ++k) (*l.wave)[k] = st.pipe && l.bank < 2 && l.j < 12 ? st.pipe[o + (k >> 1)] * 3.4f : static_cast<float>((*l.wave)[k] * (1 - m.fresh) + m.fresh * follow(m, l, k, st, banks));
    }
    for (auto& t : m.tips) {
        t.life = std::max(0.0, t.life - dt * 9); const double p = t.life; t.it->hide = p <= 0; if (p <= 0) continue;
        Body::blow(t, t.size * (0.45 + 0.55 * p) * (0.85 + 0.3 * m.flicker(t.bank)), 0.7 + 0.5 * p); t.it->color = heat(0.45 + 0.5 * p) * (0.9 * p);
    }
}

}  // namespace draw
