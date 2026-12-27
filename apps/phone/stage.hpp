// SPDX-License-Identifier: MIT
// The engine standing on its own rev counter: camera, floor and light, and what every part should be doing now.
// The same picture as web/public/js/stage.js, framed for a screen held in the hand: the camera finds the place
// from which this engine fills the space it is given, and the pipes come toward you. Change both together.
#pragma once
#include <chrono>
#include <deque>
#include "digits.hpp"
#include "model.hpp"
#include "place.hpp"

namespace draw {

namespace flag { enum { running = 1, limiter = 2, shifting = 4, slipping = 8, traction = 16, launch = 32, automatic = 64, tc = 128, cam2 = 256, tooFast = 512, tunnel = 1024, cranking = 2048 }; }

inline double niceTop(double red) { const double s = red > 12000 ? 2000 : red <= 2400 ? 250 : red <= 4800 ? 500 : 1000; return std::ceil(red * 1.06 / s) * s; }

// ---- flat shapes on the screen: the floor under the engine, and what lies over it -------------------------------
struct Corner { float x, y; uint8_t r, g, b, a; };                                // clip space, color times alpha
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
    // A strip between two rows of points, each step with its own color.
    void band(const std::vector<P2>& a, const std::vector<P2>& b, const std::vector<Ink>& c) {
        for (size_t k = 0; k + 1 < a.size(); ++k) {
            quad(a[k], a[k + 1], b[k + 1], b[k], c[k], c[k + 1], c[k + 1], c[k]);
            for (int side = 0; side < 2; ++side) { const auto& p = side ? b : a; const auto& q = side ? a : b; const P2 u = away(p[k], q[k]), w = away(p[k + 1], q[k + 1]); quad(p[k], p[k + 1], w, u, c[k], c[k + 1], c[k + 1].fade(0), c[k].fade(0)); }
        }
    }
    // Light pooling in an ellipse, from the middle out through three colors to nothing.
    void pool(P2 c, double rx, double ry, Ink in, Ink mid, Ink out) {
        const int n = 48; const auto at = [&](int k, double r) { const double a = k * TURN / n; return P2{c.x + std::cos(a) * rx * r, c.y + std::sin(a) * ry * r}; };
        const Ink half{(in.r + mid.r) / 2, (in.g + mid.g) / 2, (in.b + mid.b) / 2, in.a * 0.62 + mid.a * 0.38}, far{(mid.r + out.r) / 2, (mid.g + out.g) / 2, (mid.b + out.b) / 2, mid.a * 0.36};
        for (int k = 0; k < n; ++k) { tri(c, at(k, 0.26), at(k + 1, 0.26), in, half, half); quad(at(k, 0.26), at(k + 1, 0.26), at(k + 1, 0.55), at(k, 0.55), half, half, mid, mid); quad(at(k, 0.55), at(k + 1, 0.55), at(k + 1, 0.78), at(k, 0.78), mid, mid, far, far); quad(at(k, 0.78), at(k + 1, 0.78), at(k + 1, 1), at(k, 1), far, far, out, out); }
    }
    // A whole number, centered on a point.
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
    View view = View::Engine; double redline = 0, boost = 0; bool vents = false, calm = false, secret = false, saver = false, covered = false, lamp = false;      // lamp: a fast engine is slowed to what an eye can follow, as under a timing light
    // read by the app and the renderer
    double W = 1, H = 1, density = 1;                                                // the size of the picture in points, and how many pixels a point has
    double strobe = 1, glow = 0, heat = 0, load = 0, reveal = 1, revealTo = 1, lit = 0, explode = 0, fuel = 0, late = 0, quality = 1, fps = 0, deg = 0, top = 8000; int fixed = 0;
    double lively = 0;                                                               // above 0: the engine is being turned, or on its way to another place
    double turned = 0, speed = 0, flare = 0;                                         // how far it has turned in all, and how fast in degrees a second. flare: a pop in the exhaust
    double flash = 1, fresh = 1;                                                     // how much brighter than iron a flash is; how much of what turns is from this picture, 1 is all of it, less leaves a trace of the ones before
    enum { YAW, PITCH, AT_X, AT_Y, AT_Z, DIST, MID_X, MID_Y, LOW, RADIUS, FIRE, BORE, PLACES }; using Stand = std::array<double, PLACES>;      // where the camera stands, and the dial under what it looks at. FIRE: whether zooming in goes to it, BORE: how much of the space a cylinder takes from 1 away
    const Stand& stand() const { return want; }
    struct Lent { bool on = false, busy = false, still = false, steady = false, loose = false; double explode = 0, open = 0, glass = 0, dial = 1, flap = 0, angle = -1; Camera cam; } film;      // while the walk has it, see film.hpp. busy: a part is on its way, still: it doesn't rock on its mounts, steady: its fires don't flicker, loose: the picture turns by itself and slower than the engine, angle: where the crank is
    void resume(const Stand& s) { now = s; now[YAW] = std::remainder(now[YAW], TURN); now[PITCH] = clamp(now[PITCH], -0.95, 1.45); now[FIRE] = 0; lens = 1; aimed = true; }      // it goes on from there
    double scale() const { return std::min(density, 2.0) * quality; }
    bool stands() const { return moved < 1e-5; }
    double ghost() const { return (secret ? 0 : 1 - explode * 0.35) * (0.55 + 0.45 * lit); }

