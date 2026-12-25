// SPDX-License-Identifier: MIT
// Points, matrices and shapes for the drawing. The same operations as web/public/js/math.js and the
// Geo class in gl.js, so an engine on a phone is the engine on the web; check.cpp compares the two.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace draw {

constexpr double RAD = 3.14159265358979323846 / 180, TURN = 2 * 3.14159265358979323846;

struct V3 { double x = 0, y = 0, z = 0; double& operator[](int i) { return i == 0 ? x : i == 1 ? y : z; } double operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; } };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
inline V3 mad(V3 a, V3 b, double k) { return a + b * k; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline double len(V3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
inline V3 norm(V3 a) { const double l = len(a); return l > 0 ? a * (1 / l) : a; }
inline double mix(double a, double b, double t) { return a + (b - a) * t; }
inline V3 mix(V3 a, V3 b, double t) { return {mix(a.x, b.x, t), mix(a.y, b.y, t), mix(a.z, b.z, t)}; }
inline double clamp(double x, double lo = 0, double hi = 1) { return x < lo ? lo : x > hi ? hi : x; }
inline double smooth(double x) { x = clamp(x); return x * x * (3 - 2 * x); }
constexpr V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};

// A matrix from three axes and an origin, column by column.
using M4 = std::array<float, 16>;
inline M4 frame(V3 o, V3 x, V3 y, V3 z) {
    auto f = [](double v) { return static_cast<float>(v); };
    return {{f(x.x), f(x.y), f(x.z), 0, f(y.x), f(y.y), f(y.z), 0, f(z.x), f(z.y), f(z.z), 0, f(o.x), f(o.y), f(o.z), 1}};
}
inline M4 times(const M4& a, const M4& b) {
    M4 m; for (int c = 0; c < 4; ++c) for (int r = 0; r < 4; ++r) m[c * 4 + r] = a[r] * b[c * 4] + a[4 + r] * b[c * 4 + 1] + a[8 + r] * b[c * 4 + 2] + a[12 + r] * b[c * 4 + 3];
    return m;
}
struct Seen { double x, y, z, w; };
inline Seen project(const M4& m, V3 p) {
    const double w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    return {(m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12]) / w, (m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13]) / w, (m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]) / w, w};
}

// What hot iron looks like: 0 black, 0.35 dull red, 0.6 orange, 0.8 yellow, 1 white.
inline V3 heat(double t) {
    static const V3 H[] = {{0, 0, 0}, {0.16, 0.02, 0.01}, {0.52, 0.09, 0.03}, {0.86, 0.24, 0.06}, {1, 0.48, 0.13}, {1, 0.74, 0.34}, {1, 0.95, 0.82}};
    t = clamp(t) * 6; const int i = std::min(5, static_cast<int>(t)); return mix(H[i], H[i + 1], t - i);
}

// What the graphics chip is given: position, normal and a place along the part, seven floats to a corner.
struct Mesh { int id; std::vector<float> v; std::vector<uint32_t> i; std::array<float, 6> box{{1e9f, 1e9f, 1e9f, -1e9f, -1e9f, -1e9f}}; };   // box: from x, y, z to x, y, z

using Path = std::function<V3(double)>;
inline Path curve(std::vector<V3> p) {                                    // Catmull-Rom through the points
    return [p](double t) {
        const int n = static_cast<int>(p.size()) - 1; const double f = std::min(n - 1e-6, std::max(0.0, t * n)); const int k = static_cast<int>(f); const double u = f - k;
        const V3 a = p[std::max(0, k - 1)], b = p[k], c = p[k + 1], d = p[std::min(n, k + 2)]; V3 r;
        for (int i = 0; i < 3; ++i) r[i] = 0.5 * (2 * b[i] + (c[i] - a[i]) * u + (2 * a[i] - 5 * b[i] + 4 * c[i] - d[i]) * u * u + (3 * b[i] - a[i] - 3 * c[i] + d[i]) * u * u * u);
        return r;
    };
}

