// SPDX-License-Identifier: MIT
// The engine standing on its own rev counter: camera, floor and light, and what every part should be doing now.
// The same picture as web/public/js/stage.js, framed for a screen held in the hand: the camera finds the place
// from which this engine fills the space it is given, and the pipes come towards you.
#pragma once
#include <deque>
#include "digits.hpp"
#include "model.hpp"

namespace draw {

// Named places in a snapshot, see Host::snapshot().
namespace snap { enum { rpm, throttle, pedal, brake, clutch, map, boost, kmh, kw, nm, slip, g, gear, flags, valve, egt, crank, cycle, seconds, carX, distance, doppler, cyls, headers, banks, sections, cross, events, load, heat, spool, redline,
                       cyl = 32, header = 80, section = 176, pipe = 224, pv = 320, event = 500, intake = 596 }; }
namespace flag { enum { running = 1, limiter = 2, shifting = 4, slipping = 8, traction = 16, launch = 32, automatic = 64, tc = 128, cam2 = 256, tooFast = 512, tunnel = 1024 }; }

inline double niceTop(double red) { const double s = red > 12000 ? 2000 : red <= 2400 ? 250 : red <= 4800 ? 500 : 1000; return std::ceil(red * 1.06 / s) * s; }

// ---- flat shapes on the screen: the floor under the engine, and what lies over it -------------------------------
struct Corner { float x, y; uint8_t r, g, b, a; };                                // clip space, colour times alpha
struct Ink { double r = 1, g = 1, b = 1, a = 1; Ink fade(double k) const { return {r, g, b, a * k}; } };
inline Ink rgb(double r, double g, double b, double a = 1) { return {r / 255, g / 255, b / 255, a}; }
inline Ink ink(V3 c, double a = 1) { return {c.x, c.y, c.z, a}; }
constexpr Ink CHALK{0.933, 0.922, 0.886, 1};

class Painter {
public:
    std::vector<Corner> v; double W = 1, H = 1, px = 1;                           // size in points; one pixel in points
    void begin(double w, double h, double pixel) { v.clear(); W = w; H = h; px = pixel; }
    void tri(P2 a, P2 b, P2 c, Ink x, Ink y, Ink z) { put(a, x); put(b, y); put(c, z); }
    void quad(P2 a, P2 b, P2 c, P2 d, Ink x, Ink y, Ink z, Ink w) { tri(a, b, c, x, y, z); tri(a, c, d, x, z, w); }
    // Soft by one pixel on both sides.
    void line(P2 a, P2 b, double w, Ink x, Ink y) {
        const double dx = b.x - a.x, dy = b.y - a.y, l = std::hypot(dx, dy); if (l < 1e-6) return;
        const double nx = -dy / l, ny = dx / l, thin = std::min(1.0, w / px), h = std::max(w, px) / 2; x.a *= thin; y.a *= thin; const Ink x0 = x.fade(0), y0 = y.fade(0);
        const double o[4] = {-h - px / 2, -h + px / 2, h - px / 2, h + px / 2}; const auto at = [&](P2 p, double k) { return P2{p.x + nx * k, p.y + ny * k}; };
        for (int k = 0; k < 3; ++k) quad(at(a, o[k]), at(b, o[k]), at(b, o[k + 1]), at(a, o[k + 1]), k ? x : x0, k ? y : y0, k == 2 ? y0 : y, k == 2 ? x0 : x);
    }
    // A strip between two rows of points, each step with its own colour.
    void band(const std::vector<P2>& a, const std::vector<P2>& b, const std::vector<Ink>& c) {
        for (size_t k = 0; k + 1 < a.size(); ++k) {
            quad(a[k], a[k + 1], b[k + 1], b[k], c[k], c[k + 1], c[k + 1], c[k]);
            for (int side = 0; side < 2; ++side) { const auto& p = side ? b : a; const auto& q = side ? a : b; const P2 u = away(p[k], q[k]), w = away(p[k + 1], q[k + 1]); quad(p[k], p[k + 1], w, u, c[k], c[k + 1], c[k + 1].fade(0), c[k].fade(0)); }
        }
    }
    // Light pooling in an ellipse, from the middle out through three colours to nothing.
    void pool(P2 c, double rx, double ry, Ink in, Ink mid, Ink out) {
        const int n = 48; const auto at = [&](int k, double r) { const double a = k * TURN / n; return P2{c.x + std::cos(a) * rx * r, c.y + std::sin(a) * ry * r}; };
        const Ink half{(in.r + mid.r) / 2, (in.g + mid.g) / 2, (in.b + mid.b) / 2, in.a * 0.62 + mid.a * 0.38}, far{(mid.r + out.r) / 2, (mid.g + out.g) / 2, (mid.b + out.b) / 2, mid.a * 0.36};
        for (int k = 0; k < n; ++k) { tri(c, at(k, 0.26), at(k + 1, 0.26), in, half, half); quad(at(k, 0.26), at(k + 1, 0.26), at(k + 1, 0.55), at(k, 0.55), half, half, mid, mid); quad(at(k, 0.55), at(k + 1, 0.55), at(k + 1, 0.78), at(k, 0.78), mid, mid, far, far); quad(at(k, 0.78), at(k + 1, 0.78), at(k + 1, 1), at(k, 1), far, far, out, out); }
    }
    // A whole number, centred on a point.
    void number(int n, P2 c, double size, Ink x) {
        char t[12]; std::snprintf(t, sizeof t, "%d", n); double w = 0; for (char* q = t; *q; ++q) w += DIGITS[*q - '0'].wide;
        const double k = size / 1000; double X0 = c.x - w * k / 2; const double Y0 = c.y + DIGIT_CAP * k / 2;
        for (char* q = t; *q; ++q) {
            const Digit& d = DIGITS[*q - '0']; const auto at = [&](int i) { return P2{X0 + DIGIT_AT[d.at + i][0] * k, Y0 - DIGIT_AT[d.at + i][1] * k}; };
            for (int i = 0; i < d.tris; ++i) { const uint8_t* e = DIGIT_TRI + (d.tri + i) * 3; tri(at(e[0]), at(e[1]), at(e[2]), x, x, x); }
            for (int r = 0, from = 0; r < d.rings; ++r) {
                const int to = DIGIT_ENDS[d.ring + r], m = to - from; const auto out = [&](int i) {                      // one pixel out from the edge
                    const P2 a = at(from + (i + m - 1) % m), b = at(from + (i + 1) % m); const double dx = b.x - a.x, dy = b.y - a.y, l = std::max(1e-9, std::hypot(dx, dy)); const P2 p = at(from + i % m); return P2{p.x - dy / l * px, p.y + dx / l * px}; };
                for (int i = 0; i < m; ++i) quad(at(from + i), at(from + (i + 1) % m), out(i + 1), out(i), x, x, x.fade(0), x.fade(0));
                from = to;
            }
            X0 += d.wide * k;
        }
    }

private:
    P2 away(P2 p, P2 q) const { const double dx = p.x - q.x, dy = p.y - q.y, l = std::max(1e-9, std::hypot(dx, dy)); return {p.x + dx / l * px, p.y + dy / l * px}; }
    void put(P2 p, Ink c) {
        const auto b = [](double q) { return static_cast<uint8_t>(clamp(q) * 255 + 0.5); }; const double a = clamp(c.a);
        v.push_back({static_cast<float>(p.x / W * 2 - 1), static_cast<float>(1 - p.y / H * 2), b(c.r * a), b(c.g * a), b(c.b * a), b(a)});
    }
};

// ---- the camera --------------------------------------------------------------------------------------------------
struct Camera { V3 eye, right, up, back, sun; M4 vp; };
inline Camera camera(V3 target, double yaw, double pitch, double dist, double fov, double aspect, double sx, double sy) {
    const double c = std::cos(pitch); const V3 back{std::sin(yaw) * c, std::sin(pitch), std::cos(yaw) * c}, eye = mad(target, back, dist), x = norm(cross(Y, back)), y = cross(back, x);
    const auto d = [&](V3 a) { return static_cast<float>(-(a.x * eye.x + a.y * eye.y + a.z * eye.z)); }; const auto f = [](double v) { return static_cast<float>(v); };
    const M4 v{{f(x.x), f(y.x), f(back.x), 0, f(x.y), f(y.y), f(back.y), 0, f(x.z), f(y.z), f(back.z), 0, d(x), d(y), d(back), 1}};
    const double k = 1 / std::tan(fov / 2), n = 0.1, r = 60; const M4 p{{f(k / aspect), 0, 0, 0, 0, f(k), 0, 0, f(-sx), f(-sy), f((r + n) / (n - r)), -1, 0, 0, f(2 * r * n / (n - r)), 0}};
    return {eye, x, y, back, norm({back.x * 0.5 - x.x * 0.75, 1.0, back.z * 0.5 - x.z * 0.75}), times(p, v)};
}

struct Rect { double x = 0, y = 0, w = 0, h = 0; };
enum class View { Engine, Exhaust, Apart, Cover };

class Stage {
public:
    std::unique_ptr<Model> model; Camera cam; Painter floor, over;
    // set by the app
    View view = View::Engine; Rect area; double W = 1, H = 1, density = 1, redline = 0, boost = 0; bool calm = false, secret = false, saver = false, covered = false;
    // read by the app and the renderer
    double strobe = 1, glow = 0, heat = 0, load = 0, reveal = 1, revealTo = 1, lit = 0, explode = 0, fuel = 0, late = 0, quality = 1, fps = 0, deg = 0, top = 8000; int fixed = 0;
    double line() const { return std::max(1.0, scale() * 0.62); }
    double scale() const { return std::min(density, 2.0) * quality; }
    double ghost() const { return (secret ? 0 : 1 - explode * 0.35) * (0.55 + 0.45 * lit); }