    void load3d(const EngineSpec& e, const std::vector<PipeSpec>& pipes, const Parts& parts, int cross) {
        spec = Look::of(e); model = std::make_unique<Model>(spec); engineAt = corners(model->items); fit(pipes, parts, cross, true); turnBy = {}; settling = gliding = aimed = false; still(); sparks.clear();
    }
    void fit(const std::vector<PipeSpec>& pipes, const Parts& parts, int cross, bool quiet) {
        if (!model) return;
        model->crossAt = cross; model->exhaust(pipes, parts); pipesAt = corners(model->exhaustItems); if (quiet) for (auto& it : model->exhaustItems) it->fresh = 0;
        boxes.clear();
    }
    // The screen, in points, and the part of it that is free for the engine. When it gets another size, as when a phone is turned, the engine starts from the
    // size and the place it had, and glides to its new one. Otherwise it would jump to half or twice its size.
    void size(double w, double h, double d, Rect free) {
        if (!(w > 1 && h > 1)) return;
        if (!told) cut(w, h);
        if (w != across || h != down) { if (aimed) { lens *= h / down; now[MID_X] *= nearer.x * across / w; now[MID_Y] *= nearer.y * down / h; } nearer = {1, 1}; }
        across = w; down = h; density = d; area = free;
    }
    // The next picture, in points. Its middle is the middle of the screen and the engine is as large on it, whatever its size. An Android phone that is turned
    // wants a new one before the screen has said its size, and an iPhone wants one that covers the screen both ways round while it turns.
    void canvas(double w, double h) { if (w != W || h != H) cut(w, h); told = true; }
    void look(View v) { view = v; back0 = {std::remainder(turnBy.yaw, TURN), turnBy.pitch, turnBy.zoom, 0}; settling = true; gliding = false; }
    void drag(double dx, double dy) {
        const double t = clock(), dt = clamp(t - dragged, 0.002, 0.1); if (t - dragged > 0.1) spin = 0; dragged = t; settling = gliding = false;
        turnBy.yaw -= dx * 0.0075; turnBy.pitch = clamp(turnBy.pitch + dy * 0.0055, -0.75, 0.95); spin = mix(spin, -dx * 0.0075 / dt, 0.4);
    }
    void fling() { gliding = clock() - dragged < 0.06; spin = clamp(spin, -9, 9); }   // it only runs on when the finger was still moving
    void pinch(double k) { settling = false; turnBy.zoom = clamp(turnBy.zoom / std::max(0.2, k), closest(), 1.7); }
    bool far() const { return view == View::Engine && turnBy.zoom > 0.8; }           // too far away to see into a cylinder
    void tilt(double x, double y) { lean = {x, y}; }
    // Too many pictures come late (rhythm.hpp): draw fewer pixels. A level that turned out too much is not tried again for a while, and then for longer.
    bool lighter() { if (fixed || covered || level + 1 == static_cast<int>(LEVELS.size())) return false; ceiling = level++; quality = LEVELS[level]; held = hold; hold = std::min(600.0, hold * 2); frames = slowOnes = 0; time = 0; return true; }
    void pop(int bank, double size) {
        if (!model) return;
        model->pop(bank, size); flare = std::min(1.0, flare + 0.35 + size * 0.3); if (calm) return;
        for (auto& t : model->tips) if (t.life >= 1 && sparks.size() < 160) for (int k = 0; k < 3 + static_cast<int>(size * 5); ++k) {
            const double a = chance() * TURN, r = std::sqrt(chance()) * 0.5, s = 1.2 + chance() * 2.6 * (0.6 + size); const V3 d = norm(t.y + t.x * (std::cos(a) * r) + t.z * (std::sin(a) * r)); sparks.push_back({V3{t.it->m[12], t.it->m[13], t.it->m[14]}, d * s, 0.35 + chance() * 0.5, 0.72 + chance() * 0.28});
        }
    }

    // The block rocks on its mounts, for t seconds of the engine's own time: in slow motion as slowly as everything else. It goes in steps of 8 ms, or a slow picture
    // would throw it off, and between two of them glides from one to the other. to: how far its torque leans it over; rough and lips: how hard an uneven idle and a cushion's lips knock on it.
    double sway(double t, double to, double rough, double lips) {
        constexpr double h = 0.008; for (rockIn -= t; rockIn <= 0; rockIn += h) { rockWas = rockTo; rockV += ((to - rockTo) * 180 - rockV * 14) * h + (chance() - 0.5) * (rough + lips); rockTo = clamp(rockTo + rockV * h, -0.12, 0.12); }
        return rock = mix(rockTo, rockWas, rockIn / h);
    }