struct P2 { double x, y; };
// The outline round a cloud of points, counter-clockwise.
inline std::vector<P2> hull(std::vector<P2> p) {
    std::sort(p.begin(), p.end(), [](P2 a, P2 b) { return a.x != b.x ? a.x < b.x : a.y < b.y; });
    const auto half = [](const std::vector<P2>& l) { std::vector<P2> o; for (P2 q : l) { while (o.size() > 1 && (o.back().x - o[o.size() - 2].x) * (q.y - o[o.size() - 2].y) - (o.back().y - o[o.size() - 2].y) * (q.x - o[o.size() - 2].x) <= 1e-12) o.pop_back(); o.push_back(q); } o.pop_back(); return o; };
    std::vector<P2> a = half(p); std::reverse(p.begin(), p.end()); for (P2 q : half(p)) a.push_back(q); return a;
}

// A way through space: straight between its corners, round at them. The bend is smaller where the pieces are too short for it.
// Each place has a point p, the direction d, two axes across it (x, y) that never twist, and the length s so far.
class Way {
public:
    struct Spot { V3 p, d, x, y; double s; };
    std::vector<Spot> list;

    Way(const std::vector<V3>& points, double bend) {
        const size_t n = points.size(); to(points[0], norm(points[1] - points[0]));
        for (size_t k = 1; k < n; ++k) {
            const V3 a = points[k] - points[k - 1]; const double la = len(a); const V3 d0 = a * (1 / la); if (k == n - 1) { to(points[k], d0); break; }
            const V3 b = points[k + 1] - points[k]; const double lb = len(b); const V3 d1 = b * (1 / lb); const double c = clamp(dot(d0, d1), -1, 1), turn = std::acos(c); if (turn < 0.01) { to(points[k], d0); continue; }
            const double half = std::tan(turn / 2), r = std::min(bend, std::min(la * (k == 1 ? 0.96 : 0.5), lb * (k == n - 2 ? 0.96 : 0.5)) / half); const V3 side = norm(mad(d1, d0, -c)), from = mad(points[k], d0, -r * half); const int m = std::max(2, static_cast<int>(std::ceil(turn / 0.22)));
            for (int j = 0; j <= m; ++j) { const double t = turn * j / m, q = std::sin(t), e = std::cos(t); to(from + d0 * (r * q) + side * (r * (1 - e)), d0 * e + side * q); }
        }
    }
    double length() const { return list.back().s; }
    Spot at(double s) const {
        size_t k = 0; while (k + 2 < list.size() && list[k + 1].s <= s) ++k;
        const Spot &a = list[k], &b = list[k + 1]; const double t = (s - a.s) / (b.s - a.s), on = clamp(t);
        return {mad(a.p, b.p - a.p, t), norm(mix(a.d, b.d, on)), norm(mix(a.x, b.x, on)), norm(mix(a.y, b.y, on)), s};
    }
    std::vector<Spot> between(double a, double b) const {
        const double lo = std::min(a, b), hi = std::max(a, b); std::vector<Spot> l{at(lo)}; for (const Spot& q : list) if (q.s > lo + 1e-6 && q.s < hi - 1e-6) l.push_back(q);
        l.push_back(at(hi)); if (a > b) std::reverse(l.begin(), l.end());
        return l;
    }

private:
    V3 up;
    void to(V3 p, V3 d) {
        if (!list.empty() && len(p - list.back().p) < 1e-7) return;
        if (list.empty()) up = std::fabs(d.y) > 0.9 ? X : Y;
        const V3 x = norm(cross(up, d)); up = cross(d, x); list.push_back({p, d, x, up, list.empty() ? 0 : list.back().s + len(p - list.back().p)});
    }
};

