// SPDX-License-Identifier: MIT
// A turbo and a supercharger, built part by part as they are, in millimeters. pipes.hpp and model.hpp put them on an engine at the size they have there.
// This is web/public/js/boosters.js in C++.
#pragma once
#include "parts.hpp"

namespace draw {

constexpr V3 BRIGHT{0.72, 0.74, 0.73};
using Points = std::vector<V3>; using Outline = std::vector<P2>;
inline Geo& turned(Geo& g, const Outline& prof, int seg) { return g.put(Geo().lathe(prof, seg), frame({}, Y, X, Z)); }                // on a lathe about x: {radius, place}
// A disc or a pipe along d from p: {radius, how far}.
inline Geo& stud(Geo& g, V3 p, V3 d, const Outline& prof, int seg = 14) { const V3 x = norm(cross(std::fabs(d.y) > 0.9 ? X : Y, d)); return g.put(Geo().lathe(prof, seg), frame(p, x, d, cross(x, d))); }
// n points, evenly spread along a way with round corners.
inline Points spread(const Points& points, double bend, int n = 24) { const Way w(points, bend); Points o; for (int j = 0; j < n; ++j) o.push_back(w.at(w.length() * j / (n - 1)).p); return o; }

// ---- wheels: the nose along y, the back of the disc at 0. They turn from x to z. ------------------------------------------------------------
// A blade between two curves, along the hub and along the tips, t => {radius, height}, from 0 where the gas comes in to 1 where it leaves. turn: how far round
// the axle it has come there. Two faces and the edge round them; the normals are the surface's own, so that few triangles look like one bent sheet.
using Line = std::function<P2(double)>;
inline void blade(Geo& g, const Line& hub, const Line& tip, const std::function<double(double)>& turn, double at, double thick, int M, double from = 0) {
    const int K = 2; Points P, N; const auto id = [](int i, int j) { return i * (K + 1) + j; }; const auto spot = [&](double t, double s) { const P2 a = hub(t), b = tip(t); const double r = mix(a.x, b.x, s), f = at + turn(t); return V3{r * std::cos(f), mix(a.y, b.y, s), r * std::sin(f)}; };
    for (int i = 0; i <= M; ++i) for (int j = 0; j <= K; ++j) { const double t = mix(from, 1, static_cast<double>(i) / M), s = static_cast<double>(j) / K; P.push_back(spot(t, s)); N.push_back(norm(cross(spot(std::min(1.0, t + 1e-3), s) - spot(std::max(0.0, t - 1e-3), s), spot(t, 1) - spot(t, 0)))); }
    const auto p = [&](int i, int j, double q) { return mad(P[id(i, j)], N[id(i, j)], q * thick * (1 - 0.45 * j / K) * (i % M ? 0.5 : 0.225)); };
    for (int q : {1, -1}) { const uint32_t b = g.count(); for (int i = 0; i <= M; ++i) for (int j = 0; j <= K; ++j) g.vert(p(i, j, q), N[id(i, j)] * q); for (int i = 0; i < M; ++i) for (int j = 0; j < K; ++j) { const uint32_t a = b + id(i, j), c = b + id(i + 1, j); g.tri(a, a + 1, c); g.tri(c, a + 1, c + 1); } }
    std::vector<std::pair<int, int>> rim; for (int j = 0; j < K; ++j) rim.push_back({0, j}); for (int i = 0; i < M; ++i) rim.push_back({i, K}); for (int j = K; j > 0; --j) rim.push_back({M, j}); for (int i = M; i > 0; --i) rim.push_back({i, 0});
    for (size_t k = 0; k < rim.size(); ++k) { const auto [i, j] = rim[k]; const auto [e, f] = rim[(k + 1) % rim.size()]; const V3 v[] = {p(i, j, 1), p(i, j, -1), p(e, f, 1), p(e, f, -1)}, n = norm(cross(v[2] - v[0], v[1] - v[0])); const uint32_t q = g.count(); for (V3 c : v) g.vert(c, n); g.tri(q, q + 1, q + 2); g.tri(q + 2, q + 1, q + 3); }
}
// From along the axle to straight out: a quarter of an ellipse, squarer the larger p is.
inline Line quarter(double r0, double y0, double r1, double y1, double p) { return [=](double t) { const double a = t * PI / 2; return P2{r1 - (r1 - r0) * std::pow(std::max(0.0, std::cos(a)), 2 / p), y0 + (y1 - y0) * std::pow(std::sin(a), 2 / p)}; }; }
// The compressor's: 51 mm across, six blades and six short ones. They meet the air 60 degrees against the turn and let go of it swept back by 38.
inline Geo coldWheel() {
    Geo g; const Line hub = quarter(6.2, 19.5, 25.5, 1.3, 2), tip = quarter(19.2, 18.5, 25.5, 5.6, 2.3); const auto turn = [](double t) { return 0.55 * (std::pow(1 - t, 4) - 1) - 0.4 * t * t; }; Outline o; for (int j = 0; j < 10; ++j) o.push_back(hub(j / 9.0)); o.insert(o.end(), {{25.5, 0}, {25.5, 0}, {0, 0}});
    g.lathe({{0, 27}, {4, 26}, {4.6, 20.5}, {6.2, 19.5}}, 6).lathe(o, 36); for (int j = 0; j < 12; ++j) blade(g, hub, tip, turn, j * TURN / 12, 1.1, j % 2 ? 7 : 9, j % 2 ? 0.32 : 0); return g;
}
// The turbine's: 45 mm, eleven thick blades, straight where the gas comes in at the rim and bent back where it leaves. The disc is cut away between them.
inline Geo hotWheel() {
    Geo g; const Line hub = quarter(6.5, 20, 21.8, 1.6, 2.1), tip = quarter(19.6, 19, 22.5, 8.4, 2.4); Outline o{{0, 0}, {15.7, 0}}; for (int j = 7; j >= 0; --j) o.push_back(hub(j / 9.0)); o.push_back({5.2, 21.5});
    g.lathe(o, 33).lathe({{5.2, 21.5}, {5.2, 25}, {5.2, 25}, {0, 25}}, 6);
    for (int j = 0; j < 11; ++j) blade(g, [&](double t) { return hub(1 - t); }, [&](double t) { return tip(1 - t); }, [](double t) { return -0.78 * std::pow(t, 2.6); }, j * TURN / 11, 1.9, 8);
    return g;
}

// ---- turbo: x along its shaft toward the exhaust, from the middle of the turbine's scroll, y to where the exhaust comes from, z away from the engine. -----------------
// It turns from z to y, and all of it is the same for the other side of an engine, only mirrored. After BorgWarner's K03, with a wheel of 51 mm.
inline V3 about(double a, double r, double x) { return {x, std::sin(a) * r, std::cos(a) * r}; }
struct Scroll { Points pts; V3 out, d; };
// A scroll about x: its section grows with the way round it, and lies against the circle r0 all along. Its neck stands at the angle a0; s: 1 or -1, which way it winds.
inline Scroll snail(Geo& g, double x, double a0, double s, double r0, double big, double neck, double wide) {
    Scroll o; std::vector<double> rad; const int n = 33; for (int j = 0; j <= 30; ++j) { const double a = mix(0.42, TURN, j / 30.0), q = big * std::sqrt(a / TURN); o.pts.push_back(about(a0 + s * a, r0 + q * 0.94, x)); rad.push_back(q); }
    o.d = about(a0 + s * TURN / 4, 1, 0); for (int f = 1; f < 4; ++f) { o.pts.push_back(mad(o.pts[30], o.d, neck * f / 3)); rad.push_back(mix(big, wide, f / 3.0)); }
    g.tube(o.pts, [&](double t) { const int i = std::min(n - 1, static_cast<int>(t * n)); return mix(rad[i], rad[i + 1], t * n - i); }, 16, 60);
    stud(g, mad(o.pts[n], o.d, -5), o.d, {{wide, 0}, {wide + 4, 0}, {wide + 4, 0}, {wide + 4, 5}, {wide + 4, 5}, {0, 5}}, 18); o.out = o.pts[n]; return o;
}
inline void swirl(Points& o, double a, double r0, double r1, double x0, double x1) { for (int j = 0; j < 5; ++j) o.push_back(about(a + j * 0.5, mix(r0, r1, j / 4.0), mix(x0, x1, j / 4.0))); }
// The compressor's half: its cover with the scroll, whose neck stands at a0, and the plate behind the wheel. way: how the air goes, from in front of its mouth.
struct ColdSide { Geo g, plate; V3 out, d; Points way; };
inline ColdSide coldSide(double a0) {
    ColdSide o; const Scroll s = snail(o.g, -60, a0, 1, 35, 15.5, 34, 17.5); o.out = s.out; o.d = s.d;
    turned(o.g, {{49, -49.2}, {51, -49.2}, {51, -49.2}, {51, -54}, {51, -54}, {40, -55}}, 36); turned(o.g, {{36, -55.6}, {27, -55.6}, {21.5, -58}, {19.9, -64}, {19.9, -70}, {22, -96}, {22, -96}, {25.5, -96}, {25.5, -96}, {27, -94}, {25.5, -91}, {24.5, -78}, {27, -73}, {36, -70}}, 32);
    o.way = {{-125, 0, 0}, {-90, 0, 0}}; swirl(o.way, a0 - 2, 10, 30, -72, -52); o.way.insert(o.way.end(), s.pts.begin(), s.pts.end()); turned(o.plate, {{7, -45.5}, {46, -45.5}, {46, -45.5}, {46, -49}, {46, -49}, {27, -49}, {7, -48.4}}, 32); return o;
}
// All of it. a0: where the compressor's neck stands, can and valve: where the wastegate's can and the diverter valve do, as angles from z to y.
// parts: name, shape, color, how rough, and where it goes when the turbo is taken apart.
struct Turbo { struct Piece { const char* name; Geo g; V3 color; double rough; V3 apart; }; std::vector<Piece> parts; ColdSide cold; V3 inlet, puff, dv; Points gas, loop; };
inline Turbo makeTurbo(double a0, double can, double valve) {
    Turbo o; o.cold = coldSide(a0); Geo hot, core, act, gate, div, pop, shaft; const V3 ad = about(can, 1, 0), dv = about(valve, 1, 0); const auto at = [](double x, V3 d, double r) { return V3{x, d.y * r, d.z * r}; }; const V3 ap = at(-62, ad, 74), rod = at(20, ad, 50), dp = at(-68, dv, 46);
    const Scroll s = snail(hot, 0, PI, -1, 25, 15.5, 24, 16.7); turned(hot, {{24, -9}, {40, -9}, {40, -9}, {40, -5}, {40, -5}, {31, -4}, {31, -4}, {31, 8}, {27, 16}, {26, 27}, {35, 28}, {35, 28}, {35, 34}, {35, 34}, {24, 34}, {24, 34}, {20.4, 16}, {20.4, 9.5}, {23.4, 4.5}, {27, 4.5}}, 32);
    turned(core, {{7.5, -10}, {32, -10}, {32, -10}, {32, -14}, {32, -14}, {23, -15}, {21, -19}, {21, -31}, {25, -38}, {36, -40}, {36, -40}, {36, -45}, {36, -45}, {7.5, -45}}, 32);
    for (const P2 q : {P2{0.4, 7}, P2{-PI / 2, 8.5}, P2{-0.5, 6.5}}) { const double r = q.y; stud(core, {-26, 0, 0}, about(q.x, 1, 0), {{0, 0}, {r, 0}, {r, 27}, {r, 27}, {r + 2.5, 27}, {r + 2.5, 27}, {r + 2.5, 31}, {r + 2.5, 31}, {0, 31}}, 12); }      // oil in at the side and out below, and water
    stud(act, ap, X, {{0, -18}, {13, -18}, {18, -14}, {18, -3}, {20.5, -2}, {20.5, 1.5}, {18, 3}, {15, 9}, {5, 12}, {5, 18}, {0, 18}}, 24).pipe({mad(ap, X, 16), mad(ap, X, 40), rod}, 2.6, 12, 8);
    stud(gate, at(20, ad, 29), ad, {{0, 0}, {3.6, 0}, {3.6, 0}, {3.6, 16}, {3.6, 16}, {0, 16}}, 10).pipe({at(20, ad, 44), at(20, ad, 49)}, 3.2, 5, 8);
    stud(div, dp, X * -1, {{0, 0}, {17, 0}, {17, 0}, {17, 5}, {17, 5}, {13.5, 6}, {13.5, 30}, {11, 33}, {11, 33}, {0, 33}}, 20); stud(div, mad(dp, X, -20), dv, {{6, 10}, {6, 21}, {8, 21}, {8, 21}, {8, 23}, {8, 23}, {5, 23}, {5, 23}, {5, 14}, {0, 14}});
    turned(shaft, {{0, -52}, {3, -52}, {3, -46}, {5.5, -46}, {5.5, -9}, {7, -9}, {7, -4.5}, {0, -4.5}}, 14);
    stud(pop, dp, X * -1, {{0, 7}, {3, 7}, {3, 7}, {3, 13}, {3, 13}, {0, 13}}); stud(pop, dp, X * -1, {{0, 2.5}, {12.4, 2.5}, {12.4, 2.5}, {12.4, 7.5}, {12.4, 7.5}, {0, 7.5}}, 20);      // what lifts off its seat in there when the valve opens
    o.parts = {{"turbine", hot, RUST, 0.7, {58, 0, 0}}, {"shaft", shaft, STEEL, 0.4, {}}, {"core", core, RUST, 0.7, {}}, {"backplate", o.cold.plate, ALLOY, 0.3, {-22, 0, 0}}, {"compressor", o.cold.g, ALLOY, 0.3, {-114, 0, 0}}, {"actuator", act, STEEL, 0.4, at(-40, ad, 45)}, {"gate", gate, STEEL, 0.4, {58, 0, 0}}, {"diverter", div, DARK, 0.6, {-132, 0, 0}}, {"poppet", pop, BRASS, 0.3, {-132, 0, 0}}};
    o.inlet = s.out; o.puff = at(-88, dv, 72); o.dv = dv; o.loop = {at(-88, dv, 66), at(-88, dv, 96), at(-124, dv, 92), at(-138, dv, 34), {-128, 0, 0}, {-84, 0, 0}}; o.gas.assign(s.pts.rbegin(), s.pts.rend()); swirl(o.gas, PI, 22, 12, 0, 16); o.gas.push_back({34, 0, 0}); o.gas.push_back({60, 0, 0}); return o;
}

// ---- rotors that mesh -------------------------------------------------------------------------------------------------------------------
// The outlines of a pair whose axles are c apart: n lobes and m. Each lobe ends in a part of a circle, and cuts its hollow into the rotor it rolls on. A screw's
// first rotor has all the lobes and the other all the hollows; the two of a Roots blower are the same and have both. R: how far the lobes reach.
struct RotorPair { double a, b, R; Outline lines[2]; };
inline RotorPair makeRotors(double c, double n, double m, bool screw) {
    RotorPair o; const double a = c * n / (n + m), b = c - a, half = PI / n * (screw ? 0.9 : 0.5), R = a * (1 + 1.93 * std::sin(half / 2)), e = (R * R - a * a) / (2 * (R - a * std::cos(half))), end = std::atan2(a * std::sin(half), a * std::cos(half) - e); const int S = 6; Outline lobe, hollow;
    for (int j = 0; j <= S; ++j) {                                                // where the line from a point to the middle of its circle meets the pitch circle, the two rotors touch there
        const double f = end * j / S, x = std::cos(f), y = std::sin(f), h = e * x, w = std::sqrt(std::max(0.0, h * h - e * e + a * a)), s = f > PI / 2 && std::fabs(w + h + R - e) < std::fabs(w - h - R + e) ? -h - w : w - h, t = std::atan2(y * s, e + x * s), px = e + x * (R - e), py = y * (R - e);
        const double u = c - px * std::cos(t) - py * std::sin(t), v = py * std::cos(t) - px * std::sin(t), k = t * a / b; lobe.push_back({px, py}); hollow.push_back({u * std::cos(k) - v * std::sin(k), u * std::sin(k) + v * std::cos(k)});
    }
    const auto all = [&](const std::vector<const Outline*>& list, int k) {
        Outline out; for (int j = 0; j < k; ++j) for (size_t q = 0; q < list.size(); ++q) {
            const Outline& l = *list[q]; const double t = (j + q / 2.0) * TURN / k, C = std::cos(t), D = std::sin(t); const auto put = [&](double x, double z) { const double r = 1 - 0.25 / std::hypot(x, z); out.push_back({(x * C - z * D) * r, (x * D + z * C) * r}); };
            for (int i = S; i > -S; --i) { const P2 p = l[std::abs(i)]; put(p.x, i > 0 ? -p.y : p.y); } if (screw) put(l[S].x, l[S].y);
        } return out; };
    o.a = a; o.b = b; o.R = R; const int N = static_cast<int>(n), M = static_cast<int>(m); if (screw) { o.lines[0] = all({&lobe}, N); o.lines[1] = all({&hollow}, M); } else { o.lines[0] = all({&lobe, &hollow}, N); o.lines[1] = all({&lobe, &hollow}, M); } return o;
}
// An outline pushed along z that turns by twist on its way.
inline Geo twisted(const Outline& pts, double l, double twist, int slices) {
    Geo g; const int n = static_cast<int>(pts.size()); Points m; for (int k = 0; k < n; ++k) { const P2 a = pts[(k + n - 1) % n], b = pts[(k + 1) % n]; m.push_back(norm({b.y - a.y, a.x - b.x, 0})); }
    const auto at = [&](int j, double x, double y, double z) { const double t = twist * (static_cast<double>(j) / slices - 0.5), c = std::cos(t), s = std::sin(t); return V3{x * c - y * s, x * s + y * c, z}; };
    for (int j = 0; j <= slices; ++j) for (int k = 0; k <= n; ++k) { const P2 p = pts[k % n]; const V3 q = m[k % n]; g.vert(at(j, p.x, p.y, l * (static_cast<double>(j) / slices - 0.5)), norm(at(j, q.x, q.y, twist / l * (p.y * q.x - p.x * q.y)))); }
    for (int j = 0; j < slices; ++j) for (int k = 0; k < n; ++k) { const uint32_t q = j * (n + 1) + k; g.tri(q, q + 1, q + n + 1); g.tri(q + n + 1, q + 1, q + n + 2); }
    for (int e : {0, 1}) { const double z = l * (e - 0.5); const V3 d{0, 0, e * 2.0 - 1}; const uint32_t q = g.vert({0, 0, z}, d); for (P2 p : pts) g.vert(at(e * slices, p.x, p.y, z), d); for (int k = 0; k < n; ++k) g.tri(q, q + 1 + k, q + 1 + (k + 1) % n); }
    return g;
}

// ---- supercharger: z along its rotors, the pulley at -z, the driven rotor's axle at +x, the air leaves at +y. After Eaton's M45. -----------------------------------------
// D, L: how wide and how long the rotors are. n and m: the lobes of the driven one and of the other; a screw's differ. snout: how long.
// top: it breathes through its top and not at the end. over: the side the bypass is on.
struct BlowerSize { double D = 0, L = 0; int n = 0, m = 0; double twist = 0, pulley = 0; bool top = false; double over = 1; };
struct Supercharger { struct Piece { const char* name; Geo g; V3 color; double rough; V3 apart; bool turns = false; double x = 0, rate = 0; }; std::vector<Piece> parts; double xa, y1, pulley, plane, mouth; V3 outlet; double r, c; Points loop; V3 flap, flapApart; };       // loop: the way through the bypass, flap: where its valve sits
inline Supercharger makeSupercharger(const BlowerSize& q, double snout) {
    const double D = q.D, L = q.L, pulley = q.pulley, over = q.over; const int n = q.n, m = q.m; const bool top = q.top, screw = n != m; const double c = D / 2 / makeRotors(1, m, n, screw).R; const RotorPair pair = makeRotors(c, m, n, screw); const Outline &other = pair.lines[0], &driven = pair.lines[1];
    const double xa = c / 2, r[] = {screw ? pair.b : pair.R, pair.R}, h = L / 2, tail = -h - 28 - snout, gone = -L - 16, tau = q.twist * PI / 180; Supercharger o; auto& parts = o.parts;
    const auto about = [](Geo& g, double x, const Outline& prof, int seg = 24) -> Geo& { return g.put(Geo().lathe(prof, seg), frame({x, 0, 0}, X, Z, {0, -1, 0})); };
    const auto ring = [&](double e) { Outline p; for (int j = 0; j < 34; ++j) { const int k = j < 17 ? 0 : 1; const double t = (j - k - 8) / 16.0 * PI; p.push_back({(k ? -xa : xa) + std::cos(t) * (r[k] + e), std::sin(t) * (r[k] + e)}); } return p; }; const auto slab = [&](Geo& g, double e, double z0, double z1) -> Geo& { return g.extrude(ring(e), z0, z1); };
    // the rotors: a hollow of each looks at a lobe of the other
    const auto roll = [](Outline pts, double t) { for (P2& p : pts) p = {p.x * std::cos(t) - p.y * std::sin(t), p.x * std::sin(t) + p.y * std::cos(t)}; return pts; }; const Outline bar{{0, h}, {8, h}, {8, h + 12}, {8, h + 12}, {0, h + 12}}; const double other_ = -static_cast<double>(n) / m;
    Geo g0 = twisted(roll(driven, PI), L, tau, 12), g1 = twisted(screw ? other : roll(other, PI / m), L, tau * other_, 12); parts.push_back({"lobe", about(g0, 0, bar, 14), BRIGHT, 0.2, {12, 0, gone}, true, xa, 1}); parts.push_back({"lobe", about(g1, 0, bar, 14), BRIGHT, 0.2, {-12, 0, gone}, true, -xa, other_});
    // the case with its ribs, and the outlet: a triangle that is wide at the pulley's end and follows the twist to a point
    Geo box; box.band(ring(5), ring(0.7), -h - 1, h + 1); const double y1 = std::max(r[0], r[1]) + 14; const auto tri = [&](double e) { return Outline{{-L / 4 - e, h - 4 + e}, {-4 - e * 0.6, 16 - h - e}, {4 + e * 0.6, 16 - h - e}, {L / 4 + e, h - 4 + e}}; }; for (int j = 0; j < 5; ++j) box.band(ring(9), ring(4.5), (j / 2.0 - 1) * h - 2, (j / 2.0 - 1) * h + 2);
    parts.push_back({"blower", box.put(Geo().band(tri(8), tri(0), y1 - 20, y1), frame({}, X, Z * -1, Y)), ALLOY, 0.35, {}});
    // two gears keep the rotors apart. Their cover carries the snout with the belt's pulley, and a plate or the elbow for the air shuts the other end
    const auto cog = [&](int z, double p, double turn) { Outline l; const double s = 2 * p / z; for (int j = 0; j < z; ++j) for (const P2 e : {P2{-0.32, -1.15}, P2{-0.14, 0.92}, P2{0.14, 0.92}, P2{0.32, -1.15}}) { const double t = (j + e.x + turn) * TURN / z; l.push_back({std::cos(t) * (p + e.y * s), std::sin(t) * (p + e.y * s)}); } Geo g; g.extrude(l, -h - 20, -h - 8); return about(g, 0, {{0, -h - 24}, {11, -h - 24}, {11, -h - 24}, {11, -h}, {11, -h}, {0, -h}}, 16); }; const int z1 = screw ? 40 : 32; const double q1 = c * n / (n + m);
    parts.push_back({"gear", cog(z1, q1, 0), BRASS, 0.3, {0, 0, gone - 40}, true, xa, 1}); parts.push_back({"gear", cog(z1 * m / n, c - q1, 0.5), STEEL, 0.3, {0, 0, gone - 40}, true, -xa, other_});
    Geo cap; slab(slab(cap, 5, -h - 7, -h - 2), 4, -h - 28, -h - 7); parts.push_back({"blower", about(cap, xa, {{30, -h - 28}, {24, -h - 28 - snout * 0.15}, {19, tail + snout * 0.18}, {19, tail}, {19, tail}, {0, tail}}), ALLOY, 0.35, {0, 0, gone - 85}});
    Outline face{{0, tail - 4}, {8, tail - 4}, {8, tail - 26}, {pulley - 7, tail - 26}, {pulley - 7, tail - 26}, {pulley - 7, tail - 29}, {pulley, tail - 29}}; for (int j = 0; j < 6; ++j) { face.push_back({pulley, tail - 27 + j * 3.56}); face.push_back({pulley - 2.6, tail - 25.2 + j * 3.56}); } face.insert(face.end(), {{pulley, tail - 5}, {pulley, tail - 3}, {pulley, tail - 3}, {0, tail - 3}});
    Geo nose; if (pulley > 0) about(nose, 0, face, 32); parts.push_back({"snout", about(nose, 0, {{6.5, tail - (pulley > 0 ? 4 : 20)}, {6.5, -h - 24}}, 12), IRON, 0.45, {0, 0, gone - 135}, true, xa, 1});
    Geo back; slab(back, 5, h + 2, h + 8); if (!top) about(slab(back, -6, h + 8, h + 34), 0, {{30, h + 34}, {30, h + 40}, {30, h + 40}, {38, h + 40}, {38, h + 40}, {38, h + 45}, {38, h + 45}, {27, h + 45}, {27, h + 45}, {27, h + 34}}, 28);
    parts.push_back({"blower", back, ALLOY, 0.35, {0, 0, 60}});
    // from behind the throttle a pipe goes round the rotors, open while nobody asks for boost: vacuum in a can works its valve
    if (!top) { const double x = xa * 0.6, y = r[0] + 27; Geo g; const auto at = [&](double y, double z) { return V3{x, y * over, z}; }; g.pipe({at(r[0] - 8, h + 21), at(y, h + 21), at(y, -6), at(r[0] + 9, -6)}, 13, 17, 14); parts.push_back({"bypass", stud(g, at(y, h * 0.35), X, {{3, 10}, {3, 30}, {20, 31}, {20, 38}, {23, 39}, {23, 41}, {20, 42}, {16, 52}, {0, 53}}, 20), ALLOY, 0.35, {0, 65 * over, 20}}); o.loop = {at(r[0] - 8, -6), at(y, -6), at(y, h + 21), at(r[0] - 8, h + 21)}; o.flap = at(y, h * 0.35); o.flapApart = {0, 65 * over, 20}; }
    o.xa = xa; o.y1 = y1; o.pulley = pulley; o.plane = tail - 15; o.mouth = h + 45; o.outlet = {0, y1, 22 - h}; o.r = r[0]; o.c = c; return o;
}

}  // namespace draw
