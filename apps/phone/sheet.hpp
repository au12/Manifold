// SPDX-License-Identifier: MIT
// The instruments as drawing orders: firing order, cylinder pressure, spectrum, fingerprint, exhaust strip, dyno
// sheet and the small emblem of each engine. Swift and Kotlin only play the orders back on their own canvas, so a
// curve is worked out once. After web/public/js/panels.js. Change both together.
#pragma once
#include <complex>
#include <deque>
#include "stage.hpp"

namespace draw {

// Orders, all numbers floats:  1 line  [1, width, r,g,b,a, n, x,y...]   2 shape [2, 0, r,g,b,a, n, x,y...]
//                              3 box   [3, x,y,w,h, r,g,b,a]            4 words [4, x,y, size, align, r,g,b,a, n, letters...]
//                              5 glow  [5, x,y,r, r,g,b,a]: gone at its edge  6 disc  [6, x,y,r, r,g,b,a]
//                              7 disc  [7, x,y,r, n, (t, r,g,b,a)...]: n colours, from the middle (t 0) to the edge (1)
// align: -1 left of x, 0 centred on it, 1 right of it; 2 centred too, in the narrow bold letters of a number plate.
class Sheet {
public:
    std::vector<float> v; double w = 0, h = 0;
    void begin(double W, double H) { v.clear(); w = W; h = H; }
    void line(const std::vector<P2>& p, double width, Ink c) { path(1, p, width, c); }
    void shape(const std::vector<P2>& p, Ink c) { path(2, p, 0, c); }
    void dot(P2 m, double r, Ink c) { std::vector<P2> p; for (int k = 0; k < 16; ++k) p.push_back({m.x + std::cos(k * TURN / 16) * r, m.y + std::sin(k * TURN / 16) * r}); shape(p, c); }
    void box(double x, double y, double W, double H, Ink c) { add({3, x, y, W, H, c.r, c.g, c.b, c.a}); }
    struct Stop { double t; Ink c; };
    void disc(P2 m, double r, Ink c) { add({6, m.x, m.y, r, c.r, c.g, c.b, c.a}); }
    void disc(P2 m, double r, std::initializer_list<Stop> stops) { add({7, m.x, m.y, r, static_cast<double>(stops.size())}); for (const Stop& s : stops) add({s.t, s.c.r, s.c.g, s.c.b, s.c.a}); }
    void words(const std::string& t, double x, double y, double size, int align, Ink c) { add({4, x, y, size, static_cast<double>(align), c.r, c.g, c.b, c.a, static_cast<double>(t.size())}); for (unsigned char q : t) v.push_back(q); }
private:
    void add(std::initializer_list<double> l) { for (double d : l) v.push_back(static_cast<float>(d)); }
    void path(int op, const std::vector<P2>& p, double width, Ink c) { if (p.size() < 2) return; add({static_cast<double>(op), width, c.r, c.g, c.b, c.a, static_cast<double>(p.size())}); for (P2 q : p) { v.push_back(static_cast<float>(q.x)); v.push_back(static_cast<float>(q.y)); } }
};

constexpr Ink QUIET{0.545, 0.608, 0.627, 1}, RULE{0.47, 0.55, 0.57, 0.28};
inline Ink hot(double t, double a = 1) { return ink(heat(t), a); }
inline double cycleOf(const EngineSpec& e) { return e.kind == Kind::TwoStroke ? 360 : e.kind == Kind::Rotary ? 1080 : 720; }
inline double perTurn(const EngineSpec& e) { const double n = static_cast<double>(e.cyl.size()); return e.kind == Kind::TwoStroke ? 1 : e.kind == Kind::Rotary ? n / 3 : n / 2; }
inline std::string noteOf(double hz) { static const char* N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}; if (hz < 16) return ""; const int n = static_cast<int>(std::lround(12 * std::log2(hz / 440) + 69)); return std::string(N[((n % 12) + 12) % 12]) + std::to_string(static_cast<int>(std::floor(n / 12.0)) - 1); }

// How long an eye still sees what was there, in seconds. What moves too fast to follow is drawn as the trace it leaves for that long.
constexpr double EYE = 0.020;

