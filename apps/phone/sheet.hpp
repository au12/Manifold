// SPDX-License-Identifier: MIT
// The instruments as drawing orders: stroke chart, cylinder pressure, spectrum, fingerprint, exhaust strip, dyno
// sheet and the small emblem of each engine. Swift and Kotlin only play the orders back on their own canvas, so a
// curve is worked out once. After web/public/js/panels.js. Change both together.
#pragma once
#include <complex>
#include <deque>
#include "stage.hpp"

namespace draw {

// Orders, all numbers floats:  1 line  [1, width, r,g,b,a, n, x,y...]   2 shape [2, 0, r,g,b,a, n, x,y...]
//                              3 box   [3, x,y,w,h, r,g,b,a]            4 words [4, x,y, size, align, r,g,b,a, n, letters...]
class Sheet {
public:
    std::vector<float> v; double w = 0, h = 0;
    void begin(double W, double H) { v.clear(); w = W; h = H; }
    void line(const std::vector<P2>& p, double width, Ink c) { path(1, p, width, c); }
    void shape(const std::vector<P2>& p, Ink c) { path(2, p, 0, c); }
    void dot(P2 m, double r, Ink c) { std::vector<P2> p; for (int k = 0; k < 16; ++k) p.push_back({m.x + std::cos(k * TURN / 16) * r, m.y + std::sin(k * TURN / 16) * r}); shape(p, c); }
    void box(double x, double y, double W, double H, Ink c) { add({3, x, y, W, H, c.r, c.g, c.b, c.a}); }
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

// ---- the stroke chart -------------------------------------------------------------------------------------------------
// One row for each cylinder, and what it is doing at each angle of the crank. The chart runs with the engine in the picture,
// at the picture's speed: a flame crosses the line when that cylinder's flame is drawn. What the simulation reports decides
// how it burned: well, late, or not at all.
constexpr Ink TAKES{0.561, 0.765, 0.851, 0.75}, SQUEEZES{0.545, 0.608, 0.627, 0.50}, BLOWS{0.769, 0.282, 0.173, 0.80}, MISSED{0.561, 0.765, 0.851, 0.55}, LATE{1, 0.824, 0.478, 1}, UNLIT{0.545, 0.608, 0.627, 0.30};
struct Stroke { double from, to; Ink c; bool wedge; };
struct Strokes { double turn, burn; std::vector<Stroke> rest; };
inline Strokes strokesOf(const EngineSpec& e) {
    if (e.kind == Kind::Rotary) return {360, 230, {{230, 360, BLOWS, false}}};
    if (e.kind == Kind::TwoStroke) return {360, e.evo, {{e.evo, 180, BLOWS, false}, {180, 360 - e.evo, TAKES, false}, {360 - e.evo, 360, SQUEEZES, true}}};
    return {720, 180, {{180, 360, BLOWS, false}, {360, 540, TAKES, false}, {540, 720, SQUEEZES, true}}};
}

class Trace {
public:
    // News from the simulation: this cylinder fired well (0), late (1) or had no spark (2), at a moment of the simulation's own.
    void fired(int cyl, int kind, double at) { if (cyl >= static_cast<int>(last.size())) last.resize(cyl + 1); last[cyl] = {at, kind, true}; }
    void popped(double angle) { pops.push_back(angle); if (pops.size() > 60) pops.pop_front(); }                // in the exhaust, at an angle of the picture's
    // Keeps the history, also while nobody looks at the chart. rate: degrees the picture turns in one of the simulation's seconds.
    void run(const EngineSpec& e, const float* s, double turned, double rate, double load) {
        if (spec != &e) begin(e);
        const bool live = rate > s[snap::rpm] * 5.4;                                                            // the picture turns as fast as the engine
        for (Row& r : rows) {
            const double n = std::floor((turned - r.fire) / st.turn); if (!r.begun || n - r.n > 8) { r.n = r.begun ? n - 8 : n; r.begun = true; }
            for (; r.n < n; ++r.n) { r.was.push_front(burned(r, s, load)); if (r.was.size() > 8) r.was.pop_back(); }
            if (live && !r.was.empty() && turned - r.fire - n * st.turn < 60) r.was[0] = burned(r, s, load);    // the news of this very flame comes a moment after it
        }
        while (!pops.empty() && turned - pops.front() > 2200) pops.pop_front();
    }
    void draw(Sheet& x, double turned) const {
        if (!spec) return;
        const bool pop = !spec->diesel, legend = x.h >= 92; const int R = static_cast<int>(rows.size()); const double L = 24, H = legend ? x.h - 19 : x.h, rh = H / (R + pop), X1 = L + (x.w - L) * 0.80, k = (X1 - L) / (st.turn == 720 ? 2160 : 1440), tall = clamp(rh * 0.80, 3, 15); const int skip = static_cast<int>(std::ceil(12 / rh));
        const auto name = [&](const std::string& t, int r) { x.words(t, 0, clamp((r + 0.5) * rh + 0.5, 5, H - 6) + 4, 12, -1, QUIET); }; for (int r = 0; r < R; ++r) if (r % skip == 0 && !(pop && skip > 1 && r > R - skip)) name(std::to_string(rows[r].num), r);
        if (pop) name("pop", R);
        if (legend) {                                                                                           // what the colours mean. The widths are those of Barlow Medium at 12 points
            struct Word { const char* name; Ink c; double wide; }; const std::vector<Word> list = st.rest.size() == 1 ? std::vector<Word>{{"burns", hot(0.72), 29.9}, {"exhaust", BLOWS, 41.6}} : std::vector<Word>{{"in", TAKES, 9.6}, {"squeeze", SQUEEZES, 43.7}, {"bang", hot(0.72), 25.9}, {"out", BLOWS, 17.5}};
            double sum = 0, X = L; for (const Word& w : list) sum += 17 + w.wide; const double gap = clamp((x.w - L - sum) / (list.size() - 1.0), 4, 14); for (const Word& w : list) { x.box(X, x.h - 8, 12, 3, w.c); x.words(w.name, X + 17, x.h - 2, 12, -1, QUIET); X += 17 + w.wide + gap; }
        }
        const auto near = [&](double X) { return clamp((X - L) / 26); };                                        // it fades towards the names
        for (int r = 0; r < R; ++r) {
            const Row& row = rows[r]; const double y = (r + 0.5) * rh, n = std::floor((turned - row.fire) / st.turn);
            for (int q = 1; q >= -4; --q) {
                const double p = X1 + (row.fire + (n + q) * st.turn - turned) * k; if (p > x.w || p + st.turn * k < L) continue;
                for (const Stroke& t : st.rest) {
                    const double u = std::max(L, p + t.from * k), v = std::min(x.w, p + t.to * k - 1); if (v <= u) continue; const Ink c = t.c.fade((u > X1 ? 0.45 : 1) * near(v));
                    if (!t.wedge) { x.box(u, y - 1, v - u, 2, c); continue; }
                    const auto g = [&](double X) { const double f = 1 - (p + t.to * k - X) / ((t.to - t.from) * k); return 1 + tall * 0.24 * f * f; }; x.shape({{u, y - g(u)}, {v, y - g(v)}, {v, y + g(v)}, {u, y + g(u)}}, c);
                }
                // A power stroke: full height as it lights, half when the valve opens. Only an outline until it has reached the line.
                const double end = p + st.burn * k - 1, u = std::max(L, p), v = std::min(x.w, end), mid = std::min(v, X1), age = clamp((X1 - p) / (X1 - L)); const Burn* was = q <= 0 && -q < static_cast<int>(row.was.size()) ? &row.was[-q] : nullptr;
                const auto flame = [&](double a, double b, Ink c) { const auto g = [&](double X) { return tall / 2 * (1 - 0.55 * clamp((X - p) / std::max(1.0, end - p))); }; x.shape({{a, y - g(a)}, {b, y - g(b)}, {b, y + g(b)}, {a, y + g(a)}}, c); };
                if (mid > u) flame(u, mid, (!was ? UNLIT.fade(0.5) : was->kind == 0 ? hot(was->heat - age * 0.36) : was->kind == 1 ? LATE : was->kind == 2 ? MISSED : UNLIT).fade(near(mid)));
                if (v > std::max(u, X1)) flame(std::max(u, X1), v, UNLIT.fade(0.5));
            }
        }
        if (pop) { const double y = (R + 0.5) * rh; x.box(L, y - 0.5, x.w - L, 1, RULE); for (double at : pops) { const double X = X1 + (at - turned) * k, a = (X1 - X) / (X1 - L); if (X > L) x.dot({X, y}, std::max(1.5, std::min(rh * 0.46, 5.4) * (1 - 0.35 * a)), hot(1 - a * 0.4, near(X))); } }
        x.box(X1 - 0.5, 0, 1, H, CHALK.fade(0.8));
    }
private:
    struct News { double at = 0; int kind = 4; bool have = false; }; struct Burn { int kind; double heat; };
    struct Row { int num; double fire; std::vector<int> from; double n = 0; bool begun = false; std::deque<Burn> was; };
    const EngineSpec* spec = nullptr; Strokes st{720, 180, {}}; std::vector<Row> rows; std::vector<News> last; std::deque<double> pops;
    void begin(const EngineSpec& e) {                                                                           // which cylinder belongs in which row, and where it fires
        spec = &e; st = strokesOf(e); rows.clear();
        for (size_t i = 0; i < e.cyl.size(); ++i) {
            const int num = e.order[i]; const double fire = std::fmod(e.cyl[i].fireDeg, st.turn); auto r = std::find_if(rows.begin(), rows.end(), [&](const Row& q) { return q.num == num; }); if (r == rows.end()) { rows.push_back({num, fire, {}, 0, false, {}}); r = rows.end() - 1; }
            r->from.push_back(static_cast<int>(i)); if (e.kind == Kind::Rotary) r->fire = std::min(r->fire, fire);
        }
        std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.num < b.num; });
    }
    // How a cylinder that is about to be drawn burning really burned, the last time it had the chance.
    Burn burned(const Row& r, const float* s, double load) const {
        const News* q = nullptr; for (int i : r.from) if (i < static_cast<int>(last.size()) && last[i].have && (!q || last[i].at > q->at)) q = &last[i];
        const double old = q ? std::fmod(s[snap::seconds] - q->at + 1000, 1000) : 1e9; if (old > std::max(0.12, s[snap::cycle] / 6 / std::max<double>(s[snap::rpm], 60) * 2.4)) return {4, 0}; return {q->kind, 0.62 + 0.36 * load};
    }
};