    void load3d(const EngineSpec& e, const std::vector<PipeSpec>& pipes, const Parts& parts, int cross) {
        spec = Look::of(e); model = std::make_unique<Model>(spec); fit(pipes, parts, cross, true); turnBy = {}; aimed = false; rock = rockV = 0; sparks.clear();
    }
    void fit(const std::vector<PipeSpec>& pipes, const Parts& parts, int cross, bool quiet) {
        if (!model) return;
        model->crossAt = cross; model->exhaust(pipes, parts); if (quiet) for (auto& it : model->exhaustItems) it->fresh = 0;
        boxes.clear();
    }
    void look(View v) { view = v; turnBy.zoom = 1; back0 = {turnBy.yaw, turnBy.pitch, 0}; back0.yaw = std::remainder(back0.yaw, TURN); settling = true; }
    void drag(double dx, double dy) { settling = false; turnBy.yaw -= dx * 0.0075; turnBy.pitch = clamp(turnBy.pitch + dy * 0.0055, -0.75, 0.95); spin = -dx * 0.0075 * 60; }
    void fling() { gliding = true; }
    void pinch(double k) { settling = false; turnBy.zoom = clamp(turnBy.zoom / std::max(0.2, k), 0.38, 1.7); }
    void tilt(double x, double y) { lean = {x, y}; }
    // Pictures come late: draw fewer pixels.
    void lighter() { if (fixed || covered || quality <= 0.5) return; quality = std::max(0.5, quality * 0.82); held = 20; frames.clear(); }
    void pop(int bank, double size) {
        if (!model) return;
        model->pop(bank, size); flare = std::min(1.0, flare + 0.35 + size * 0.3);
        for (auto& t : model->tips) if (t.life >= 1 && sparks.size() < 160) for (int k = 0; k < 3 + static_cast<int>(size * 5); ++k) {
            const double a = chance() * TURN, r = std::sqrt(chance()) * 0.5, s = 1.2 + chance() * 2.6 * (0.6 + size); const V3 d = norm(t.y + t.x * (std::cos(a) * r) + t.z * (std::sin(a) * r)); sparks.push_back({t.p, d * s, 0.35 + chance() * 0.5, 0.72 + chance() * 0.28});
        }
    }