// ---- the firing order -------------------------------------------------------------------------------------------------
// The cylinders seen from above, where they stand in the engine. Each lights up as it burns, and for as long as it has its turn a spark
// runs from it to the one that fires next. The angle is that of the engine in the picture, so both show the same thing at the same
// moment. What the simulation reports decides how a cylinder burned: well, late, or not at all.
class Order {
public:
    // News from the simulation: this cylinder fired well (0), late (1) or had no spark (2), at a moment of the simulation's own.
    void fired(int cyl, int kind, double at) { if (cyl >= static_cast<int>(last.size())) last.resize(cyl + 1); last[cyl] = {at, kind, true}; }
    // turned: the angle of the crank in the picture; speed: how fast it turns there, in degrees a second.
    void draw(Sheet& x, const EngineSpec& e, const float* s, double turned, double speed, double load) {
        if (spec != &e || w != x.w || h != x.h) plan(e, x.w, x.h);
        const double T = turn, k = clamp(r / 19, 0.6, 1.5), v = std::max(speed, 1.0), even = clamp(2 - T / v / 0.02), glow = T / v / 0.075;      // even: at high revs an eye only sees the mean
        for (Bore& c : R) {
            c.kind = burned(c, s); const double a = std::fmod(std::fmod(turned - c.fire, T) + T, T); c.light = c.kind == 4 ? 0 : mix(std::max(a < burn ? 1 - 0.5 * a / burn : 0.5 * std::exp(-(a - burn) / 70), std::exp(-a / v / 0.075)), (1 - std::exp(-glow)) / glow, even) * (0.62 + 0.38 * load);
            if (c.way.empty() || c.kind > 1) continue;
            const double l = c.run.back(), tail = std::max(speed * EYE, c.gap * 0.30), faint = std::min(1.0, std::pow(c.gap * 1.4 / tail, 1.4)), mean = tail / T * (1 - std::exp(-T / tail)), to = a / c.gap * l, near = a < c.gap ? clamp(1.6 - speed / 60 / c.gap) : 0;      // near: whether you could follow the spark itself
            size_t j = 1; while (j < c.way.size() - 1 && c.run[j] < to) ++j; const double t = clamp((to - c.run[j - 1]) / (c.run[j] - c.run[j - 1])); const P2 at{mix(c.way[j - 1].x, c.way[j].x, t), mix(c.way[j - 1].y, c.way[j].y, t)};
            for (size_t q = 1; q < c.way.size(); ++q) { const bool here = q == j && near > 0.02; const double age = here ? 0 : a - c.run[q] / l * c.gap, f = mix(std::exp(-(age < 0 ? age + T : age) / tail), mean, even) * faint; if (f < 0.03) continue; x.line({c.way[q - 1], here ? at : c.way[q]}, (1.2 + 2.2 * f) * k, burnt(c.kind, 0.38 + 0.6 * f, f)); }
            if (near > 0.02) { x.disc(at, 9 * k, {{0, hot(1, 0.9 * near)}, {0.3, hot(0.8, 0.5 * near)}, {1, hot(0.4, 0)}}); x.disc(at, 2.6 * k, rgb(255, 248, 234, near)); }
        }
        for (const Bore& c : R) bore(x, c);
    }
private:
    struct News { double at = 0; int kind = 4; bool have = false; };
    struct Bore { int num; double fire; int slot, side; std::vector<int> from; P2 at{0, 0}; double gap = 0, light = 0; int kind = 4; std::vector<P2> way; std::vector<double> run; };       // way: to the one that fires next. run: how far along it each point is
    const EngineSpec* spec = nullptr; double w = 0, h = 0, r = 0, turn = 720, burn = 180; std::vector<Bore> R; std::vector<News> last;