    // One frame. s: the newest snapshot or null. pace: 1 normal, small in slow motion. age: seconds since the snapshot.
    void frame(double dt, const float* s, double pace, double age) {
        if (!model || across < 2 || down < 2 || W < 2 || H < 2) return;
        Model& m = *model; const double rpm = s ? s[snap::rpm] : 0, rps = rpm / 60 * pace, k = ease(dt, 10), cyc = s ? s[snap::cycle] : 720; const int flags = s ? static_cast<int>(s[snap::flags]) : 0; const bool on = flags & flag::running, slow = pace < 0.3;
        // The crank turns as fast as the simulation's. With the timing light on (a setting), only a few times a second, still in step with itself.
        const bool slowed = lamp && !slow && !film.on; const double seen = slowed ? follow(rps) : rps; strobe = seen > 0.1 ? rps / seen : 1; moved = seen * 360 * dt;
        // Its angle is the simulation's own. It is approached, not jumped to, so news that comes early or late does not shake it. In slow motion it hurries on to it, because waiting for it would look like an engine that stands still.
        if (s && !slowed && !film.loose) { const double back = slow ? cyc / 16 : cyc / 2, e = std::fmod((film.on && film.angle >= 0 ? film.angle : s[snap::crank] + rpm * 6 * pace * std::min(age, 0.05)) - deg - moved, cyc); moved = std::max(0.0, moved + (e > cyc - back ? e - cyc : e < -back ? e + cyc : e) * ease(dt, 6)); }
        deg = std::fmod(deg + moved, cyc * 6); turned += moved; speed = seen * 360; needle = s ? mix(needle, rpm, ease(dt, 38)) : 0;      // the needle glides between two snapshots
        spool += dt * (s ? whirl(rpm, s[snap::spool], s[snap::wheel], pace, slowed) : 0);
        load = mix(load, on ? std::max(0.08, clamp((s[snap::map] - 0.25) / (0.8 + boost))) : 0, k); heat = mix(heat, s ? clamp(s[snap::heat] * 0.95 + (on ? 0.06 : 0)) : 0, ease(dt, 1.6));
        const double torque = s ? clamp(s[snap::nm] / (spec.liters * 100 * (1 + boost)), -1, 1.4) : 0;
        sway(std::min(dt, 0.1) * pace, torque * 0.045, on ? 0.11 * (1 - clamp(rpm / 3000)) : 0, spec.flap && s ? 0.6 * s[snap::lips] : 0); if (calm || film.still) still();
        // The light over the engine comes up as it catches, and flickers with every compression while the starter turns it.
        lit = mix(lit, on ? 1 : rpm > 20 ? 0.35 + 0.35 * std::pow(std::fabs(std::sin(deg * RAD * 1.5)), 2) : 0, ease(dt, on ? 5 : 9));
        explode = film.on ? film.explode : clamp(explode + (view == View::Apart ? dt : -dt) / 1.1); reveal = mix(reveal, revealTo, ease(dt, 7)); flare = std::max(0.0, flare - dt * 5); aim(dt);
        Pose st; st.deg = deg; st.vents = vents; st.heat = heat; st.load = load; st.fuel = fuel; st.late = late; st.spool = spool; st.explode = explode; st.rock = rock; st.calm = calm || film.steady; st.open = film.open; st.close = film.glass; st.flap = film.flap; st.throttle = s ? s[snap::throttle] : 0; st.pulley = s && s[snap::pulley] > 0 ? s[snap::pulley] : 1; st.vent = s ? s[snap::vent] : 0; st.blow = s ? s[snap::spool] : 0;
        st.gas = s; st.pipe = s && slow && !film.loose ? s + snap::pipe : nullptr; st.by = moved; st.at = moments(dt); st.fresh = fresh;     // the simulation's own gas, and in slow motion its own waves
        m.update(st, std::min(dt, 0.05));
        double g = 0; for (double f : m.flash) g = std::max(g, f);
        glow = mix(glow, std::min(1.0, g), ease(dt, 22));
        floor.begin(W, H, 1 / density); over.begin(W, H, 1 / density);
        drawFloor(dt, needle, flags, s, pace); drawOver(dt, needle, flags);
        measure(dt);
    }

private:
    friend class Film; struct Shot { double yaw, pitch; }; std::optional<Shot> pointed; struct Spot { V3 p, out; }; std::vector<Spot> engineAt, pipesAt; struct Turn { double yaw = 0, pitch = 0, zoom = 1; }; struct Spark { V3 p, v; double life, heat; };
    Look spec; Turn turnBy; struct { double yaw = 0, pitch = 0, zoom = 1, t = 0; } back0; bool settling = false, gliding = false, aimed = false; double spin = 0, dragged = 0; P2 lean{0, 0}, leanNow{0, 0};
    Rect area; double across = 1, down = 1, lens = 1; P2 nearer{1, 1}; bool told = false;                // lens: how much wider the camera sees than FOV
    double rock = 0, rockTo = 0, rockWas = 0, rockV = 0, rockIn = 0, spool = 0, spooled = 0, moved = 0, dither = 0, edge = 0, road = 0, needle = 0, gone = 0; Stand now{}, want{}; std::array<double, 9> wanted{};
    std::vector<V3> boxes; View boxed = View::Engine; std::vector<Spark> sparks; double held = 0, hold = 20, time = 0; int frames = 0, slowOnes = 0, level = 0, ceiling = 0;
    static constexpr std::array<double, 4> LEVELS{1, 0.8, 0.64, 0.5}; static constexpr std::array<int, 4> MOMENTS{6, 4, 3, 2};        // how finely the picture is drawn, and how many moments it shows at most
    static constexpr double FOV = 27 * RAD, LEAST = 0.62, RIM = 1.20, UNDER = 16;             // LEAST: the smallest rev counter; RIM: where its numbers stand, from its middle; UNDER: the space kept below them

    // On a picture smaller than the screen the engine isn't as far from the middle, or it would be cut off.
    void cut(double w, double h) { W = w; H = h; nearer = {std::min(1.0, w / across), std::min(1.0, h / down)}; }
    void still() { rock = rockTo = rockWas = rockV = rockIn = 0; }
    static double ease(double dt, double rate) { return 1 - std::exp(-dt * rate); }
    static double follow(double v, double from = 2.2, double gain = 0.55) { return v < from ? v : from + gain * std::log(v / from); }                       // the real speed while it is low, and above that ever less of it
    // How fast a turbo's wheel turns, in radians a second: 250 to 2,400 turns, as in core/engine.hpp. Under the timing light, slow enough to be seen turning.
    static double whirl(double rpm, double spool, double turns, double pace, bool lamp) { return lamp ? 3 + 1.4 * std::log(std::max(1.0, (2 + 40 * spool) / 3)) : TURN * std::max(250 * clamp(rpm / 500), turns) * pace; }
    static double clock() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    static double chance() { static uint32_t s = 0x9E3779B9u; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s * (1.0 / 4294967296.0); }

    // At speed the crank turns more than once from one picture to the next. So the picture is made of several moments, as a camera with its shutter
    // open makes it. Here they are, as parts of the way the crank came since the last picture; 1 is where it is now.
    std::vector<double> moments(double dt) {
        const double by = moved, t = std::max(dt, 1e-3), fast = by / t / 360, blur = model->wheels.empty() ? 0 : spool - spooled; const int finest = MOMENTS[fixed ? (fixed == 1 ? 0 : 2) : level], most = std::max(2, static_cast<int>(std::ceil(finest * clamp(t * 60, 0.5, 1)))), n = std::max(1, std::min(most, static_cast<int>(std::ceil(std::max(by / 26, std::min(blur * 4, 3.0)))))); spooled = spool;
        // Steps too wide to look smooth never fall on the same places twice.
        double off = 0; if (by / n > 20) off = dither = std::fmod(dither + 0.618034, 1); std::vector<double> at; for (int k = 0; k < n; ++k) at.push_back((k + 1 - off) / n);
        // An eye sees the last thirtieth of a second as one, unless you turn the engine meanwhile. In a calm picture the light hardly flickers at any speed.
        const double eye = calm || film.steady ? 0.16 * smooth((fast - 2) / 6) : 0.034 * smooth((fast - 14) / 40);
        fresh = eye > 0 ? std::max(1 - std::exp(-t / eye), clamp(gone * 40)) : 1;
        // A flash is far brighter than a screen can show. So the shorter it is, the more it counts, and the cylinders glow at any speed.
        model->gain = flash = n > 1 ? clamp(by / 18 * (0.5 + 0.5 / fresh), 1, 9) : 1; return at;
    }