class Geo {
public:
    std::vector<V3> p, n; std::vector<double> u; std::vector<uint32_t> i;
    uint32_t count() const { return static_cast<uint32_t>(p.size()); }
    uint32_t vert(V3 a, V3 b, double c = 0) { p.push_back(a); n.push_back(b); u.push_back(c); return count() - 1; }
    void tri(uint32_t a, uint32_t b, uint32_t c) { i.push_back(a); i.push_back(b); i.push_back(c); }

    // Turned on a lathe about the y axis: profile is {radius, y} pairs, sharp where a pair repeats.
    Geo& lathe(const std::vector<P2>& prof, int seg = 28) {
        for (size_t k = 0; k + 1 < prof.size(); ++k) {
            const auto [r0, y0] = prof[k]; const auto [r1, y1] = prof[k + 1]; if (r0 == r1 && y0 == y1) continue;
            const double l = std::hypot(r1 - r0, y1 - y0), nr = (y1 - y0) / l, ny = (r0 - r1) / l; const uint32_t b = count();
            for (int s = 0; s <= seg; ++s) {
                const double a = static_cast<double>(s) / seg * TURN, c = std::cos(a), t = std::sin(a);
                vert({r0 * c, y0, r0 * t}, {nr * c, ny, nr * t}, y0); vert({r1 * c, y1, r1 * t}, {nr * c, ny, nr * t}, y1);
            }
            for (int s = 0; s < seg; ++s) { const uint32_t q = b + s * 2; tri(q, q + 1, q + 2); tri(q + 2, q + 1, q + 3); }
        }
        return *this;
    }
    Geo& box(double cx, double cy, double cz, double sx, double sy, double sz) {
        static const V3 faces[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}; static const int corner[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
        for (V3 f : faces) {
            const V3 a{f.y, f.z, f.x}, b = cross(f, a); const uint32_t q = count();
            for (auto& c : corner) { const V3 v = f + a * c[0] + b * c[1]; vert({cx + v.x * sx / 2, cy + v.y * sy / 2, cz + v.z * sz / 2}, f); }
            tri(q, q + 1, q + 2); tri(q, q + 2, q + 3);
        }
        return *this;
    }
    // A flat outline (counter-clockwise) pushed along z. mid: a point that sees every corner, for the ends of a bent outline.
    Geo& extrude(const std::vector<P2>& pts, double z0, double z1, bool caps = true, std::optional<P2> mid = {}) {
        const int m = static_cast<int>(pts.size()); double cx = 0, cy = 0; if (mid) { cx = mid->x; cy = mid->y; } else for (auto& q : pts) { cx += q.x / m; cy += q.y / m; }
        for (int k = 0; k < m; ++k) {
            const P2 a = pts[k], b = pts[(k + 1) % m]; const V3 f = norm({b.y - a.y, a.x - b.x, 0}); if (std::hypot(b.x - a.x, b.y - a.y) < 1e-9) continue;
            const uint32_t q = vert({a.x, a.y, z0}, f); vert({b.x, b.y, z0}, f); vert({b.x, b.y, z1}, f); vert({a.x, a.y, z1}, f); tri(q, q + 1, q + 2); tri(q, q + 2, q + 3);
        }
        if (caps) for (int e = 0; e < 2; ++e) {
            const double z = e ? z1 : z0; const V3 f{0, 0, e ? 1.0 : -1.0}; const uint32_t q = vert({cx, cy, z}, f); for (auto& c : pts) vert({c.x, c.y, z}, f);
            for (int k = 0; k < m; ++k) tri(q, q + 1 + k, q + 1 + (k + 1) % m);
        }
        return *this;
    }
    // A flat band between two outlines of as many corners, from z0 to z1.
    Geo& band(const std::vector<P2>& outer, const std::vector<P2>& inner, double z0, double z1) {
        const auto quad = [&](V3 a, V3 b, V3 c, V3 d, V3 m) { const uint32_t q = vert(a, m); vert(b, m); vert(c, m); vert(d, m); tri(q, q + 1, q + 2); tri(q, q + 2, q + 3); };
        for (size_t k = 0, n = outer.size(); k < n; ++k) {
            const P2 a = outer[k], b = outer[(k + 1) % n], c = inner[k], d = inner[(k + 1) % n]; const V3 m = norm({b.y - a.y, a.x - b.x, 0}); const auto at = [](P2 p, double z) { return V3{p.x, p.y, z}; };
            quad(at(a, z0), at(b, z0), at(b, z1), at(a, z1), m); quad(at(c, z0), at(d, z0), at(d, z1), at(c, z1), m * -1); quad(at(a, z0), at(b, z0), at(d, z0), at(c, z0), Z * -1); quad(at(a, z1), at(b, z1), at(d, z1), at(c, z1), Z);
        }
        return *this;
    }
    // A pipe along a smooth curve through the points. The radius may change along it (0..1).
    Geo& tube(const std::vector<V3>& points, const std::function<double(double)>& radius, int seg = 14, int steps = 40) {
        const Path at = curve(points); V3 up; bool first = true; const uint32_t b = count();
        for (int k = 0; k <= steps; ++k) {
            const double t = static_cast<double>(k) / steps; const V3 c = at(t), d = norm(at(std::min(1.0, t + 0.01)) - at(std::max(0.0, t - 0.01)));
            if (first) { up = std::fabs(d.y) > 0.9 ? X : Y; first = false; }
            const V3 x = norm(cross(up, d)); up = norm(cross(d, x)); const double r = radius(t);
            for (int s = 0; s <= seg; ++s) { const double a = static_cast<double>(s) / seg * TURN; const V3 f = x * std::cos(a) + up * std::sin(a); vert(mad(c, f, r), f, t); }
        }
        for (int k = 0; k < steps; ++k) for (int s = 0; s < seg; ++s) { const uint32_t q = b + k * (seg + 1) + s; tri(q, q + 1, q + seg + 1); tri(q + seg + 1, q + 1, q + seg + 2); }
        return *this;
    }
    Geo& tube(const std::vector<V3>& points, double r, int seg = 14, int steps = 40) { return tube(points, [r](double) { return r; }, seg, steps); }
    // Turned like a lathe, but about a way through space: profile is {radius, place} pairs, place running 0..1 from s0 to s1.
    Geo& along(const Way& way, double s0, double s1, const std::vector<P2>& prof, int seg = 18) {
        for (size_t k = 0; k + 1 < prof.size(); ++k) {
            const auto [r0, t0] = prof[k]; const auto [r1, t1] = prof[k + 1]; const double a = mix(s0, s1, t0), b = mix(s0, s1, t1), l = std::hypot(r1 - r0, b - a); if (l < 1e-9) continue;
            const double nr = (b - a) / l, nd = (r0 - r1) / l; const auto rings = way.between(a, b); const uint32_t first = count(), n = static_cast<uint32_t>(rings.size());
            for (uint32_t j = 0; j < n; ++j) {
                const auto& g = rings[j]; const double f = std::fabs(b - a) < 1e-9 ? j : (g.s - a) / (b - a), r = mix(r0, r1, f), u1 = mix(t0, t1, f);
                for (int q = 0; q <= seg; ++q) { const double h = static_cast<double>(q) / seg * TURN; const V3 e = g.x * std::cos(h) + g.y * std::sin(h); vert(mad(g.p, e, r), e * nr + g.d * nd, u1); }
            }
            for (uint32_t j = 0; j + 1 < n; ++j) for (int q = 0; q < seg; ++q) { const uint32_t c = first + j * (seg + 1) + q; tri(c, c + 1, c + seg + 1); tri(c + seg + 1, c + 1, c + seg + 2); }
        }
        return *this;
    }
    // A pipe bent the way a real one is: straight pieces joined by round bends.
    Geo& pipe(const std::vector<V3>& points, double r, double bend, int seg = 14) { const Way w(points, bend); return along(w, 0, w.length(), {{r, 0}, {r, 1}}, seg); }
    // Pipes becoming one, from s0 to s1 along a way: a skin around the ends of all of them that closes in to radius r.
    Geo& merge(const Way& way, double s0, double s1, const std::vector<V3>& ends, double small, double r, int seg = 24) {
        struct Edge { double a, b, c, t, in; }; const Way::Spot o = way.at(s0); std::vector<P2> at; for (V3 e : ends) at.push_back({dot(e - o.p, o.x), dot(e - o.p, o.y)}); std::vector<Edge> edge; const uint32_t first = count(); const int N = 7; const double L = s1 - s0;
        for (int q = 0; q <= seg; ++q) { const double h = static_cast<double>(q) / seg * TURN, c = std::cos(h), t = std::sin(h); P2 best = at[0]; double far = -1e9; for (P2 e : at) { const double f = e.x * c + e.y * t; if (f > far + 1e-9) { far = f; best = e; } } edge.push_back({best.x + c * small, best.y + t * small, c, t, far + small - r}); }
        for (int j = 0; j <= N; ++j) {
            const double f = static_cast<double>(j) / N, k = smooth(f), slope = 6 * f * (1 - f) / L; const Way::Spot g = way.at(s0 + L * f);
            for (const Edge& e : edge) vert(g.p + g.x * mix(e.a, e.c * r, k) + g.y * mix(e.b, e.t * r, k), norm(g.x * e.c + g.y * e.t + g.d * (e.in * slope)), f);
        }
        for (int j = 0; j < N; ++j) for (int q = 0; q < seg; ++q) { const uint32_t c = first + j * (seg + 1) + q; tri(c, c + 1, c + seg + 1); tri(c + seg + 1, c + 1, c + seg + 2); }
        const uint32_t mid = vert(o.p, o.d * -1, 0), rim = count(); for (const Edge& e : edge) vert(o.p + o.x * e.a + o.y * e.b, o.d * -1, 0);
        for (int q = 0; q < seg; ++q) tri(mid, rim + q, rim + q + 1);
        return *this;
    }
    // Another shape, moved into place.
    Geo& put(const Geo& g, const M4& m) {
        const uint32_t b = count();
        for (uint32_t k = 0; k < g.count(); ++k) {
            const V3 q = g.p[k], a = g.n[k];
            vert({m[0] * q.x + m[4] * q.y + m[8] * q.z + m[12], m[1] * q.x + m[5] * q.y + m[9] * q.z + m[13], m[2] * q.x + m[6] * q.y + m[10] * q.z + m[14]},
                 norm({m[0] * a.x + m[4] * a.y + m[8] * a.z, m[1] * a.x + m[5] * a.y + m[9] * a.z, m[2] * a.x + m[6] * a.y + m[10] * a.z}), g.u[k]);
        }
        for (uint32_t k : g.i) i.push_back(b + k);
        return *this;
    }
    // One unit cylinder along y, used for everything round and straight.
    Geo& rod(V3 a, V3 b, double r, int seg = 16) {
        const V3 d = b - a, y = norm(d), x = norm(cross(std::fabs(y.y) > 0.9 ? X : Y, y)), z = cross(x, y);
        return put(Geo().lathe({{0, 0}, {1, 0}, {1, 0}, {1, 1}, {1, 1}, {0, 1}}, seg), frame(a, x * r, y * len(d), z * r));
    }
    std::shared_ptr<Mesh> mesh() const {
        static std::atomic<int> next{1}; auto m = std::make_shared<Mesh>(); m->id = next++; m->v.reserve(p.size() * 7);
        for (size_t k = 0; k < p.size(); ++k) { for (double f : {p[k].x, p[k].y, p[k].z, n[k].x, n[k].y, n[k].z, u[k]}) m->v.push_back(static_cast<float>(f)); for (int c = 0; c < 3; ++c) { m->box[c] = std::min(m->box[c], static_cast<float>(p[k][c])); m->box[c + 3] = std::max(m->box[c + 3], static_cast<float>(p[k][c])); } }
        m->i = i; return m;
    }
};

}  // namespace draw