    // Where every cylinder stands, and the way from each to the one that fires after it, round the others. Two banks are two rows and a star is a ring, unless there is too little height for it.
    void plan(const EngineSpec& e, double W, double H) {
        spec = &e; w = W; h = H; R.clear(); const bool rotary = e.kind == Kind::Rotary; const double T = turn = e.kind == Kind::FourStroke ? 720 : 360; burn = rotary ? 230 : T == 360 ? e.evo : 180; const int all = static_cast<int>(e.cyl.size());
        for (int i = 0; i < all; ++i) {
            const int num = e.order[i]; const double f = std::fmod(e.cyl[i].fireDeg, T); auto q = std::find_if(R.begin(), R.end(), [&](const Bore& c) { return c.num == num; });
            if (q == R.end()) { Bore c; c.num = num; c.fire = f; c.slot = rotary ? num - 1 : slotOf(e, num, all); c.side = rotary ? 0 : sideOf(e, num, all); c.from = {i}; R.push_back(c); } else { q->fire = std::min(q->fire, f); q->from.push_back(i); }
        }
        std::stable_sort(R.begin(), R.end(), [](const Bore& a, const Bore& b) { return a.fire < b.fire; }); const int n = static_cast<int>(R.size());
        const bool star = e.layout == Layout::Radial && h >= 70, two = n > 2 && (e.layout == Layout::V || e.layout == Layout::Flat); const double low = clamp((84 - h) / 30);
        if (star) { r = std::min(14.0, h * 0.115); const double q = h / 2 - r - 2; for (Bore& c : R) { const double a = (c.num - 1.0) / n * TURN - PI / 2; c.at = {w / 2 + std::cos(a) * q, h / 2 + std::sin(a) * q}; } }
        else {
            int slots = n; if (two) { slots = 0; for (const Bore& c : R) slots = std::max(slots, c.slot + 1); }
            const double off = two ? mix(0.36, 0.5, low) : 0, step = std::min((w - 10) / (slots + off), h * (two ? mix(0.47, 0.72, low) : 0.66)), x0 = w / 2 - step * (slots - 1 + off) / 2; r = std::min(step * 0.405, h * (two ? mix(0.185, 0.20, low) : 0.24));
            for (Bore& c : R) { const int q = two ? c.slot : e.layout == Layout::Radial ? c.num - 1 : c.slot + c.side; c.at = {x0 + step * (q + (two && c.side ? off : 0)), !two ? h / 2 : c.side ? h - r - 3 : r + 3}; }
        }
        const double g = r + 3.5;                                                                                // the way keeps clear of the two it joins
        for (int i = 0; i < n; ++i) {
            Bore& c = R[i]; const Bore& d = R[(i + 1) % n]; const P2 a = c.at, b = d.at; const double dx = b.x - a.x, dy = b.y - a.y, l = std::max(std::hypot(dx, dy), 1e-9), on = dx > 0 ? 1 : dx < 0 ? -1 : 0; c.gap = std::fmod(d.fire - c.fire + T, T); if (c.gap <= 0) c.gap = T; if (n < 2) continue; std::array<P2, 4> p;
            if (star) { const P2 m{mix((a.x + b.x) / 2, w / 2, 0.45), mix((a.y + b.y) / 2, h / 2, 0.45)}; const double la = std::hypot(m.x - a.x, m.y - a.y), lb = std::hypot(m.x - b.x, m.y - b.y); p = {P2{a.x + (m.x - a.x) / la * g, a.y + (m.y - a.y) / la * g}, m, m, P2{b.x + (m.x - b.x) / lb * g, b.y + (m.y - b.y) / lb * g}}; }
            else if (!two) { const double up = dx > 0 ? -1 : 1, y0 = g * std::cos(0.62), far = std::min(h / 2 - 6, r + 9 + std::fabs(dx) * 0.10), over = a.y + up * (far - y0 / 4) / 0.75, q = on * g * std::sin(0.62); p = {P2{a.x + q, a.y + up * y0}, P2{a.x + dx * 0.30, over}, P2{b.x - dx * 0.30, over}, P2{b.x - q, a.y + up * y0}}; }      // over the others on the way out, under them on the way back
            else if (c.side != d.side && std::fabs(dx) < r * 2.6) { const P2 u{dx / l * g, dy / l * g}, s{a.x + u.x, a.y + u.y}, t{b.x - u.x, b.y - u.y}; p = {s, P2{mix(s.x, t.x, 1 / 3.0), mix(s.y, t.y, 1 / 3.0)}, P2{mix(s.x, t.x, 2 / 3.0), mix(s.y, t.y, 2 / 3.0)}, t}; }
            else { const double A = c.side ? -1 : 1, B = d.side ? -1 : 1, y0 = a.y + A * g, y1 = b.y + B * g, dip = A == B ? h / 2 + A * 2 : h / 2; p = {P2{a.x, y0}, P2{a.x + dx * 0.12, mix(y0, dip, 1.35)}, P2{b.x - dx * 0.12, mix(y1, dip, 1.35)}, P2{b.x, y1}}; }                              // between the two rows
            for (int k = 0; k <= 26; ++k) { const double t = k / 26.0, u = 1 - t, q[4] = {u * u * u, 3 * u * u * t, 3 * u * t * t, t * t * t}; P2 z{0, 0}; for (int j = 0; j < 4; ++j) { z.x += q[j] * p[j].x; z.y += q[j] * p[j].y; } c.run.push_back(k ? c.run.back() + std::hypot(z.x - c.way.back().x, z.y - c.way.back().y) : 0); c.way.push_back(z); }
        }
    }
    // How a cylinder burned when it last had the chance; 4 if it has not been given fuel since.
    int burned(const Bore& c, const float* s) const {
        const News* q = nullptr; for (int i : c.from) if (i < static_cast<int>(last.size()) && last[i].have && (!q || last[i].at > q->at)) q = &last[i];
        return q && s && std::fmod(s[snap::seconds] - q->at + 1000, 1000) <= std::max(0.12, s[snap::cycle] / 6 / std::max<double>(s[snap::rpm], 60) * 2.4) ? q->kind : 4;
    }
    static Ink burnt(int kind, double t, double a) { return kind == 1 ? ink(mix(heat(t), V3{1, 0.824, 0.478}, 0.6), a) : hot(clamp(t), a); }                       // paler when it burned late
    // One bore: iron while it rests, lit from the middle while it burns, blue at the edge when there was no spark.
    void bore(Sheet& x, const Bore& c) const {
        const double l = c.kind < 2 ? c.light : 0; const auto warm = [&](double t, double a) { return burnt(c.kind, t, a); };
        if (l > 0.04) x.disc(c.at, r * 1.6, {{0.44, warm(0.35 + 0.45 * l, 0.40 * l)}, {1, warm(0.2, 0)}});
        x.disc(c.at, r, rgb(30, 38, 41)); if (l > 0.02) x.disc(c.at, r, {{0, warm(0.42 + 0.56 * l, std::min(1.0, l * 1.5))}, {0.55, warm(0.30 + 0.50 * l, std::min(1.0, l * 1.4))}, {1, warm(0.12 + 0.42 * l, std::min(1.0, l * 1.2))}});
        std::vector<P2> rim; for (int k = 0; k <= 48; ++k) rim.push_back({c.at.x + std::cos(k * TURN / 48) * r, c.at.y + std::sin(k * TURN / 48) * r}); x.line(rim, c.kind == 2 ? 1.25 + c.light : 1.25, c.kind == 2 ? rgb(143, 204, 230, 0.3 + 0.7 * c.light) : l > 0.05 ? warm(0.35 + 0.35 * l, 0.35 + 0.65 * l) : rgb(71, 86, 92));
        const double size = r * 1.05; x.words(std::to_string(c.num), c.at.x, c.at.y + size * 0.35, size, 2, l > 0.5 ? rgb(29, 15, 7) : CHALK);
    }
};