class Instruments {
public:
    Trace chart; double now = 0, turned = 0;                                                                    // the screen's time, and how far the engine in the picture has turned by then

    // Pressure against volume in cylinder 1, one whole cycle, and a dot where the piston in the picture is.
    double pressure(Sheet& x, const EngineSpec& e, const float* s) {
        const int N = 180; const double cyc = e.kind == Kind::TwoStroke ? 360 : 720; double top = 0; for (int i = 0; i < N; ++i) top = std::max<double>(top, s[snap::pv + i]);
        const double to = std::max(top * 1.08, 8.0); peak += (to - peak) * (to > peak ? 0.35 : 0.03); const double rl = e.rodRatio * 2, vc = 1 / (e.compression - 1); const auto Y0 = [&](double b) { return x.h - 4 - std::pow(clamp(b / peak), 0.62) * (x.h - 10); };
        x.box(4, Y0(1.013), x.w - 8, 1, RULE); std::vector<P2> all(N + 1), run; int was = -1; const auto colour = [&](double b) { return static_cast<int>(std::lround((0.40 + 0.6 * std::sqrt(clamp(b / peak))) * 24)); };
        for (int i = 0; i <= N; ++i) {                                                                          // one line for each run of a colour
            const double b = s[snap::pv + i % N], a = (i % N) / static_cast<double>(N) * cyc * RAD, v = e.kind == Kind::Rotary ? (1 - std::cos(a)) / 2 : (1 + rl - std::cos(a) - std::sqrt(rl * rl - std::pow(std::sin(a), 2))) / 2; all[i] = {4 + (v + vc) / (1 + vc) * (x.w - 8), Y0(b)}; run.push_back(all[i]);
            const int c = colour(b); if (i && c != was) { x.line(run, 2, hot(was / 24.0)); run = {all[i]}; } was = c;
        }
        x.line(run, 2, hot(was / 24.0)); const double f = std::fmod(std::fmod(turned - e.cyl[0].fireDeg, cyc) + cyc, cyc) / cyc * N; const int i = std::min(N - 1, static_cast<int>(f)); x.dot({mix(all[i].x, all[i + 1].x, f - i), mix(all[i].y, all[i + 1].y, f - i)}, 4, CHALK);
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

    // The exhaust from port to tip, with the pressure in it. picked: parts to point out, as bits.
    void strip(Sheet& x, const EngineSpec& e, const std::vector<PipeSpec>& sec, const float* s, const Stage& st, bool slow, unsigned picked) {
        if (sec.empty()) return;
        const double L = x.w * 0.13, y = x.h / 2, grow = x.h / 58; const auto weigh = [](const PipeSpec& q) { return q.part == Part::Turbo ? 0.62 : q.part == Part::Tip ? 0.45 : 0.30 + 0.75 * std::pow(q.len, 0.6); }; double sum = 0, big = 0, main = 0; for (auto& q : sec) { sum += weigh(q); big = std::max(big, q.dia); if (!main && (q.part == Part::Pipe || q.part == Part::Collector)) main = q.dia; } if (!main) main = sec[0].dia;
        const double cyc = cycleOf(e); const auto pulse = [&](double pos) { double t = 0; for (auto& c : e.cyl) { double a = std::fmod(std::fmod(turned - c.fireDeg, cyc) + cyc, cyc) / cyc - 0.35 - pos * 0.6; a -= std::floor(a); if (a > 0.5) a -= 1; t += std::exp(-a * a * 700); } return t * st.load; };
        const int n = static_cast<int>(e.cyl.size()), ports = e.kind == Kind::Rotary ? n / 3 : std::min(n, 6);
        for (int i = 0; i < ports; ++i) { const double py = y + (i - (ports - 1) / 2.0) * std::min(9.0, 48.0 / ports) * grow; std::vector<P2> p; for (int k = 0; k <= 12; ++k) { const double t = k / 12.0, u = 1 - t; p.push_back({u * u * u * 4 + 3 * u * u * t * L * 0.55 + 3 * u * t * t * L * 0.5 + t * t * t * L, u * u * (u + 3 * t) * py + t * t * (t + 3 * u) * y}); } x.line(p, 4.5 * grow, hot(0.30 + st.heat * 0.45)); }
        double X0 = L; int j = 0;
        for (auto& q : sec) {
            const double l = weigh(q) / sum * (x.w - L - 6), r = clamp(q.dia / main * 7, 3.5, std::min(25.0, 7 * big / main)) * grow, f = X0 / x.w, t = st.heat * (0.72 - 0.6 * f); std::vector<P2> p; const bool body = q.part == Part::Muffler || q.part == Part::Resonator || q.part == Part::Cat || q.part == Part::Chamber;
            const double in = body ? 1 : 0, c = body ? std::min(7.0 * grow, r * 0.6) : 0, a = X0 + in, b = X0 + l - in; if (q.part == Part::Tip) p = {{a, y - r * 0.8}, {b, y - r}, {b, y + r}, {a, y + r * 0.8}, {a, y - r * 0.8}}; else p = {{a + c, y - r}, {b - c, y - r}, {b, y - r + c}, {b, y + r - c}, {b - c, y + r}, {a + c, y + r}, {a, y + r - c}, {a, y - r + c}, {a + c, y - r}};
            x.shape(p, rgb(30, 38, 42, 0.95)); const int cells = std::max(4, static_cast<int>(l / 5));
            for (int k = 0; k < cells; ++k) { const double u = (k + 0.5) / cells, v = slow && s && j < 12 ? s[snap::pipe + j * 4 + std::min(3, static_cast<int>(u * 4))] * 5 : pulse(f + u * l / x.w), g = clamp(v); if (g > 0.04 || v < -0.05) x.box(a + c * 0.3 + u * (b - a - c * 0.6) - (b - a) / cells / 2, y - r + 1, (b - a) / cells + 0.6, r * 2 - 2, g > 0.04 ? hot(0.36 + 0.5 * g, 0.25 + 0.75 * g) : rgb(120, 185, 215, std::min(0.5, -v))); }
            if (t > 0.2) x.shape(p, hot(t, (t - 0.2) * 0.7));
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