    // One frame. s: the newest snapshot or null. pace: 1 normal, small in slow motion. age: seconds since the snapshot.
    void frame(double dt, const float* s, double pace, double age) {
        if (!model || W < 2 || H < 2) return;
        Model& m = *model; const double rpm = s ? s[snap::rpm] : 0, rps = rpm / 60 * pace, k = ease(dt, 10); const int flags = s ? static_cast<int>(s[snap::flags]) : 0; const bool on = flags & flag::running, slow = pace < 0.3;
        // At speed the eye cannot follow: show the engine as a timing light would, a few turns a second, still in step with itself.
        const double seen = follow(rps); strobe = rps > 3 ? rps / seen : 1;
        if (s && slow) deg = s[snap::crank] + rpm * 6 * pace * age; else deg = std::fmod(deg + seen * 360 * dt, s ? s[snap::cycle] * 6 : 4320);
        spool = std::fmod(spool + dt * (s ? 2 + s[snap::spool] * 40 : 0) * (slow ? 0.15 : 1), 200 * PI);
        load = mix(load, on ? std::max(0.08, clamp((s[snap::map] - 0.25) / (0.8 + boost))) : 0, k); heat = mix(heat, s ? clamp(s[snap::heat] * 0.95 + (on ? 0.06 : 0)) : 0, ease(dt, 1.6));
        const double torque = s ? clamp(s[snap::nm] / (spec.litres * 100 * (1 + boost)), -1, 1.4) : 0;
        for (double left = std::min(dt, 0.1); left > 0; left -= 0.008) {                       // small steps, or a slow frame would throw the engine off its mounts
            const double h = std::min(left, 0.008); rockV += ((torque * 0.045 - rock) * 180 - rockV * 14) * h + (on ? (chance() - 0.5) * 0.11 * (1 - clamp(rpm / 3000)) : 0); rock = clamp(rock + rockV * h, -0.12, 0.12);
        }
        if (calm) rock = rockV = 0;
        // The light over the engine comes up as it catches, and flickers with every compression while the starter turns it.
        lit = mix(lit, on ? 1 : rpm > 20 ? 0.35 + 0.35 * std::pow(std::fabs(std::sin(deg * RAD * 1.5)), 2) : 0, ease(dt, on ? 5 : 9));
        explode = mix(explode, view == View::Apart ? 1 : 0, ease(dt, 5)); reveal = mix(reveal, revealTo, ease(dt, 7)); flare = std::max(0.0, flare - dt * 5);
        Pose st; st.deg = deg; st.heat = heat; st.load = load; st.fuel = fuel; st.late = late; st.spool = spool; st.explode = explode; st.rock = rock; if (s && slow) { st.glow = s + snap::cyl + 2; st.pipe = s + snap::pipe; }
        m.update(st, std::min(dt, 0.05));
        if (st.pipe) for (int h = 0; h < std::min<int>(static_cast<int>(m.pulse.size()), static_cast<int>(s[snap::headers])); ++h) for (int q = 0; q < 8; ++q) m.pulse[h][q] = s[snap::header + h * 8 + q] * 2.6f;     // the simulation's own waves
        double g = 0; for (double f : m.flash) g = std::max(g, f);
        glow = mix(glow, g, ease(dt, 22));
        aim(dt);
        floor.begin(W, H, 1 / density); over.begin(W, H, 1 / density);
        drawFloor(dt, rpm, flags, s, pace); drawOver(dt, rpm, flags);
        measure(dt);
    }

private:
    struct Shot { double yaw, pitch; }; struct Turn { double yaw = 0, pitch = 0, zoom = 1; }; struct Spark { V3 p, v; double life, heat; };
    Look spec; Turn turnBy; struct { double yaw = 0, pitch = 0, t = 0; } back0; bool settling = false, gliding = false, aimed = false; double spin = 0; P2 lean{0, 0}, leanNow{0, 0};
    double rock = 0, rockV = 0, spool = 0, flare = 0, road = 0, low = 0, dist = 5, sx = 0, sy = 0, yaw = 0, pitch = 0, radius = 1.42, middle = 0; bool lowSet = false; V3 target;
    std::vector<V3> boxes; View boxed = View::Engine; std::vector<Spark> sparks; std::vector<double> frames; double held = 0;
    static constexpr double FOV = 27 * RAD;