class Instruments {
public:
    Order order; double now = 0, turned = 0;                                                                    // the screen's time, and how far the engine in the picture has turned by then

    // Pressure against volume in cylinder 1, one whole cycle. A dot runs round it with the piston in the picture, and leaves its trace. speed: in degrees a second.
    double pressure(Sheet& x, const EngineSpec& e, const float* s, double speed) {
        const int N = 180; const double cyc = e.kind == Kind::TwoStroke ? 360 : 720; double top = 0; for (int i = 0; i < N; ++i) top = std::max<double>(top, s[snap::pv + i]);
        peak = std::max(top * 1.03, peak + (std::max(top * 1.08, 8.0) - peak) * 0.05); const double rl = e.rodRatio * 2, vc = 1 / (e.compression - 1); const auto Y0 = [&](double b) { return x.h - 4 - std::pow(clamp(b / peak), 0.62) * (x.h - 10); };
        x.box(4, Y0(1.013), x.w - 8, 1, RULE); std::vector<P2> all(N + 1), run; int was = -1; const auto colour = [&](double b) { return static_cast<int>(std::lround((0.40 + 0.6 * std::sqrt(clamp(b / peak))) * 24)); };
        for (int i = 0; i <= N; ++i) {                                                                          // one line for each run of a colour
            const double b = s[snap::pv + i % N], a = (i % N) / static_cast<double>(N) * cyc * RAD, v = e.kind == Kind::Rotary ? (1 - std::cos(a)) / 2 : (1 + rl - std::cos(a) - std::sqrt(rl * rl - std::pow(std::sin(a), 2))) / 2; all[i] = {4 + (v + vc) / (1 + vc) * (x.w - 8), Y0(b)}; run.push_back(all[i]);
            const int c = colour(b); if (i && c != was) { x.line(run, 2, hot(was / 24.0)); run = {all[i]}; } was = c;
        }
        x.line(run, 2, hot(was / 24.0)); const double f = std::fmod(std::fmod(turned - e.cyl[0].fireDeg, cyc) + cyc, cyc) / cyc * N; const int i = std::min(N - 1, static_cast<int>(f)); const double t = f - i; const P2 at{mix(all[i].x, all[i + 1].x, t), mix(all[i].y, all[i + 1].y, t)};
        const double tail = std::max(speed * EYE / cyc * N, 0.01), faint = std::min(1.0, 45 / tail), near = clamp(1.6 - speed / 60 / 180); const auto level = [&](double age) { return static_cast<int>(std::lround(std::exp(-age / tail) * faint * 12)); }; int c = level(t); run = {at};
        for (int k = 0; k < N && c; ++k) { const int j = (i - k + N) % N, q = level(t + k + 1); run.push_back(all[j]); if (q == c && k < N - 1) continue; x.line(run, 3.2, rgb(238, 235, 226, c / 15.0)); run = {all[j]}; c = q; }        // its trace, a line for each step in brightness
        if (near > 0.02) x.disc(at, 4, rgb(238, 235, 226, near));
        return top;
    }