    // Where to stand. On a tall screen you look down on the engine from behind, so the pipes and their flames come toward you.
    Shot shot() const {
        if (pointed) return *pointed;
        const bool tall = area.h > area.w * 0.86, rotary = spec.kind == Kind::Rotary;
        switch (view) {
            case View::Exhaust: return tall ? Shot{1.05, 0.32} : Shot{0.50, 0.30};
            case View::Apart: return tall ? Shot{1.08, 0.34} : Shot{-0.62, 0.26};
            case View::Cover: return {0.72, 0.34};
            default: return rotary ? (tall ? Shot{0.86, 0.42} : Shot{0.80, 0.26}) : tall ? Shot{0.96, 0.50} : Shot{0.62, 0.32};
        }
    }
    // The corners of every part's box as it was built, and which way the part goes when the engine is taken apart. A propeller may reach over the edge.
    static std::vector<Spot> corners(const std::vector<std::unique_ptr<Item>>& items) {
        std::vector<Spot> to;
        for (auto& it : items) {
            const auto& b = it->mesh->box; if (it->layer == Layer::Glow || it->layer == Layer::Gas || std::string_view(it->name) == "prop" || b[0] > b[3]) continue;
            for (int c = 0; c < 8; ++c) { const V3 p{b[c & 1 ? 3 : 0], b[c & 2 ? 4 : 1], b[c & 4 ? 5 : 2]}; const M4& h = it->home; to.push_back({V3{h[0] * p.x + h[4] * p.y + h[8] * p.z + h[12], h[1] * p.x + h[5] * p.y + h[9] * p.z + h[13], h[2] * p.x + h[6] * p.y + h[10] * p.z + h[14]}, it->out}); }
        }
        return to;
    }
    void collect() {
        boxes.clear(); boxed = view; const double e = view == View::Apart ? 1 : 0; for (const auto* l : {&engineAt, &pipesAt}) for (const Spot& s : *l) boxes.push_back(s.p + s.out * e);
        if (view == View::Exhaust) for (const auto& t : model->tips) boxes.push_back(t.p + t.y * 0.7);                                                   // and room for a flame at the end of each pipe
    }

