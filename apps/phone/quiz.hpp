// SPDX-License-Identifier: MIT
// Guess the engine: which ones are asked, what else is on the list, and the points. The same rules and the same
// dice as web/public/js/quiz.js, so today's five are the same five on every device; tests/phone.test.mjs checks that.
#pragma once
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <random>
#include <set>
#include <string>
#include "../../core/garage.hpp"

namespace quiz {

using Dice = std::function<double()>;
inline Dice dice(uint32_t seed) {
    return [s = seed]() mutable { s += 0x6D2B79F5u; uint32_t t = (s ^ (s >> 15)) * (1u | s); t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t; return (t ^ (t >> 14)) / 4294967296.0; };
}
inline Dice chance() { return [r = std::mt19937(std::random_device{}())]() mutable { return r() / 4294967296.0; }; }
inline uint32_t seedOf(const std::string& s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h; }
template <class T> std::vector<T> shuffle(std::vector<T> a, const Dice& r) { for (size_t i = a.size() - 1; i > 0; --i) std::swap(a[i], a[static_cast<size_t>(r() * (i + 1))]); return a; }

inline std::string layoutName(const EngineSpec& e) {
    const int c = static_cast<int>(e.cyl.size()), n = e.kind == Kind::Rotary ? c / 3 : c; static const char* rotor[] = {"", "Single", "Twin", "Three", "Four"}; const std::string k = std::to_string(n);
    return e.kind == Kind::Rotary ? std::string(rotor[std::min(4, n)]) + "-rotor" : e.layout == Layout::Radial ? "Radial " + k : n == 1 ? "Single" : e.layout == Layout::Inline ? "Inline " + k : e.layout == Layout::Flat ? "Flat " + k : e.narrow > 0 ? "W" + k : e.bankAngle < 30 ? "VR" + k : "V" + k;
}
// How alike two engines sound, roughly: same layout, same breathing, same kind of revs.
inline double alike(const EngineSpec& a, const EngineSpec& b) {
    double s = 0; if (layoutName(a) == layoutName(b)) s += 4; else if (a.cyl.size() == b.cyl.size() && a.kind == b.kind) s += 2;
    if (a.family == b.family) s += 2;
    if (a.blown == b.blown) s += 1;
    if (a.diesel == b.diesel) s += 1;
    return s - std::fabs(std::log(a.redline / b.redline)) * 2;
}
struct Question { int answer; std::vector<int> options; };
inline std::vector<Question> makeRound(const std::vector<EngineSpec>& g, size_t count, bool hard, const Dice& r) {
    std::vector<int> all(g.size()); for (size_t i = 0; i < all.size(); ++i) all[i] = static_cast<int>(i);
    auto list = shuffle(all, r); list.resize(std::min(count, list.size())); std::vector<Question> out;
    for (int answer : list) {
        std::vector<std::pair<double, int>> near; for (int e : all) if (e != answer) near.push_back({alike(g[answer], g[e]) + r() * 2.5, e});
        std::stable_sort(near.begin(), near.end(), [](auto& a, auto& b) { return a.first > b.first; }); std::vector<int> others, wrong; for (auto& q : near) others.push_back(q.second);
        if (hard) wrong.assign(others.begin(), others.begin() + 5);
        else {
            wrong = {others[static_cast<size_t>(r() * 4)]}; std::set<std::string> seen{layoutName(g[answer]), layoutName(g[wrong[0]])};
            for (int e : shuffle(std::vector<int>(others.begin() + 6, others.end()), r)) { if (wrong.size() == 5) break; const auto n = layoutName(g[e]); if (seen.count(n) && seen.size() < 6) continue; seen.insert(n); wrong.push_back(e); }
            for (int e : others) { if (wrong.size() == 5) break; if (std::find(wrong.begin(), wrong.end(), e) == wrong.end()) wrong.push_back(e); }
        }
        std::vector<int> opts{answer}; opts.insert(opts.end(), wrong.begin(), wrong.end()); out.push_back({answer, shuffle(opts, r)});
    }
    return out;
}

enum Mode { Daily, Easy, Hard, Endless };
enum Phase { Menu, Ask, Told, Over };

class Game {
public:
    Phase phase = Menu; Mode mode = Easy; int at = 0, score = 0, points = 0, picked = -1; bool hinted = false; std::string marks, day;
    const Question& now() const { return round[at]; }
    int size() const { return static_cast<int>(round.size()); }
    int right() const { int n = 0; for (char c : marks) n += c != 'n'; return n; }

    void begin(const std::vector<EngineSpec>& g, Mode m, const std::string& today) {
        mode = m; day = today; const Dice r = m == Daily ? dice(seedOf("firing-order " + today)) : chance();
        round = m == Daily ? makeRound(g, 5, false, r) : makeRound(g, m == Endless ? g.size() : 10, m != Easy, r); at = 0; score = 0; marks.clear(); ask();
    }
    void answer(int engine) {
        if (phase != Ask) return;
        const bool ok = engine == now().answer; const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - asked).count();
        points = ok ? static_cast<int>(std::floor((100 + std::max(0.0, 50 - secs * 2)) / (hinted ? 2 : 1) + 0.5)) : 0; score += points; marks += ok ? (hinted ? 'h' : 'y') : 'n'; picked = engine; phase = Told;
    }
    bool last() const { return at + 1 >= size() || (mode == Endless && !marks.empty() && marks.back() == 'n'); }
    void next() { if (last()) phase = Over; else { ++at; ask(); } }
    std::string verdict() const { const double f = marks.empty() ? 0 : static_cast<double>(right()) / marks.size(); return f >= 1 ? "Every single one." : f >= 0.7 ? "You have good ears." : f >= 0.4 ? "Not bad at all." : "They get easier the more you listen."; }
    std::string share() const {
        static const char* names[] = {"", "easy ten", "hard ten", "endless"}; std::string t = "Manifold, " + (mode == Daily ? day : std::string(names[mode])) + ": " + std::to_string(right()) + " of " + std::to_string(marks.size()) + ", " + std::to_string(score) + " points\n";
        for (char c : marks) t += c == 'y' ? "\xF0\x9F\x9F\xA9" : c == 'h' ? "\xF0\x9F\x9F\xA8" : "\xF0\x9F\x9F\xA5";
        return t;
    }

private:
    std::vector<Question> round; std::chrono::steady_clock::time_point asked;
    void ask() { phase = Ask; hinted = false; picked = -1; points = 0; asked = std::chrono::steady_clock::now(); }
};

}  // namespace quiz