    // What you hear, low notes left. The orange lines are the firing note and its multiples.
    double spectrum(Sheet& x, const EngineSpec& e, const std::vector<float>& heard, double rpm) {
        constexpr int N = 8192; const double h = x.h - 16, hz = rpm / 60 * perTurn(e), bin = 48000.0 / N, dt = clamp(now - heardAt, 0, 0.1); heardAt = now; if (static_cast<int>(heard.size()) < N) return hz;
        static const std::vector<float> window = [] { std::vector<float> w(N); for (int i = 0; i < N; ++i) { const double q = TURN * i / N; w[i] = static_cast<float>(0.42 - 0.5 * std::cos(q) + 0.08 * std::cos(2 * q)); } return w; }();
        std::vector<std::complex<float>> z(N); for (int i = 0; i < N; ++i) z[i] = heard[heard.size() - N + i] * window[i];
        fft(z); const float keep = static_cast<float>(std::exp(-dt * 18)); if (bins.empty()) bins.assign(N / 2, 0); for (int i = 0; i < N / 2; ++i) bins[i] = bins[i] * keep + (1 - keep) * std::abs(z[i]) / N;
        const auto F = [](double u) { return 30 * std::pow(300, u); }; const auto U = [](double f) { return std::log(f / 30) / std::log(300); }; const auto db = [&](int k) { return 20 * std::log10(std::max(1e-10f, bins[std::min(N / 2 - 1, std::max(0, k))])); };
        for (double f : {100.0, 1000.0}) { x.box(U(f) * x.w, 0, 1, h, RULE); x.words(f == 1000 ? "1 kHz" : "100 Hz", U(f) * x.w, x.h - 2, 12, 0, QUIET); }
        if (hz > 30) for (int k = 1; k <= 6; ++k) { const double q = U(hz * k) * x.w; if (q < x.w) x.box(q - 0.75, 0, 1.5, h, rgb(240, 105, 42, 0.75 / k)); }
        const int n = std::max(2, static_cast<int>(x.w / 2.5)); std::vector<P2> body{{0, h}}, edge; if (static_cast<int>(tops.size()) != n + 1) tops.assign(n + 1, 0);
        for (int i = 0; i <= n; ++i) {
            const double a = F(static_cast<double>(i) / n) / bin, b = std::max(a + 1, F((i + 1.0) / n) / bin); double m = -200; if (b - a <= 1.01) m = mix(db(static_cast<int>(a)), db(static_cast<int>(a) + 1), a - std::floor(a)); else for (int k = static_cast<int>(a); k < b; ++k) m = std::max<double>(m, db(k));
            const double y = clamp((m + 96) / 82); tops[i] = std::max(y, tops[i] - dt * 0.6); body.push_back({i * x.w / n, h - y * h}); edge.push_back({i * x.w / n, h - tops[i] * h});
        }
        body.push_back({x.w, h}); x.shape(body, CHALK.fade(0.16)); x.line(edge, 1.5, CHALK); return hz;
    }