    static double ease(double dt, double rate) { return 1 - std::exp(-dt * rate); }
    static double follow(double v) { return v < 3 ? v : 3 + 1.7 * std::log(v / 3); }
    static double chance() { static uint32_t s = 0x9E3779B9u; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s * (1.0 / 4294967296.0); }

    // Where to stand. On a tall screen you look down on the engine from behind, so the pipes and their flames come towards you.
    Shot shot() const {
        const bool tall = area.h > area.w * 0.86, rotary = spec.kind == Kind::Rotary;
        switch (view) {
            case View::Exhaust: return tall ? Shot{1.38, 0.24} : Shot{0.50, 0.30};
            case View::Apart: return tall ? Shot{1.08, 0.34} : Shot{-0.62, 0.26};
            case View::Cover: return {0.72, 0.34};
            default: return rotary ? (tall ? Shot{0.86, 0.42} : Shot{0.80, 0.26}) : tall ? Shot{0.96, 0.50} : Shot{0.62, 0.32};
        }
    }
    // The corners of every part's box, where it stands in this view.
    void collect() {
        boxes.clear(); boxed = view; const bool part = view == View::Exhaust; const double e = view == View::Apart ? 1 : 0;
        const auto take = [&](const std::vector<std::unique_ptr<Item>>& list, bool all) {
            for (auto& it : list) {
                if (it->layer == Layer::Glow || (!all && it->layer != Layer::Shell) || isPropeller(*it)) continue;
                float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f}; const auto& v = it->mesh->v; for (size_t k = 0; k < v.size(); k += 7) for (int q = 0; q < 3; ++q) { lo[q] = std::min(lo[q], v[k + q]); hi[q] = std::max(hi[q], v[k + q]); }
                for (int c = 0; c < 8; ++c) { const V3 p{c & 1 ? hi[0] : lo[0], c & 2 ? hi[1] : lo[1], c & 4 ? hi[2] : lo[2]}; const M4& h = it->home; boxes.push_back(V3{h[0] * p.x + h[4] * p.y + h[8] * p.z + h[12], h[1] * p.x + h[5] * p.y + h[9] * p.z + h[13], h[2] * p.x + h[6] * p.y + h[10] * p.z + h[14]} + it->out * e); }
            }
        };
        take(model->items, !part); take(model->exhaustItems, true);
    }
    bool isPropeller(const Item& it) const { return spec.propeller && it.color.x == DARK.x && it.rough == 0.5f; }

