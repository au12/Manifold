// SPDX-License-Identifier: MIT
// The gas in the cylinders: cool air that streams in and fades as it is squeezed and warms, a spark, the flame that spreads from it, and
// what is left leaving through the exhaust valve. How dense it is, how hot, how much of it has burned and how fast it flows are the
// simulation's own numbers. Here they become the few that the shader needs (GAS in gl.js). This is web/public/js/gas.js in C++.
#pragma once
#include "parts.hpp"

namespace draw {

constexpr int GASES = 6, BURNED = 3, PLACES = 90;                                     // the numbers for each place in a cycle, which of them says how much has burned, and how many places the simulation notes them down for
constexpr double ROOF = 0.10;                                                        // how far the roof of a cylinder is above its deck, in bores
enum GasKind { SPACE, PORT, CHAMBER, SPARK };                                        // what the shader is to draw

inline Item* gasItem(Body& m, std::shared_ptr<Mesh> mesh, const M4& h, GasKind kind, V3 out, int cyl) { Item* it = m.add("gas", std::move(mesh), h, Style().gas().out(out).cyl(cyl)); it->g[24] = kind; it->flip = dot(cross({h[0], h[1], h[2]}, {h[4], h[5], h[6]}), {h[8], h[9], h[10]}) < 0; return it; }
inline void put(Item* it, int at, std::initializer_list<double> l) { for (double v : l) it->g[at++] = static_cast<float>(v); }
// A can that stands a little outside the round space it holds.
inline Geo can() { const double k = 1 / std::cos(PI / 24); return Geo().lathe({{0, 0}, {k, 0}, {k, 0}, {k, 1}, {k, 1}, {0, 1}}, 24); }
inline Geo ball() { return Geo().lathe({{0, -1}, {0.55, -0.8}, {0.95, -0.3}, {1, 0}, {0.95, 0.3}, {0.55, 0.8}, {0, 1}}, 16); }

// The charge has momentum. What streams in past the valve, pulled along by the piston, sets all of it rolling over like a wave. It rolls on while the
// piston stands still at the bottom, and faster the flatter it is squeezed, until friction has used that up; and then the fire stirs it. For every degree
// from the top where it fires, up to the end of the next cycle: how far it has rolled, how far it has streamed in, and how far out.
// An old engine squeezes its charge less flat than the drawing does (slack). A blower drives the air in harder than a crankcase.
constexpr int FLOW = 1200;
template <class F> Body::Flow momentum(const Body& m, const F& depth, double open, double close, double evo, double evc) {
    const double by = 720 / m.s.cycle(); Body::Flow f; for (auto* t : {&f.roll, &f.into, &f.out}) t->resize(FLOW); const auto fall = [&](double a) { return (depth((a + 1) / by) - depth((a - 1) / by)) * by / 2; }; double v = 0, spin = 0, mass = 0.12, r = 0, s = 0;
    for (int a = static_cast<int>(std::ceil(open)); a < FLOW; ++a) {
        const double H = depth(a / by); const bool on = a < close; v += ((!on ? 0 : m.s.cycle() == 360 ? (m.s.uniflow ? 0.13 : 0.085) * std::sin(PI * (a - open) / (close - open)) : 6 * std::max(0.0, fall(a))) - v) / (on ? 18 : 5) / by; if (on) { mass += v / by; spin += 0.16 * v * v / by; }
        const double w = 3 * spin / (mass * H); spin -= spin * w * 0.10 / (H * H) / by; f.into[a] = static_cast<float>(s += v * 0.27 / by); f.roll[a] = static_cast<float>(r += (w + (a > 700 ? 0.012 * std::exp(-std::max(0, a - 720) / 300.0) : 0)) / by);
    }
    v = s = 0; for (int a = static_cast<int>(std::ceil(evo)); a < 720; ++a) { const bool on = a < evc; v += ((on ? 6 * std::max(0.0, -fall(a)) + 0.12 * std::exp((evo - a) / 25) : 0) - v) / (on ? 12 : 5) / by; f.out[a] = static_cast<float>(s += v * 0.27 / by); }
    return f;
}
inline double flown(const std::vector<float>& t, double a) { const int k = std::min(FLOW - 2, static_cast<int>(std::floor(a))); return mix(t[k], t[k + 1], a - k); }

inline void fitGas(Body& m) {
    const Look& s = m.s; const double B = m.B, D = m.D, R = m.R, LL = m.LL, r = m.gasR = B * 0.485; const V3 A = m.A; const bool side = s.train == Valvetrain::SideValves, four = s.valves != 2, two = s.cycle() == 360; const auto mesh = can().mesh(), round = ball().mesh();
    const auto depth = [&](double a) { return (R + LL - R * std::cos(a * RAD) - std::sqrt(LL * LL - std::pow(R * std::sin(a * RAD), 2)) + B * (ROOF + 0.04)) / r; }; const auto wall = [&](double a) { return -(depth(a) + depth(180)) / 2; }; m.opens = two ? s.ivo * 2 : std::min(s.ivo, 352.0); m.shuts = s.uniflow ? s.ivc * 2 : two ? 720 - m.opens : s.ivc; m.swirls = s.uniflow || (!two && (s.diesel || !four)); const double slack = std::max(0.0, 2 * R / (s.compression - 1) - B * (ROOF + 0.04)) / r; m.flow = momentum(m, [&](double a) { return depth(a) + slack; }, m.opens, m.shuts, two ? s.evo * 2 : s.evo, s.uniflow ? s.evc * 2 : two ? 720 - s.evo * 2 : s.evc);
    for (auto& c : m.place) {
        const auto at = [&](V3 p) { const V3 d = p - c.o; return V3{dot(d, A) / r, (dot(d, c.u) - D - B * ROOF) / r, dot(d, c.ex) / r}; }; const V3 out = c.u * 0.36; Body::Charge& q = m.gas[c.i]; Item* g = q.space = gasItem(m, mesh, frame(c.o, A, c.u, c.ex), SPACE, out, c.i);
        q.seed = c.i * 0.83; const V3 tip = at(q.tip); put(g, 20, {tip.x, tip.y, tip.z});
        if (!s.diesel) { const double l = B * 0.46; q.sparks[0] = gasItem(m, round, frame(mad(q.tip, c.u, -B * 0.034), A * l, c.u * l, c.w * l), SPARK, c.u * 0.85, c.i); }
        // where it comes in and goes out: ports in the wall, or a valve or a pair of them overhead or beside the bore, each with a port through the head to its pipe
        // beside the bore there is a pocket over the valves
        if (side) { q.pocket = gasItem(m, mesh, frame(m.by(c, D - B * 0.02, B * 0.72), A * (B * 0.46), c.u * (B * 0.12), c.ex * (B * 0.36)), SPACE, out, c.i); put(q.pocket, 12, {-0.5, -0.3, 0.2, 0, 0.5, -0.3, 0.2, 0, 0, 0, -0.9, 0}); }
        int n = 0; if (two) { put(g, 12, {0, wall(s.ivo), -0.4, 1.25}); put(g, 16, {0, wall(s.evo), 1.3, 0}); }
        for (auto& v : m.valves) if (v.c->i == c.i) {
            const int e = v.e; q.lit.push_back(v.it); const V3 up = v.up, p = at(v.seat), w = cross(A, up), way = e ? m.port[c.i].p : m.tight ? m.head(c, D + B * 0.217, -m.face) : m.by(c, D + B * (side ? -0.26 : 0.217), side ? m.face : -m.face, side ? -B * 0.235 : 0); Geo geo; double length = 0;
            if (side) put(g, 12 + e * 4, {p.x, -0.1, 1.75, 0}); else put(g, 12 + e * 4, {p.x, 0.42, p.z, four ? B * (m.row ? -0.21 : 0.19) / r : 0});
            for (int k = four ? -1 : 0; k <= (four ? 1 : 0); k += 2) { const V3 from = m.row ? mad(v.seat, w, k * B * 0.21) : mad(v.seat, A, k * B * 0.19); const Way l({mad(from, up, B * 0.01), mad(from, up, B * 0.13), way}, B * 0.25); length = l.length(); geo.along(l, 0, length, {{B * (four ? 0.115 : 0.145), 0}, {B * 0.105, 1}}, 14); }
            q.leads[n] = e; Item* it = q.ports[n++] = gasItem(m, geo.mesh(), Body::here(), PORT, c.u * (side ? 0.36 : 0.62), c.i); put(it, 27, {length / B * 3.2});
        }
    }
}
// The three chambers of a rotor, between its faces and the housing. size: from the middle of the housing to where it reaches furthest, wide: how thick it is. px, py: where the housing reaches out furthest, and the ports are.
inline void fitChambers(Body& m, const std::shared_ptr<Mesh>& mesh, const std::shared_ptr<Mesh>& round, double x, int r, double px, double py, double size, double wide, V3 out) {
    const double f = 1 / size; Item* sparks[2]; const size_t first = m.gas.size();
    for (int k = 0; k < 3; ++k) { Item* it = gasItem(m, mesh, frame({x - wide / 2, 0, 0}, Y * size, X * wide, Z * size), CHAMBER, out, r); put(it, 12, {py * f, 0, px * f, 0, -py * f, 0, px * f, 0, 0, 0, -0.76, 0}); Body::Charge q; q.space = it; q.seed = r * 1.9 + k * 0.83; m.gas.push_back(q); }
    for (int k : {0, 1}) sparks[k] = gasItem(m, round, frame({x, (k ? 1 : -1) * size * 0.145, -size * 0.735}, X * (size * 0.14), Z * (-size * 0.14), Y * (size * 0.14)), SPARK, out, r);
    for (size_t k = first; k < m.gas.size(); ++k) for (int j : {0, 1}) m.gas[k].sparks[j] = sparks[j];
}

// ---- what the simulation says ----------------------------------------------------------------------------------------------
struct Sight { double cold = 0, lit = 0, hot = 0, in = 0, out = 0; };
using Gas6 = std::array<float, GASES>;
// How it looks. Air is the bluer the denser it is, and the blue fades from 90 to 300 degrees C, to a haze in slow motion. What has burned shines by its heat, and while the flame spreads it is far hotter than the cylinder as a whole.
inline void lookAt(Sight& seen, const Gas6& v, double by, double haze) {
    const double rho = v[0], T = v[1], fresh = v[2], xb = v[3], lit = xb > 0 ? (1 - std::exp(-2.4 * rho * (1 - fresh))) * by : 0; seen.cold += std::pow(clamp(rho * fresh, 0, 1.6), 0.32) * (1 - (1 - haze) * smooth((T - 360) / 220)) * by; seen.lit += lit;
    seen.hot += std::pow(clamp((T + (1 - xb) * 1400 - 450) / 2150), 0.6) * lit; seen.in += std::sqrt(clamp(v[4], 0, 1.6)) * by; seen.out += std::sqrt(clamp(v[5], 0, 1.6)) * by;
}
inline double wrap(double x) { return std::fmod(std::fmod(x, 720) + 720, 720); }
// Once for every picture. In slow motion, when it is in step with the simulation, the gas is each cylinder's own, which comes some thirty times a second, and in between it glides.
// Only how much has burned never glides down: a new charge has not burned at all, and halfway there it would light up for a moment.
inline void readGas(Body& m, const Pose& st, double dt) {
    const float* s = st.gas; const double cyc = m.s.cycle(), off = s ? std::fmod(std::fmod(s[snap::crank] - st.deg, cyc) + cyc * 1.5, cyc) - cyc / 2 : 0; m.whole = std::min(720.0, std::fabs(m.went) * 720 / cyc); m.awake = s ? clamp(s[snap::rpm] / 150) * (1 - 0.6 * st.explode) : 0;
    m.own = s && m.whole < 10 && std::fabs(off) < 15; if (!m.own) return;
    const double k = 1 - std::exp(-dt * 40); for (size_t i = 0; i < m.gas.size(); ++i) for (int j = 0; j < GASES; ++j) { const float v = s[snap::gas + i * 7 + j]; float& now = m.gas[i].now[j]; if (j == BURNED && v < now) now = v; else now += static_cast<float>((v - now) * k); }
}
// The gas of cylinder i at a, 0 to 720 degrees after the top where it fires: its own, or at speed what the last few had that passed this place, on average over the way it came (swept). now: as it is at a.
inline Sight ask(const Body& m, const float* s, int i, Gas6& now, double a, double swept) {
    Sight seen; const double haze = 0.14 * (1 - smooth((swept - 6) / 14));
    if (m.own) lookAt(seen, m.gas[i].now, 1, haze);
    else for (int n = std::max(1, static_cast<int>(std::ceil(swept / 8))), j = 0; j < n; ++j) {
        const double f = wrap(a - swept * (j + 0.5) / n) / 720 * PLACES; const int c = static_cast<int>(f), p = c % PLACES; const float *o = s + snap::notes + p * GASES, *l = s + snap::notes + (p + 1) % PLACES * GASES; Gas6 raw; for (int q = 0; q < GASES; ++q) raw[q] = q == BURNED && l[q] < o[q] ? l[q] : static_cast<float>(mix(o[q], l[q], f - c)); if (!j) now = raw; lookAt(seen, raw, 1.0 / n, haze);
    }
    if (seen.lit > 0) seen.hot /= seen.lit;
    return seen;
}
// In a calm picture nothing flickers at speed: every picture shows all of the cycle.
inline double span(const Body& m, const Pose& st, double by) { return st.calm && m.whole > 25 ? 720 : std::min(m.whole, by); }

// What a fire of heat t (0 to 1) looks like, as in the shader: four colors, and between which heats each of them takes over.
using Glow = std::array<float, 3>; using Lamp = std::array<float, 12>;
inline Glow flame(double t) {
    static constexpr double FLAME[4][5] = {{0.34, 0.07, 0.03, 0, 0.30}, {0.86, 0.30, 0.11, 0.24, 0.54}, {1, 0.62, 0.24, 0.50, 0.80}, {1, 0.90, 0.64, 0.76, 1}};
    Glow c{}; for (const auto& f : FLAME) { const double k = smooth((t - f[3]) / (f[4] - f[3])); for (int j = 0; j < 3; ++j) c[j] = static_cast<float>(mix(c[j], f[j], k)); } return c;
}

// ---- motion ----------------------------------------------------------------------------------------------------------------
// Sets what is the same in every kind of engine, and returns how it looks. i: which cylinder, turn: how many degrees the crank is past the top where it fires, by: what makes those 720 to a cycle,
// H: how deep the space is, far: how far it reaches from the plug.
inline Sight setGas(const Body& m, const Pose& st, Body::Charge& q, int i, double turn, double by, double H, double far) {
    const float* s = st.gas; const double awake = m.awake; if (awake < 0.01) { q.space->hide = true; for (Item* p : q.lit) p->g.fill(0); if (q.under) q.under->g.fill(0); for (Item* p : q.ports) if (p) p->hide = true; if (q.pocket) q.pocket->hide = true; return {}; }
    const Look& e = m.s; const bool two = e.cycle() == 360; auto& g = q.space->g; const double a = q.a = wrap(turn * by), swept = q.swept = span(m, st, m.swept * by); const Sight seen = ask(m, s, i, q.now, a, swept);
    const bool piston = e.kind != Kind::Rotary; const double open = piston ? m.opens : std::min(e.ivo, 352.0), evo = two ? e.evo * 2 : e.evo, start = q.start = s[snap::spark] * (two ? 2 : 1), ph = a > 400 ? a - 720 : a, late = std::max(0.0, a - 540), old = a >= open ? a : a + 720, sharp = 1 - smooth((swept - 8) / 45), leaving = a < open + 60 ? smooth((a - evo) / 60) : 0; const bool slow = swept < 25;
    const double T = q.now[1], fresh = q.now[2], xb = q.now[3], y = clamp(xb * (T + (1 - xb) * 1400) / T), fire = e.kind == Kind::Rotary ? seen.lit * std::pow(seen.hot, 3) * awake * m.gain : q.fire;
    // the air: how blue, unless fire outshines it (in a rotary only the chamber's own, because each part of the cycle has its place), how far it has come from its valve, how far it has streamed, how far it has rolled over
    put(q.space, 0, {seen.cold * 0.95 * awake / (1 + 25 * fire * fire), a >= open && a < 600 && slow ? far * 1.25 * std::sqrt(clamp(fresh * std::min(1.0, 345 / T))) + 3 * smooth(late / 50) : 9, piston ? flown(m.flow.into, old) : 0.011 * (old - open), piston ? flown(m.flow.roll, old) : 0});
    // the fire: how bright, how hot, how far it has turned, and its thin blue front (or a diesel's jets); how far that front has come from the plug, and the bright part behind it; what is on its way out, and how far
    put(q.space, 4, {seen.lit * awake, seen.hot, piston ? flown(m.flow.roll, ph + 720) : 0.4 * (1.9 * (1 - std::exp(-std::max(0.0, ph - start) / 70)) + std::max(0.0, ph + 40) * 0.006), e.diesel ? -7 : xb > 0 && xb < 0.999 ? (1 - smooth((xb - 0.3) / 0.5)) * awake * sharp : 0});
    put(q.space, 8, {far * std::pow(y, 0.42), slow ? far * std::pow(clamp((y - 0.20) / 0.80), 0.55) + 2.2 * smooth((xb - (e.diesel ? 0.55 : 0.8)) / 0.2) : 9, leaving, piston ? flown(m.flow.out, a) : 0.013 * std::max(0.0, a - evo)});
    const auto age = [&](double k) { return q.seed + std::fmod(std::fmod(std::floor((turn * by - k) / 720), 6) + 6, 6) * 1.7; }; put(q.space, 23, {age(piston ? 420 : open)}); if (piston) put(q.space, 28, {age(open), m.swirls ? 1.0 : 0.0, a >= open ? smooth((m.shuts - a) / 50) : 0});
    put(q.space, 25, {m.whole < 3 ? 14.0 : swept < 15 ? 6.0 : swept < 40 ? 3.0 : 2.0, sharp, H}); q.space->hide = g[0] < 0.004 && g[4] * seen.hot < 0.004 && g[7] < 0.004;
    return seen;
}
// The spark: a thousandth of a second or two in slow motion, from when the simulation has it, even if the picture is a few degrees behind; and at speed in the moment it falls into. The three chambers of a rotor share their plugs. Says how bright this one's is.
inline double spark(const Body& m, const Pose& st, Body::Charge& q, int i, double by, double deg, bool more = false) {
    if (!q.sparks[0]) return 0;
    double f = 0; if (m.awake > 0.01) { const double ms = st.gas[snap::gas + i * 7 + 6], since = wrap(q.a - q.start), late = since > 705 ? 0 : since; f = m.whole < 10 ? (ms >= 0 && ms < 2 && late < 24 ? 1 - 0.6 * std::max(ms / 2, late / 24) : 0) : since < q.swept ? 0.8 * std::min(1.0, m.swept * by / q.swept) : 0; f *= m.awake; }
    for (Item* it : q.sparks) if (it && !(more && !(f > it->g[0]))) { put(it, 0, {f}); put(it, 23, {m.whole < 10 ? std::fmod(deg * 0.7, 97) : std::floor(q.space->g[23] * 7)}); it->hide = f < 0.01; }
    return f;
}
// Behind the valve it runs on down the header: each bit is pushed along by what follows it, and cools on the way. How far a bit has come is told by how much has left since.
// Lights a pipe, length meters long, at eight places (wave) by how hot the gas there looks. a: where its cylinder is in its cycle, swept: how far it came since the last picture. The three chambers of a rotor (share) push into one pipe.
inline void runDown(const Body& m, const float* s, double length, double a, double swept, int share, Wave& wave) {
    const Look& e = m.s; const double full = e.liters * share / (static_cast<double>(e.cyl.size()) * 1000) / (PI / 4 * e.headerDia * e.headerDia * length) / 294, ms = e.cycle() / PLACES / std::max(1.0, s[snap::rpm] * 0.006); const int n = static_cast<int>(clamp(std::ceil(swept / 24), 1, 8)); Wave puff{};      // full: how much of the pipe a cylinder full of outside air takes up, for each degree K
    for (int j = 0; j < n; ++j) {
        const double f = wrap(a - swept * (j + 0.5) / n) / 720 * PLACES; const int c = static_cast<int>(f); int p = c % PLACES, k = 0; double part = f - c, come = 0, cool = 1;
        for (int q = 0; q < 2 * PLACES && k < 8; ++q) {
            double out = 0, on = 0, warm = 0; for (int u = 0; u < share; ++u) { const float* o = s + snap::notes + (p + u * PLACES / share) % PLACES * GASES; const double v = o[5]; out += v; if (v > 0) { on += v; warm += v * (o[1] - 420); } }
            const double T = 420 + (on > 0 ? warm / on * cool : 0); come += out * part * 8 / 180 * T * full; for (; k < 8 && come > (k + 0.5) / 8; ++k) puff[k] += static_cast<float>(1.25 * std::pow(clamp((T - 450) / 2150), 0.6) / n);
            cool *= std::exp(-ms * part / 50); part = 1; p = (p + PLACES - 1) % PLACES;
        }
    }
    for (int k = 0; k < 8; ++k) wave[k] = std::max(wave[k], puff[k]);
}
// The light of all of the picture. How brightly cylinder h burns, or the brightest of the chambers of rotor h, turn degrees past the top where it fires; and its header, wave, lit by what has left.
inline double shineGas(const Body& m, const Pose& st, int h, int share, double turn, Wave& wave) {
    if (m.awake < 0.01) return 0;
    const double by = share > 1 ? 2.0 / 3 : 720 / m.s.cycle(), swept = span(m, st, 720); double bright = 0; Gas6 here;
    for (int k = 0; k < share; ++k) { const Sight seen = ask(m, st.gas, h * share + k, here, wrap((turn - k * 360) * by), swept); bright = std::max(bright, seen.lit * std::pow(seen.hot, 3) * m.awake); }
    runDown(m, st.gas, m.s.cyl[h * share].header, wrap(turn * by), swept, share, wave); return bright;
}
// The light of a space on the parts around it (l), from at, half as strong a reach away; and on what its fire burns against (u). There the fire itself shows, so that part gets
// less of its light, and daylight hardly gets there at all. The shader reads: color, how fast it fades, from where, how much of a flash it is, how much daylight is lost.
inline double shineOn(const Body::Charge& q, double s, Lamp& l, Lamp& u, V3 at, double reach) {
    const auto& g = q.space->g; const double b = std::max(0.0f, g[7]) * std::min(1.0f, g[8]) * 0.8, f = std::min(1.0f, g[4]) * std::min(1.0f, g[9]) * g[5]; const Glow c = flame(g[5]); const double light[3] = {0.75 * s + 0.16 * b + c[0] * f, 0.62 * s + 0.44 * b + c[1] * f, 1.10 * s + b + c[2] * f}; const auto fade = static_cast<float>(1 / (reach * reach));
    l = {}; for (int k = 0; k < 3; ++k) { l[k] = static_cast<float>(light[k]); l[4 + k] = static_cast<float>(at[k]); } l[7] = static_cast<float>(std::min(1.0, (s + b) * 0.12 + g[4] * std::pow(g[5], 4) * 0.6));
    u = l; for (int k = 0; k < 3; ++k) u[k] -= static_cast<float>(c[k] * f * 0.8); u[3] = fade; l[3] = std::max({l[0], l[1], l[2]}) > 0.004f ? fade : 0; u[8] = static_cast<float>(std::min(0.88, f * 1.4 + g[0] * 0.6)); return s + f;
}
// The piston of cylinder c stands at crown, and the crank at deg.
inline void moveGas(Body& m, const Pose& st, const Body::Place& c, double crown, double deg) {
    Body::Charge& q = m.gas[c.i]; Item* it = q.space; const double r = m.gasR, tall = m.D + m.B * ROOF - crown, H = tall / r, by = 720 / m.s.cycle(); it->home = frame(c.o + c.u * crown, m.A * r, c.u * tall, c.ex * r);
    const Sight seen = setGas(m, st, q, c.i, deg - c.fire, by, H, std::hypot(1.1, H) + std::hypot(it->g[20], it->g[22])); const auto& g = it->g;
    if (m.awake > 0.01) for (int n : {0, 1}) if (Item* p = q.ports[n]) { const bool e = q.leads[n]; const double f = (e ? seen.out * seen.lit * 1.3 : seen.in * 0.95) * m.awake; put(p, e ? 4 : 0, {f}); put(p, 5, {seen.hot}); put(p, 2, {e ? -g[11] * 2 : g[2] * 2}); p->g[23] = g[23]; p->g[26] = g[26]; p->hide = f * (e ? seen.hot : 1) < 0.004; }
    if (Item* p = q.pocket) { std::copy(g.begin(), g.begin() + 12, p->g.begin()); p->g[8] *= 1.2f; p->g[9] *= 1.2f; p->g[1] = 9; p->g[23] = g[23]; p->g[25] = g[25]; p->g[26] = g[26]; p->g[27] = 0.3f; std::copy(g.begin() + 28, g.begin() + 31, p->g.begin() + 28); p->hide = it->hide; }
    const double s = spark(m, st, q, c.i, by, deg); if (m.awake > 0.01) { Lamp l, u; shineOn(q, s, l, u, mad(c.o, c.u, m.D + m.B * ROOF - std::min(tall * 0.5, m.B * 0.3)), 0.4 * m.B); for (Item* p : q.lit) std::copy(l.begin(), l.end(), p->g.begin()); std::copy(u.begin(), u.end(), q.under->g.begin()); }
}
// The chambers of rotor r, whose middle is at mid, its face for the first chamber looking along at, and the crank at deg. phase: where that chamber fires.
inline void moveChambers(Body& m, const Pose& st, int r, Item* rotor, double phase, V3 mid, double at, double size, double wide, double deg) {
    double best = 0; rotor->g.fill(0);
    for (int k = 0; k < 3; ++k) {
        const int i = r * 3 + k; Body::Charge& q = m.gas[i]; auto& g = q.space->g; const double turn = deg - phase - k * 360, b = at + k * 120 * RAD; setGas(m, st, q, i, turn, 2.0 / 3, wide / size, 1.1);
        g[0] *= 1.8f; g[4] *= 1.8f; put(q.space, 28, {mid.y / size, mid.z / size, std::cos(b), std::sin(b)}); const double s = spark(m, st, q, i, 2.0 / 3, deg, k > 0);
        if (m.awake > 0.01) { Lamp l, u; const double f = shineOn(q, s, l, u, mid + V3{0, std::cos(b), std::sin(b)} * (size * 0.62), 0.5 * size); if (f > best) { best = f; std::copy(u.begin(), u.end(), rotor->g.begin()); } }        // the rotor is lit by the brightest of its three
    }
}

}  // namespace draw