    // A sound's fingerprint: one full engine cycle bent into a circle. Each firing is a petal.
    void fingerprint(Sheet& x, const EngineSpec& e, const std::vector<float>& heard, double rpm) {
        const int N = 240; const double R = std::min(x.w, x.h) / 2, len = std::min<double>(static_cast<double>(heard.size()) - 2, 48000 * 60 / std::max(rpm, 300.0) * cycleOf(e) / 360); if (len < 10) return;
        std::array<double, 240> n{}; double pk = 0.02; for (int i = 0; i < N; ++i) { const double a = heard.size() - 1 - len + i * len / N; const size_t b = static_cast<size_t>(a); const double f = a - b; n[i] = heard[b] * (1 - f) + heard[std::min(b + 1, heard.size() - 1)] * f; pk = std::max(pk, std::fabs(n[i])); }
        loud = std::max(pk, loud * 0.97); int best = 0; double score = -1e9; for (int s = 0; s < N; s += 2) { double q = 0; for (int i = 0; i < N; i += 3) q += n[(i + s) % N] * print[i]; if (q > score) { score = q; best = s; } }
        const double dt = clamp(now - printedAt, 0, 0.1), k0 = 1 - std::exp(-dt * 28); printedAt = now; for (int i = 0; i < N; ++i) print[i] += (n[(i + best) % N] / loud - print[i]) * k0;
        ringAt += dt; if (ringAt > 1 / 62.0) { ringAt = 0; rings.push_front(print); if (rings.size() > 14) rings.pop_back(); } if (rings.empty()) rings.push_front(print); rings[0] = print;
        for (int k = static_cast<int>(rings.size()) - 1; k >= 0; k -= k > 2 ? 3 : 1) { std::vector<P2> p; for (int i = 0; i <= N; ++i) { const double a = i * TURN / N - PI / 2, r = R * (0.60 + 0.34 * rings[k][i % N] - k * 0.012); p.push_back({x.w / 2 + std::cos(a) * r, x.h / 2 + std::sin(a) * r}); } if (!k) x.shape(p, rgb(240, 105, 42, 0.07)); x.line(p, k ? 1 : 2.4, k ? hot(0.62 - k * 0.03, 0.5 - k * 0.03) : CHALK); }
    }