    // The place from which the engine fills the free space, with room for a small rev counter on the floor in front of it, and how wide that can be. Worked out once for each view, engine and screen.
    void solve(Rect a) {
        const Shot s = shot(); const bool dial = view != View::Apart && !secret, first = dial && view != View::Exhaust; const double tan = std::tan(FOV / 2), px2 = tan * 2 / down, fillX = a.w * px2 * (first ? 0.88 : 0.94), fillY = a.h * px2 * (first ? 0.80 : 0.90);
        const double cp = std::cos(s.pitch), sp = std::sin(s.pitch); const V3 back{std::sin(s.yaw) * cp, sp, std::cos(s.yaw) * cp}, right = norm(cross(Y, back)), up = cross(back, right);
        const auto dot = [](V3 m, V3 n) { return m.x * n.x + m.y * n.y + m.z * n.z; }; std::vector<V3> p; p.reserve(boxes.size()); V3 lo{1e9, 1e9, 1e9}, hi{-1e9, -1e9, -1e9};
        for (V3 b : boxes) { const V3 q{dot(b, right), dot(b, up), dot(b, back)}; p.push_back(q); for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], q[k]); hi[k] = std::max(hi[k], q[k]); } }
        // The dial lies on the floor right below the point you look at, so it stays in the middle however you turn. Seen from t away, foot is how far down its front reaches at its smallest, and side how far out.
        const double low = std::min(-0.50, model->low - 0.06), ring = LEAST * RIM, wide = (a.w / 2 - (niceTop(redline > 0 ? redline : spec.redline) <= 5000 ? 34 : 14)) * px2, whole = (a.h - UNDER - 4) * px2; V3 mid = p.empty() ? V3{} : (lo + hi) * 0.5; double d = 5;
        const auto drop = [&] { return low - cp * mid.y - sp * mid.z; }; const auto foot = [&](double t) { return (drop() * cp - ring * sp) / (t - drop() * sp - ring * cp); }; const auto side = [&](double t) { return ring / (t - drop() * sp); };
        for (int turn = 0; turn < 3; ++turn) {                                       // each time from a better middle
            double near = dial ? 1.2 : 0.5, far = 30, cx = 0, cy = 0;
            for (int k = 0; k < 20; ++k) {
                const double t = (near + far) / 2; double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
                for (V3 q : p) { const double z = t - (q.z - mid.z); if (z < 0.3) { x0 = -1e9; x1 = 1e9; break; } const double u = (q.x - mid.x) / z, v = (q.y - mid.y) / z; x0 = std::min(x0, u); x1 = std::max(x1, u); y0 = std::min(y0, v); y1 = std::max(y1, v); }
                if (x1 - x0 < fillX && y1 - y0 < fillY && (!dial || (y1 - foot(t) < whole && side(t) < wide))) far = t; else near = t;
                cx = (x0 + x1) / 2; cy = (y0 + y1) / 2;
            }
            d = far; if (std::fabs(cx) < 10) { mid.x += cx * d; mid.y += cy * d; }
        }
        const V3 at = right * mid.x + up * mid.y + back * mid.z; const double sx = (a.x + a.w / 2) / across * 2 - 1, end = 1 - (a.y + a.h - UNDER) / down * 2; double sy = 1 - (a.y + a.h * (first ? 0.46 : 0.5)) / down * 2; if (dial) sy = std::max(sy, end - foot(d) / tan);
        // It is as wide as the space allows, whatever the engine.
        const Camera c = camera(at, s.yaw, s.pitch, d, FOV, across / down, sx, sy); const double most = wide / tan * down / across; double r0 = LEAST, r1 = 1.5;
        for (int k = 0; k < 12; ++k) { const double r = (r0 + r1) / 2; bool ok = true; for (int j = 0; j < 24 && ok; ++j) { const double t = j / 24.0 * TURN; const Seen e = project(c.vp, {at.x + std::cos(t) * r * RIM, low, at.z + std::sin(t) * r * RIM}); ok = e.w > 0.2 && std::fabs(e.x - sx) < most && e.y > end; } if (ok) r0 = r; else r1 = r; }
        want = {s.yaw, s.pitch, at.x, at.y, at.z, d, sx, sy, low, r0, first && view == View::Engine ? 1.0 : 0.0, model->B / (std::min(a.w, a.h) * px2)};
    }
    // How far you can zoom in: until a cylinder fills the space, but not into the engine. A rotor is as large as that already.
    double closest() const { return want[FIRE] > 0 && spec.kind != Kind::Rotary ? std::min(0.38, std::max(1.05, want[BORE] * 1.25) / want[DIST]) : 0.38; }
    // Zooming in goes to the fire: to the middle of the cylinders, and of those most of all to the ones that face you.
    V3 fire(V3 b) const { V3 p{}; double sum = 0; for (V3 f : model->fires) { const double w = std::exp(2.5 * (f.x * b.x + f.y * b.y + f.z * b.z)); p = p + f * w; sum += w; } return p * (1 / sum); }
    void aim(double dt) {
        const M4 was = cam.vp; if (film.on) cam = film.cam; else roam(dt);              // the walk has the camera: film.hpp
        // How far that takes the picture. While it is turned, or on its way, you see every picture the display can show (rhythm.hpp); an engine that only runs is blurred as it moves.
        gone = 0; for (int k = 0; k < 16; ++k) gone = std::max(gone, std::fabs(static_cast<double>(cam.vp[k]) - was[k])); lively = gone > 0.5 * dt || (explode > 0 && explode < 1) || film.busy ? 0.3 : std::max(0.0, lively - dt);
    }
    void roam(double dt) {
        const Rect a = area.w > 1 ? area : Rect{0, 0, across, down}; const std::array<double, 9> key{a.x, a.y, a.w, a.h, across, down, static_cast<double>(view), secret ? 1.0 : 0.0, redline};
        if (boxes.empty() || boxed != view) { collect(); wanted = {}; } if (key != wanted) { solve(a); wanted = key; }
        const double q = ease(dt, 4.2), far = mix(lens * now[DIST], want[DIST], q); if (aimed) for (int k = 0; k < PLACES; ++k) now[k] = mix(now[k], want[k], q); else now = want;
        lens = aimed ? far / now[DIST] : 1; aimed = true;                            // eased this way, the engine only grows or only shrinks
        if (settling) { back0.t = std::min(1.0, back0.t + dt * 1.6); const double f = smooth(back0.t); turnBy = {mix(back0.yaw, 0, f), mix(back0.pitch, 0, f), mix(back0.zoom, 1, f)}; if (back0.t >= 1) settling = false; }
        if (gliding) { turnBy.yaw += spin * dt; spin *= std::exp(-dt * 3.2); if (std::fabs(spin) < 0.02) gliding = false; }
        leanNow = {mix(leanNow.x, lean.x, ease(dt, 6)), mix(leanNow.y, lean.y, ease(dt, 6))};
        if (turnBy.zoom < closest()) turnBy.zoom = mix(turnBy.zoom, closest(), q);
        const double yaw = now[YAW] + turnBy.yaw + leanNow.x, pitch = clamp(now[PITCH] + turnBy.pitch + leanNow.y, -0.05, 1.45), near = now[FIRE] * smooth((1 - turnBy.zoom) / 0.45); const V3 f = fire({std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)});
        cam = camera({mix(now[AT_X], f.x, near), mix(now[AT_Y], f.y, near), mix(now[AT_Z], f.z, near)}, yaw, pitch, now[DIST] * turnBy.zoom,
            2 * std::atan(std::tan(FOV / 2) * lens * H / down), W / H, now[MID_X] * nearer.x * across / W, now[MID_Y] * nearer.y * down / H);
    }

    // The rev counter lies on the floor under the engine and always faces you.
    void drawFloor(double dt, double rpm, int flags, const float* s, double pace) {
        const double right = std::atan2(cam.right.z, cam.right.x), R = now[RADIUS], mx = now[AT_X], mz = now[AT_Z], low = now[LOW]; Painter& x = floor;
        const auto ground = [&](double gx, double gz) { const Seen p = project(cam.vp, {gx, low, gz}); return P2{(p.x * 0.5 + 0.5) * W, (0.5 - p.y * 0.5) * H}; };
        const auto at = [&](double r, double a) { return ground(mx + std::cos(right + a) * r, mz + std::sin(right + a) * r); };               // 0: screen right, 90 degrees: toward you
        // light from the engine pooling on the floor. Close up, its near side would come behind you, and the dial's too. Both fade before that
        const P2 mid = at(0, 0); const double depth = project(cam.vp, {mx, low, mz}).w, ahead = clamp((depth - R * RIM * std::hypot(cam.back.x, cam.back.z) - 0.25) * 2), g = glow * 0.35 + heat * 0.28, on = (0.45 + 0.55 * lit) * ahead * film.dial, half = std::fabs(at(R, 0).x - at(R, PI).x) / 2, rad = half * 1.32, squash = std::max(0.30, std::fabs(cam.back.y) * 0.95);
        if (ahead > 0) x.pool(mid, rad, rad * squash, rgb(70 + 150 * g, 80 + 40 * g, 86 - 30 * g, (0.24 + g * 0.36) * on), rgb(50 + 90 * g, 60 + 10 * g, 66, (0.12 + g * 0.10) * on), rgb(20, 26, 28, 0));

        // The road under a moving car. Its marks are drawn as long as the way they have come since the last picture, and that much fainter.
        const double gap = 2.6, v = s ? s[snap::kmh] / 3.6 * pace * 2.4 : 0, fast = clamp(v / 24), way = (lamp && !film.on && pace >= 0.3 ? follow(v, 3, 1.7) : v) * dt, l = 0.35 + 1.1 * fast, m = std::min(l, way), tail = mix(0.15, 1, clamp(way / gap)); const bool whole = way >= gap; const double span = whole ? 6 * gap : l + way; road = std::fmod(road + way, 6 * gap);
        if (fast > 0.01 && !secret && !calm) for (int lane = -5; lane <= 5; ++lane) for (int k = 0; k < (whole ? 1 : 6); ++k) {
            if (!lane) continue;
            const double z = lane * 0.62 + (lane > 0 ? -0.1 : 0.1), wide = 0.016 + 0.004 * std::abs(lane), x1 = whole ? mx + 3 * gap : std::fmod(road + k * gap + lane * 1.37 + 60 * gap, 6 * gap) - 3 * gap + mx + l, x0 = x1 - span; bool clear = true; std::vector<P2> p, q; std::vector<Ink> c;
            const auto put = [&](double at, double a) { for (int side : {-1, 1}) { if (project(cam.vp, {at, low, z + side * wide}).w < 0.4) clear = false; (side < 0 ? p : q).push_back(ground(at, z + side * wide)); } c.push_back(rgb(212, 218, 219, 0.34 * fast * std::exp(-((at - mx) * (at - mx) + z * z) / 11) * a)); };
            const auto run = [&](double a, double b, double from, double to) { const int N = static_cast<int>(std::ceil((b - a) / 0.9)); for (int j = 1; j <= N; ++j) { const double u = static_cast<double>(j) / N, at = mix(a, b, u); put(at, mix(from, to, u) * mix(tail, 1, (at - x0) / span)); } };        // from a to b, as bright as from there and to here
            if (whole) { put(x0, l / gap); run(x0, x1, l / gap, l / gap); } else { const double e = m / std::max(way, 1e-6); const bool soft = way > 0.02; put(x0, soft ? 0 : tail); if (soft) run(x0, x0 + m, 0, e); run(x0 + (soft ? m : 0), x1 - (soft ? m : 0), e, e); if (soft) run(x1 - m, x1, e, 0); }
            if (clear) x.band(p, q, c);
        }
        const double show = secret ? 0 : clamp(1.4 - explode * 2.4) * ahead * film.dial; if (show <= 0) return;                                             // it leaves while the engine is taken apart

        const double a0 = 206 * RAD, a1 = -26 * RAD, red = redline > 0 ? redline : spec.redline; top = niceTop(red); const double f = clamp(rpm / top, 0, 1.02), dim = (0.72 + 0.28 * lit) * show; const bool lim = flags & flag::limiter;
        const auto ang = [&](double t) { return a0 + (a1 - a0) * t; };
        const auto arc = [&](double r0, double r1, double f0, double f1, const std::function<Ink(double)>& c) {
            const int n = std::max(2, static_cast<int>(std::ceil(std::fabs(f1 - f0) * 90))); std::vector<P2> p, q; std::vector<Ink> i; for (int k = 0; k <= n; ++k) { const double t = mix(f0, f1, static_cast<double>(k) / n), a = ang(t); p.push_back(at(r0, a)); q.push_back(at(r1, a)); i.push_back(c(t)); } x.band(p, q, i); };
        arc(R * 0.955, R, 0, 1, [&](double) { return rgb(150, 170, 176, 0.13 * show); });
        arc(R * 0.955, R, red / top, 1, [&](double) { return rgb(214, 66, 34, 0.55 * dim); });
        if (f > 0.002) arc(R * 0.955, R, 0, f, [&](double t) { const double u = t * top / red; return ink(heatOf(lim ? 0.95 : 0.24 + 0.68 * std::pow(u, 1.4)), std::min(1.0, 0.55 + 0.45 * u) * show); });
        const double step = top > 12000 ? 2000 : top <= 2600 ? 250 : top <= 5000 ? 500 : 1000, minor = step / 5; const int every = half < 26 ? 4 : half < 48 ? 2 : 1;
        for (int j = 0; j * minor <= top + 1; ++j) {
            const double r = j * minor, a = ang(r / top); const bool major = j % 5 == 0, hot = r >= red - 1, past = r <= rpm; const Ink c = hot ? rgb(226, 84, 44, 0.95 * dim) : past ? rgb(238, 235, 226, 0.95 * show) : rgb(168, 182, 186, 0.5 * show);
            const P2 from = at(R * 1.025, a), to = at(R * (major ? 1.10 : 1.06), a); x.line(from, to, major ? 2 : 1, c, c); if (!major || j / 5 % every) continue;
            // Its number stands just past the line, by its own size, so the two never touch however small or flat the dial is. On a very small one only some have a number.
            const double l = std::max(1e-6, std::hypot(to.x - from.x, to.y - from.y)), dx = (to.x - from.x) / l, dy = (to.y - from.y) / l, w = project(cam.vp, {mx + std::cos(right + a) * R * 1.10, low, mz + std::sin(right + a) * R * 1.10}).w; const int says = static_cast<int>(top <= 5000 ? r : r / 1000);
            const double size = clamp(6 + half * 0.066, 10, 30) * depth / std::max(w, 0.2), far = 3 + half * (0.016 + 0.024 * std::fabs(dx)) + size * (std::fabs(dx) * std::to_string(says).size() * 0.22 + std::fabs(dy) * 0.36);
            x.number(says, {to.x + dx * far, to.y + dy * far}, size, hot ? rgb(232, 92, 50, dim) : past ? rgb(238, 235, 226, show) : rgb(168, 182, 186, 0.75 * show));
        }
        // the needle: a beam across the floor
        const double a = ang(f); const P2 p = at(R * 0.42, a), q = at(R * 1.08, a); const Ink h = ink(heatOf(lim ? 1 : 0.5 + 0.45 * (rpm / red)), show), none = rgb(255, 140, 60, 0);
        x.line(p, q, 9, none, h.fade(0.20)); x.line(p, q, 2.6, none, h);
        if (s && spec.camRpm > 0) { const double t = ang(spec.camRpm / top); const Ink c = flags & flag::cam2 ? Ink{0.56, 0.80, 0.90, show} : rgb(143, 195, 217, 0.45 * show); x.line(at(R * 0.93, t), at(R * 0.88, t), 3, c, c); }
    }
    static V3 heatOf(double t) { return draw::heat(t); }

    // Sparks from the tips, and heat creeping in from the edges of the screen when the engine is near its limit.
    void drawOver(double dt, double rpm, int flags) {
        // Zoomed in, the engine runs on behind the words and the instruments. There it fades into the floor, or they couldn't be read on it.
        // They stand on the screen, whose middle is the picture's.
        const double dark = film.on ? 0.94 : 0.84 * reveal * smooth((0.9 - turnBy.zoom) / 0.4);
        if (dark > 0.01) {
            const Rect a = area.w > 1 ? area : Rect{0, 0, across, down}; const Ink c = rgb(15, 19, 21, dark), z = c.fade(0); const double top = a.y + (H - down) / 2, y = top + a.h; const auto strip = [&](double from, double to, Ink p, Ink q) { over.quad({0, from}, {W, from}, {W, to}, {0, to}, p, p, q, q); };
            strip(0, std::max(0.0, top - 44), c, c); strip(std::max(0.0, top - 44), top + 36, c, z); strip(y - 52, std::min(H, y + 40), z, c); strip(std::min(H, y + 40), H, c, c);
            if (film.on) for (const double d : {1.0, -1.0}) { const double e = a.x + (W - across) / 2 + (d > 0 ? 0 : a.w), far = d > 0 ? 0 : W, i = e + d * 30, o = e - d * 6; if ((e - far) * d < 8) continue; over.quad({far, 0}, {o, 0}, {o, H}, {far, H}, c, c, c, c); over.quad({o, 0}, {i, 0}, {i, H}, {o, H}, c, z, z, c); }      // beside it as well, in the walk
        }
        for (auto& q : sparks) { q.life -= dt * 1.5; q.v = q.v * std::exp(-dt * 1.7); q.v.y -= 2.6 * dt; q.p = q.p + q.v * dt; if (q.p.y < now[LOW]) { q.p.y = now[LOW]; q.v.y *= -0.35; } }
        sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& q) { return q.life <= 0; }), sparks.end());
        for (auto& q : sparks) { const Seen a = project(cam.vp, q.p), b = project(cam.vp, mad(q.p, q.v, -0.022)); if (a.w < 0.3 || b.w < 0.3) continue; const auto at = [&](const Seen& e) { return P2{(e.x * 0.5 + 0.5) * W, (0.5 - e.y * 0.5) * H}; }; const double k = clamp(q.life * 2.2); over.line(at(b), at(a), 1.9, ink(heatOf(q.heat * k), 0), ink(heatOf(q.heat * (0.55 + 0.45 * k)), k * reveal)); }
        const double red = redline > 0 ? redline : spec.redline, near = smooth((rpm / std::max(1.0, red) - 0.86) / 0.14); edge = mix(edge, secret || calm ? 0 : clamp(near * 0.40 + (flags & flag::limiter ? 0.30 : 0) + flare * 0.30), ease(dt, 16)); if (edge < 0.01) return;
        const double k = edge, d = std::min(W, H) * (0.07 + 0.09 * k); const Ink c = ink(heatOf(0.40 + 0.24 * k), k * 0.40), m = c.fade(0.30), z = c.fade(0);
        const auto side = [&](P2 a, P2 b, P2 in) { const auto to = [&](P2 p, double t) { return P2{p.x + in.x * d * t, p.y + in.y * d * t}; }; over.quad(a, b, to(b, 0.3), to(a, 0.3), c, c, m, m); over.quad(to(a, 0.3), to(b, 0.3), to(b, 1), to(a, 1), m, m, z, z); };
        side({0, 0}, {0, H}, {1, 0}); side({W, 0}, {W, H}, {-1, 0}); side({0, H}, {W, H}, {0, -1});
    }

    // How many pictures a second, and more detail again after a second without a late one.
    void measure(double dt) {
        if (covered) { frames = slowOnes = 0; time = 0; return; }
        ++frames; time += dt; if (dt > 0.0225) ++slowOnes; held = std::max(0.0, held - dt); if (frames < 60) return; if (slowOnes < 2 && level > 0 && (level - 1 > ceiling || held <= 0)) --level; fps = frames / time; frames = slowOnes = 0; time = 0;
        quality = fixed == 1 ? 1 : fixed ? 0.5 : LEVELS[level];
    }
};