    void aim(double dt) {
        const Rect a = area.w > 1 ? area : Rect{0, 0, W, H}; const double q = aimed ? ease(dt, 4.2) : 1; const Shot s = shot();
        if (settling) { back0.t = std::min(1.0, back0.t + dt * 1.6); const double f = smooth(back0.t); turnBy.yaw = mix(back0.yaw, 0, f); turnBy.pitch = mix(back0.pitch, 0, f); if (back0.t >= 1) settling = false; }
        if (gliding) { turnBy.yaw += spin * dt; spin *= std::exp(-dt * 3.2); if (std::fabs(spin) < 0.02) gliding = false; }
        leanNow = {mix(leanNow.x, lean.x, ease(dt, 6)), mix(leanNow.y, lean.y, ease(dt, 6))};
        yaw = mix(yaw, s.yaw, q); pitch = mix(pitch, s.pitch, q); if (boxes.empty() || boxed != view) collect();
        const double y = yaw + turnBy.yaw + leanNow.x, p = clamp(pitch + turnBy.pitch + leanNow.y, -0.05, 1.45);

        // Fit the boxes into the space given: find the distance, then the point to look at.
        const double tanY = std::tan(FOV / 2), roomX = a.w / H * tanY * 2, roomY = a.h / H * tanY * 2; const double cp = std::cos(s.pitch); const V3 back{std::sin(s.yaw) * cp, std::sin(s.pitch), std::cos(s.yaw) * cp}, right = norm(cross(Y, back)), up = cross(back, right);
        const auto dot = [](V3 m, V3 n) { return m.x * n.x + m.y * n.y + m.z * n.z; }; V3 mid; { V3 lo{1e9, 1e9, 1e9}, hi{-1e9, -1e9, -1e9}; for (V3 b : boxes) for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], b[k]); hi[k] = std::max(hi[k], b[k]); } mid = (lo + hi) * 0.5; }
        double d = 5; const bool dial = view == View::Engine && !secret; const double fillX = dial ? 0.88 : 0.94, fillY = dial ? 0.80 : 0.90;
        for (int turn = 0; turn < 3; ++turn) {                                       // each time from a better middle
            double near = 1.2, far = 30, cx = 0, cy = 0;
            for (int k = 0; k < 20; ++k) {
                const double t = (near + far) / 2; double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
                for (V3 b : boxes) { const V3 r = b - mid; const double z = t - dot(r, back); if (z < 0.3) { x0 = -1e9; x1 = 1e9; break; } const double u = dot(r, right) / z, w = dot(r, up) / z; x0 = std::min(x0, u); x1 = std::max(x1, u); y0 = std::min(y0, w); y1 = std::max(y1, w); }
                if (x1 - x0 < roomX * fillX && y1 - y0 < roomY * fillY) far = t; else near = t;
                cx = (x0 + x1) / 2; cy = (y0 + y1) / 2;
            }
            d = far; if (std::fabs(cx) < 10) mid = mid + right * (cx * d) + up * (cy * d);
        }
        const V3 want = mid;
        target = mix(target, want, q); dist = mix(dist, d, q);
        sx = mix(sx, ((a.x + a.w / 2) / W) * 2 - 1, q); sy = mix(sy, 1 - ((a.y + a.h * (dial ? 0.46 : 0.5)) / H) * 2, q);
        cam = camera(target, y, p, dist * turnBy.zoom, FOV, W / H, sx, sy);

        // The dial is as wide as the space allows, whatever the engine, and stays off the controls below it.
        const double floorAt = std::min(-0.50, model->low - 0.06); low = lowSet ? mix(low, floorAt, 0.12) : floorAt; lowSet = true; middle = mix(middle, model->span * 0.10 + 0.10, q);
        const double labels = (niceTop(redline > 0 ? redline : spec.redline) <= 5000 ? 38 : 20) / W; const double bottom = 1 - (a.y + a.h) / H * 2; double r0 = 0.3, r1 = 2.2; for (int k = 0; k < 14; ++k) { const double r = (r0 + r1) / 2; bool ok = true; for (int j = 0; j < 24 && ok; ++j) { const double t = j / 24.0 * TURN; const Seen e = project(cam.vp, {middle + std::cos(t) * r * 1.20, low, std::sin(t) * r * 1.20}); ok = e.w > 0.2 && std::fabs(e.x - sx) < a.w / W - labels && e.y > bottom; } if (ok) r0 = r; else r1 = r; }
        if (!settling && turnBy.zoom == 1 && std::fabs(turnBy.yaw) < 1e-3) radius = mix(radius, clamp(r0, 0.62, 1.5), q);
        aimed = true;
    }

    // The rev counter lies on the floor under the engine and always faces you.
    void drawFloor(double dt, double rpm, int flags, const float* s, double pace) {
        const double right = std::atan2(cam.right.z, cam.right.x), R = radius; Painter& x = floor;
        const auto ground = [&](double gx, double gz) { const Seen p = project(cam.vp, {gx, low, gz}); return P2{(p.x * 0.5 + 0.5) * W, (0.5 - p.y * 0.5) * H}; };
        const auto at = [&](double r, double a) { return ground(middle + std::cos(right + a) * r, std::sin(right + a) * r); };               // 0: screen right, 90 degrees: towards you
        // light from the engine pooling on the floor
        const P2 mid = at(0, 0); const double g = glow * 0.35 + heat * 0.28, on = 0.45 + 0.55 * lit, rad = std::fabs(at(R, 0).x - at(R, PI).x) * 0.66, squash = std::max(0.30, std::fabs(cam.back.y) * 0.95);
        x.pool(mid, rad, rad * squash, rgb(70 + 150 * g, 80 + 40 * g, 86 - 30 * g, (0.24 + g * 0.36) * on), rgb(50 + 90 * g, 60 + 10 * g, 66, (0.12 + g * 0.10) * on), rgb(20, 26, 28, 0));

        // The road under a moving car, slowed the way the engine is.
        const double v = s ? s[snap::kmh] / 3.6 * pace * 2.4 : 0, fast = clamp(v / 24); road = std::fmod(road + follow(v) * dt, 100.0);
        if (fast > 0.01 && !secret) for (int lane = -5; lane <= 5; ++lane) for (int k = 0; k < 6; ++k) {
            if (!lane) continue;
            const double z = lane * 0.62 + (lane > 0 ? -0.1 : 0.1), l = 0.35 + 1.1 * fast, gap = 2.6, x0 = std::fmod(road + k * gap + lane * 1.37 + 50 * gap, 6 * gap) - 3 * gap + middle; const auto shade = [&](double px) { return 0.34 * fast * std::exp(-((px - middle) * (px - middle) + z * z) / 11); };
            const Seen e0 = project(cam.vp, {x0, low, z}), e1 = project(cam.vp, {x0 + l, low, z}); if (e0.w < 0.4 || e1.w < 0.4) continue;
            const double wide = 0.016 + 0.004 * std::abs(lane); const P2 a = ground(x0, z - wide), b = ground(x0 + l, z - wide), c = ground(x0 + l, z + wide), d = ground(x0, z + wide); const Ink i0 = rgb(200, 210, 212, shade(x0) * 0.15), i1 = rgb(214, 220, 220, shade(x0 + l)); x.band({a, b}, {d, c}, {i0, i1});
        }
        if (secret || explode > 0.5) return;

        const double a0 = 206 * RAD, a1 = -26 * RAD, red = redline > 0 ? redline : spec.redline; top = niceTop(red); const double f = clamp(rpm / top, 0, 1.02), dim = 0.72 + 0.28 * lit; const bool lim = flags & flag::limiter;
        const auto ang = [&](double t) { return a0 + (a1 - a0) * t; };
        const auto arc = [&](double r0, double r1, double f0, double f1, const std::function<Ink(double)>& c) {
            const int n = std::max(2, static_cast<int>(std::ceil(std::fabs(f1 - f0) * 90))); std::vector<P2> p, q; std::vector<Ink> i; for (int k = 0; k <= n; ++k) { const double t = mix(f0, f1, static_cast<double>(k) / n), a = ang(t); p.push_back(at(r0, a)); q.push_back(at(r1, a)); i.push_back(c(t)); } x.band(p, q, i); };
        arc(R * 0.955, R, 0, 1, [&](double) { return rgb(150, 170, 176, 0.13); });
        arc(R * 0.955, R, red / top, 1, [&](double) { return rgb(214, 66, 34, 0.55 * dim); });
        if (f > 0.002) arc(R * 0.955, R, 0, f, [&](double t) { const double u = t * top / red; return ink(heatOf(lim ? 0.95 : 0.24 + 0.68 * std::pow(u, 1.4)), std::min(1.0, 0.55 + 0.45 * u)); });
        const double step = top > 12000 ? 2000 : top <= 2600 ? 250 : top <= 5000 ? 500 : 1000, minor = step / 5;
        for (int j = 0; j * minor <= top + 1; ++j) {
            const double r = j * minor, a = ang(r / top); const bool major = j % 5 == 0, hot = r >= red - 1, past = r <= rpm; const Ink c = hot ? rgb(226, 84, 44, 0.95 * dim) : past ? rgb(238, 235, 226, 0.95) : rgb(168, 182, 186, 0.5);
            x.line(at(R * 1.025, a), at(R * (major ? 1.10 : 1.06), a), major ? 2 : 1, c, c);
            if (major) { const Seen e = project(cam.vp, {middle + std::cos(right + a) * R * 1.20, low, std::sin(right + a) * R * 1.20}); const double size = clamp(e.w > 0.2 ? 128 / e.w : 16, 14, 30) * (W < 500 ? 1 : 1.1); x.number(static_cast<int>(top <= 5000 ? r : r / 1000), at(R * 1.20, a), size, hot ? rgb(232, 92, 50, dim) : past ? rgb(238, 235, 226) : rgb(168, 182, 186, 0.75)); }
        }
        // the needle: a beam across the floor
        const double a = ang(f); const P2 p = at(R * 0.42, a), q = at(R * 1.08, a); const Ink h = ink(heatOf(lim ? 1 : 0.5 + 0.45 * (rpm / red))), none = rgb(255, 140, 60, 0);
        x.line(p, q, 9, none, h.fade(0.20)); x.line(p, q, 2.6, none, h);
        if (s && spec.camRpm > 0) { const double t = ang(spec.camRpm / top); const Ink c = flags & flag::cam2 ? Ink{0.56, 0.80, 0.90, 1} : rgb(143, 195, 217, 0.45); x.line(at(R * 0.93, t), at(R * 0.88, t), 3, c, c); }
    }
    static V3 heatOf(double t) { return draw::heat(t); }

    // Sparks from the tips, and heat creeping in from the edges of the screen when the engine is near its limit.
    void drawOver(double dt, double rpm, int flags) {
        for (auto& q : sparks) { q.life -= dt * 1.5; q.v = q.v * std::exp(-dt * 1.7); q.v.y -= 2.6 * dt; q.p = q.p + q.v * dt; if (q.p.y < low) { q.p.y = low; q.v.y *= -0.35; } }
        sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& q) { return q.life <= 0; }), sparks.end());
        for (auto& q : sparks) { const Seen a = project(cam.vp, q.p), b = project(cam.vp, mad(q.p, q.v, -0.022)); if (a.w < 0.3 || b.w < 0.3) continue; const auto at = [&](const Seen& e) { return P2{(e.x * 0.5 + 0.5) * W, (0.5 - e.y * 0.5) * H}; }; const double k = clamp(q.life * 2.2); over.line(at(b), at(a), 1.9, ink(heatOf(q.heat * k), 0), ink(heatOf(q.heat * (0.55 + 0.45 * k)), k * reveal)); }
        const double red = redline > 0 ? redline : spec.redline, near = smooth((rpm / std::max(1.0, red) - 0.86) / 0.14), k = secret ? 0 : clamp(near * 0.40 + (flags & flag::limiter ? 0.30 : 0) + flare * 0.30); if (k < 0.01 || calm) return;
        const double d = std::min(W, H) * (0.07 + 0.09 * k); const Ink c = ink(heatOf(0.40 + 0.24 * k), k * 0.40), m = c.fade(0.30), z = c.fade(0);
        const auto side = [&](P2 a, P2 b, P2 in) { const auto to = [&](P2 p, double t) { return P2{p.x + in.x * d * t, p.y + in.y * d * t}; }; over.quad(a, b, to(b, 0.3), to(a, 0.3), c, c, m, m); over.quad(to(a, 0.3), to(b, 0.3), to(b, 1), to(a, 1), m, m, z, z); };
        side({0, 0}, {0, H}, {1, 0}); side({W, 0}, {W, H}, {-1, 0}); side({0, H}, {W, H}, {0, -1});
    }

    // Keep it smooth: draw fewer pixels on slower phones.
    void measure(double dt) {
        if (covered) { frames.clear(); return; }
        frames.push_back(dt); held = std::max(0.0, held - dt); if (frames.size() < 50) return;
        std::nth_element(frames.begin(), frames.begin() + 25, frames.end()); const double a = frames[25]; frames.clear(); fps = 1 / std::max(1e-4, a);
        if (fixed) { quality = fixed == 1 ? 1 : 0.6; return; }
        if (a > 0.0235 && quality > 0.5) { quality = std::max(0.5, quality * 0.82); held = 20; } else if (a < 0.0185 && quality < 1 && held <= 0) quality = std::min(1.0, quality * 1.08);
    }
};

// One moment of the stage, copied out so it can be drawn while the app goes on. Drawing can take a while on a slow phone,
// and nobody should wait for it to press a pedal.
class Still {
public:
    std::vector<Item> items; Camera cam; Painter floor, over; double W = 1, lit = 0, reveal = 0; bool shows = false;
    double line() const { return lines; } double scale() const { return scales; } double ghost() const { return ghosts; }
    void take(const Stage& s) {
        if (s.covered) { floor.v.clear(); over.v.clear(); items.clear(); waves.clear(); shows = false; return; }
        cam = s.cam; floor = s.floor; over = s.over; W = s.W; lit = s.lit; reveal = s.reveal; lines = s.line(); scales = s.scale(); ghosts = s.ghost(); shows = s.model && s.reveal > 0.004; items.clear(); waves.clear(); if (!shows) return;
        for (const auto* list : {&s.model->items, &s.model->exhaustItems}) for (const auto& it : *list) if (!it->hide) { items.push_back(*it); if (it->wave) { waves.push_back(*it->wave); items.back().wave = &waves.back(); } }
    }
private:
    std::deque<Wave> waves; double lines = 1, scales = 1, ghosts = 0;
};

}  // namespace draw