    // The exhaust from port to tip, with the pressure in it, and a flash towards its end at every pop. picked: parts to point out, as bits.
    void strip(Sheet& x, const EngineSpec& e, const std::vector<PipeSpec>& sec, const float* s, const Stage& st, bool slow, unsigned picked) {
        if (sec.empty()) return;
        const double L = x.w * 0.13, y = x.h / 2, grow = x.h / 58; const auto weigh = [](const PipeSpec& q) { return q.part == Part::Turbo ? 0.62 : q.part == Part::Tip ? 0.45 : 0.30 + 0.75 * std::pow(q.len, 0.6); }; double sum = 0, big = 0, main = 0; for (auto& q : sec) { sum += weigh(q); big = std::max(big, q.dia); if (!main && (q.part == Part::Pipe || q.part == Part::Collector)) main = q.dia; } if (!main) main = sec[0].dia;
        // A pulse is drawn over the whole way it came while an eye still sees it, and so much fainter.
        const double cyc = cycleOf(e), by = std::min(st.speed * EYE / cyc, 1.2), thin = 1 / (1 / 700.0 + by * by / 6), faint = std::pow(thin / 700, 0.3) * st.load;
        const auto pulse = [&](double pos) { double t = 0; for (auto& c : e.cyl) { double a = (turned - c.fireDeg) / cyc - by / 2 - 0.35 - pos * 0.6; a -= std::floor(a); t += std::exp(-a * a * thin) + std::exp(-(a - 1) * (a - 1) * thin); } return t * faint; };
        const int n = static_cast<int>(e.cyl.size()), ports = e.kind == Kind::Rotary ? n / 3 : std::min(n, 6);
        for (int i = 0; i < ports; ++i) { const double py = y + (i - (ports - 1) / 2.0) * std::min(9.0, 48.0 / ports) * grow; std::vector<P2> p; for (int k = 0; k <= 12; ++k) { const double t = k / 12.0, u = 1 - t; p.push_back({u * u * u * 4 + 3 * u * u * t * L * 0.55 + 3 * u * t * t * L * 0.5 + t * t * t * L, u * u * (u + 3 * t) * py + t * t * (t + 3 * u) * y}); } x.line(p, 4.5 * grow, hot(0.30 + st.heat * 0.45)); }
        double X0 = L; int j = 0;
        for (auto& q : sec) {
            const double l = weigh(q) / sum * (x.w - L - 6), r = clamp(q.dia / main * 7, 3.5, std::min(25.0, 7 * big / main)) * grow, f = X0 / x.w, t = st.heat * (0.72 - 0.6 * f); std::vector<P2> p; const bool body = q.part == Part::Muffler || q.part == Part::Resonator || q.part == Part::Cat || q.part == Part::Chamber;
            const double in = body ? 1 : 0, c = body ? std::min(7.0 * grow, r * 0.6) : 0, a = X0 + in, b = X0 + l - in; if (q.part == Part::Tip) p = {{a, y - r * 0.8}, {b, y - r}, {b, y + r}, {a, y + r * 0.8}, {a, y - r * 0.8}}; else p = {{a + c, y - r}, {b - c, y - r}, {b, y - r + c}, {b, y + r - c}, {b - c, y + r}, {a + c, y + r}, {a, y + r - c}, {a, y - r + c}, {a + c, y - r}};
            x.shape(p, rgb(30, 38, 42, 0.95)); const int cells = std::max(4, static_cast<int>(l / 5));
            for (int k = 0; k < cells; ++k) { const double u = (k + 0.5) / cells, v = slow && s && j < 12 ? s[snap::pipe + j * 4 + std::min(3, static_cast<int>(u * 4))] * 5 : pulse(f + u * l / x.w), g = clamp(v); if (g > 0.04 || v < -0.05) x.box(a + c * 0.3 + u * (b - a - c * 0.6) - (b - a) / cells / 2, y - r + 1, (b - a) / cells + 0.6, r * 2 - 2, g > 0.04 ? hot(0.36 + 0.5 * g, 0.25 + 0.75 * g) : rgb(120, 185, 215, std::min(0.5, -v))); }
            if (t > 0.2) x.shape(p, hot(t, (t - 0.2) * 0.7));
            if (st.flare > 0.02 && f > 0.4) x.shape(p, hot(0.55 + 0.45 * st.flare, st.flare * (f - 0.4) * 1.6));
            if (q.part == Part::Turbo) for (double rr : {16.0, 9.0}) { std::vector<P2> o; for (int k = 0; k <= 24; ++k) o.push_back({X0 + l * 0.4 + std::cos(k * TURN / 24) * rr * grow, y + std::sin(k * TURN / 24) * rr * grow}); if (rr > 10) x.shape(o, rgb(30, 38, 42)); x.line(o, 1.2, CHALK.fade(0.75)); }
            if (q.part == Part::Cat) for (int k = 1; k < 6; ++k) x.box(X0 + l * k / 6, y - r + 3, 1, r * 2 - 6, CHALK.fade(0.28));
            const bool on = picked >> static_cast<int>(q.part) & 1; x.line(p, on ? 2.6 : 1.2, CHALK.fade(on ? 1 : picked ? 0.4 : 0.75));
            if (q.valved && s) { const double z = (1 - s[snap::valve]) * PI / 2, m = X0 + l / 2; x.line({{m - std::cos(z) * r * 0.55, y - std::sin(z) * r * 0.55}, {m + std::cos(z) * r * 0.55, y + std::sin(z) * r * 0.55}}, 2, rgb(143, 195, 217)); }
            X0 += l; ++j;
        }
    }