// The stage at one time, copied out so it can be drawn while the app goes on. Drawing can take a while on a slow phone,
// and nobody should wait for it to press a pedal.
class Still {
public:
    // What to draw, and what of it moves while the picture lasts, at each of its moments (Stage::moments). A picture of one moment has it all in items.
    std::vector<Item> items; std::vector<std::vector<Item>> quick; int moments = 1; double flash = 1, fresh = 1;
    Camera cam; Painter floor, over; double W = 1, H = 1, lit = 0, reveal = 0; bool shows = false, stands = false;      // stands: the engine doesn't turn
    double scale() const { return scales; } double ghost() const { return ghosts; }
    void take(Stage& s) {
        items.clear(); waves.clear(); moments = 1; W = s.W; H = s.H; stands = s.stands(); if (s.covered) { floor.v.clear(); over.v.clear(); shows = false; return; }
        cam = s.cam; floor = s.floor; over = s.over; lit = s.lit; reveal = s.reveal; scales = s.scale(); ghosts = s.ghost(); flash = s.flash; fresh = s.fresh; shows = s.model && s.reveal > 0.004; if (!shows) return;
        Model& m = *s.model; const auto each = [&](const auto& f) { for (const auto* list : {&m.items, &m.exhaustItems}) for (const auto& it : *list) f(*it); }; int solids = 0, shells = 0; moments = std::max(1, static_cast<int>(m.at.size()));
        // An outline goes where one number meets another. A part keeps its number through all the moments.
        each([&](Item& it) {
            if (it.hide) return;
            if (it.layer == Layer::Solid || it.layer == Layer::Shell) { int& n = it.layer == Layer::Shell ? shells : solids; it.id = n = n % 250 + 1; }
            if (moments > 1 && it.quick) return;
            keep(it); });
        if (moments == 1) { sums.clear(); return; }
        if (static_cast<int>(quick.size()) < moments) quick.resize(moments);
        size_t n = 0; for (int k = 0; k < moments; ++k) {                         // the solid parts first, which are the same at every moment
            m.pose(k); auto& q = quick[k]; q.clear(); each([&](Item& it) { if (it.quick && !it.hide && it.layer == Layer::Solid) q.push_back(it); }); n = q.size(); each([&](Item& it) { if (it.quick && !it.hide && it.layer != Layer::Solid) q.push_back(it); });
        }
        // A part that doesn't move while the picture lasts is drawn once and not at every moment: a valve that is shut, its spring, a spark plug. It gets the light of
        // all the moments, and as much of the pictures before as those do.
        if (sums.size() != n) sums.assign(n, {});
        std::vector<char> moves(n);
        for (size_t i = 0; i < n; ++i) {
            auto& sum = sums[i]; const auto part = static_cast<float>(fresh / moments); for (int j : {0, 1, 2, 8}) sum[j] *= static_cast<float>(1 - fresh);
            for (int k = 0; k < moments; ++k) {
                const Item& it = quick[k][i]; for (int j = 0; j < 16 && !moves[i]; ++j) moves[i] = std::fabs(it.m[j] - quick[0][i].m[j]) > 4e-4f; if (!it.lamp || !(it.g[3] > 0)) continue;
                const float g = part * static_cast<float>(1 + (flash - 1) * std::min(1.0f, it.g[7])); for (int j = 3; j < 8; ++j) sum[j] = it.g[j]; for (int j = 0; j < 3; ++j) sum[j] += it.g[j] * g; sum[8] += it.g[8] * part;
            }
            if (!moves[i]) { keep(quick[moments - 1][i]); if (items.back().lamp) std::copy(sum.begin(), sum.end(), items.back().g.begin()); }
        }
        for (int k = 0; k < moments; ++k) { size_t i = 0; auto& q = quick[k]; q.erase(std::remove_if(q.begin(), q.begin() + static_cast<std::ptrdiff_t>(n), [&](const Item&) { return !moves[i++]; }), q.begin() + static_cast<std::ptrdiff_t>(n)); }
    }
    // Becomes the last one that was drawn, and what that was can be filled again. The waves of its pipes go with it.
    void drawn(Still& last) { std::swap(*this, last); std::swap(sums, last.sums); }
    // An engine that stands still looks the same in every picture. Then the last one stays, which costs nothing. Everything this picture is made of is compared with what that one was made of,
    // to a part of a pixel, so whatever moves, cools or fades is drawn, and nobody has to say so here.
    bool same(const Still& b) const {
        const auto near = [](double x, double y) { return std::fabs(x - y) < 1e-3; }; const auto all = [&](const auto& x, const auto& y) { return std::equal(x.begin(), x.end(), y.begin(), y.end(), near); };
        const auto ink = [&](const Painter& x, const Painter& y) { return std::equal(x.v.begin(), x.v.end(), y.v.begin(), y.v.end(), [&](const Corner& p, const Corner& q) { return near(p.x, q.x) && near(p.y, q.y) && std::abs(p.r - q.r) + std::abs(p.g - q.g) + std::abs(p.b - q.b) + std::abs(p.a - q.a) == 0; }); };
        return stands && b.stands && moments == 1 && b.moments == 1 && near(W, b.W) && near(H, b.H) && shows == b.shows && near(lit, b.lit) && near(reveal, b.reveal) && near(scales, b.scales) && near(ghosts, b.ghosts) && all(cam.vp, b.cam.vp) && ink(floor, b.floor) && ink(over, b.over)
            && std::equal(items.begin(), items.end(), b.items.begin(), b.items.end(), [&](const Item& x, const Item& y) { return x.mesh == y.mesh && x.layer == y.layer && all(x.m, y.m) && near(x.color.x, y.color.x) && near(x.color.y, y.color.y) && near(x.color.z, y.color.z) && near(x.hot0, y.hot0) && near(x.hot1, y.hot1) && near(x.soft, y.soft) && all(x.g, y.g) && !x.wave == !y.wave && (!x.wave || all(*x.wave, *y.wave)); });
    }
    Place::Reach reach() const { const auto r = Place::reach(items, cam.vp); return moments > 1 ? Place::reach(quick[moments - 1], cam.vp, r) : r; }
private:
    std::deque<Wave> waves; std::vector<std::array<float, 12>> sums; double scales = 1, ghosts = 0;                    // sums: the light on each part that can move
    void keep(const Item& it) { items.push_back(it); if (it.wave) { waves.push_back(*it.wave); items.back().wave = &waves.back(); } }
};

}  // namespace draw