    // An engine's emblem: the block seen from its end, inside a ring with a mark where each cylinder fires.
    static void emblem(Sheet& x, const EngineSpec& e, double at, Ink c) {
        const P2 m{x.w / 2, x.h / 2}; const double R = std::min(x.w, x.h) / 2 - 1.5, cyc = cycleOf(e); std::vector<P2> ring; for (int k = 0; k <= 48; ++k) ring.push_back({m.x + std::cos(k * TURN / 48) * R, m.y + std::sin(k * TURN / 48) * R}); x.line(ring, 1, c.fade(0.22));
        for (auto& q : e.cyl) { const double a = q.fireDeg / cyc * TURN - PI / 2; double near = 1; if (at >= 0) { near = std::fmod(at - q.fireDeg + cyc, cyc) / cyc; } const bool lit = at >= 0 && near < 0.12; x.line({{m.x + std::cos(a) * R, m.y + std::sin(a) * R}, {m.x + std::cos(a) * R * 0.80, m.y + std::sin(a) * R * 0.80}}, 2, lit ? hot(0.95 - near * 3) : c.fade(0.85)); }
        if (e.kind == Kind::Rotary) { std::vector<P2> p; for (int k = 0; k <= 36; ++k) { const double a = k * TURN / 36, r = R * (0.40 + 0.09 * std::cos(3 * a)); p.push_back({m.x + std::sin(a) * r, m.y - std::cos(a) * r}); } x.line(p, 1.6, c); std::vector<P2> o; for (int k = 0; k <= 20; ++k) o.push_back({m.x + std::cos(k * TURN / 20) * R * 0.12, m.y + std::sin(k * TURN / 20) * R * 0.12}); x.line(o, 1.4, c); return; }
        std::vector<double> dirs; const int n = static_cast<int>(e.cyl.size()); if (e.layout == Layout::Radial) for (int k = 0; k < n; ++k) dirs.push_back(k * 360.0 / n); else if (e.layout == Layout::Flat) dirs = {-90, 90}; else if (e.layout == Layout::V) dirs = {-e.bankAngle / 2, e.bankAngle / 2}; else dirs = {0};
        const double off = e.layout == Layout::Radial || e.layout == Layout::Flat ? 0 : R * 0.34, w = R * (e.layout == Layout::Radial ? 0.13 : 0.21), l0 = R * 0.24, l1 = R * (e.layout == Layout::Flat || e.layout == Layout::Radial ? 0.68 : 0.98);
        for (double d : dirs) { const double a = d * RAD; const P2 u{std::sin(a), -std::cos(a)}, v{std::cos(a), std::sin(a)}; const auto p = [&](double r, double k) { return P2{m.x + u.x * r + v.x * k, m.y + off + u.y * r + v.y * k}; }; x.line({p(l0, -w), p(l1, -w), p(l1, w), p(l0, w)}, 1.6, c); const double z = mix(l0, l1, 0.62); x.line({p(z, -w), p(z, w)}, 1.6, c); x.line({p(z, 0), p(0, 0)}, 1.4, c); }
        std::vector<P2> o; for (int k = 0; k <= 20; ++k) o.push_back({m.x + std::cos(k * TURN / 20) * R * 0.13, m.y + off + std::sin(k * TURN / 20) * R * 0.13}); x.line(o, 1.6, c);
    }

private:
    double peak = 20, loud = 0.1, heardAt = 0, printedAt = 0, ringAt = 0; std::vector<float> bins; std::vector<double> tops; std::array<double, 240> print{}; std::deque<std::array<double, 240>> rings;
    static void fft(std::vector<std::complex<float>>& a) {
        const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
        static std::vector<std::complex<float>> w; if (w.size() != n / 2) { w.resize(n / 2); for (size_t k = 0; k < n / 2; ++k) w[k] = std::polar(1.0f, static_cast<float>(-TURN * k / n)); }
        for (size_t len = 2, step = n / 2; len <= n; len <<= 1, step >>= 1) for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < len / 2; ++k) { const auto u = a[i + k], q = a[i + k + len / 2]; const auto& t = w[k * step]; const std::complex<float> p{q.real() * t.real() - q.imag() * t.imag(), q.real() * t.imag() + q.imag() * t.real()}; a[i + k] = u + p; a[i + k + len / 2] = u - p; }
    }
};

}  // namespace draw
