// SPDX-License-Identifier: MIT
// What a turbo and a supercharger sing. Both are worked out as the pressure that one turn of the wheel, or of the rotors,
// pushes into the intake: blades and lobes that are never quite alike. How fast they turn does the rest.
#pragma once
#include "dsp.hpp"

// How a supercharger is built. The figures are the maker's where they are known.
struct Rotors {
    enum Type { Roots, Screw, Wheel } type = Roots;      // Wheel: a centrifugal one, like a turbo's compressor on gears
    double ratio = 2;                                    // turns for each turn of the crank
    int    pockets = 6;                                  // of air let out in each turn: two rotors of three lobes make six. For a wheel, its blades
    std::array<double, 9> tone{{1, 0.4, 0.2, 0.1, 0.05, 0, 0, 0, 0}};      // the pocket's note and its overtones
    double uneven = 0.1;                                 // how much one pocket differs from the next
    int    teeth = 30; double mesh = 0.08;               // the gears that keep the rotors apart, or a toothed belt
    std::array<double, 3> pair{{0, 0, 0}};               // the two rotors take turns and do not let out quite the same air: notes halfway between the overtones, 1.5, 2.5 and 3.5 times the pocket's
    double full = 0;                                     // a wheel on gears whose pressure grows with the square of the revs: the share of the redline at which it is all there. 0: a governor keeps it the same
    bool   bypass = true;                                // a valve that lets the air go round in a circle while there is vacuum behind the throttle. Vacuum works it, or the computer does at the same moments
    bool   electric = false;                             // it is the computer
    int    stages = 1;                                   // wheels one after the other. The first is drawn
};

// One turn, as a table.
struct Turn {
    static constexpr int N = 4096;
    std::vector<float> at = std::vector<float>(N + 1, 0.0f);
    void add(int order, double much, double phase) { for (int i = 0; i <= N; ++i) at[i] += static_cast<float>(much * std::sin(2 * PI * std::fmod(static_cast<double>(order) * i / N, 1.0) + phase)); }
    double operator()(double u) const { const double x = u * N; const int i = std::min(N - 1, static_cast<int>(x)); return at[i] + (at[i + 1] - at[i]) * (x - i); }
};

static Turn rotorTurn(const Rotors& r, Rng& luck) {
    Turn t;
    for (int k = 0; k < 9; ++k) if (r.tone[k] > 0) {
        const int order = r.pockets * (k + 1); const double p = 6.28 * luck.uni(), a = r.tone[k];
        t.add(order, a, p);
        for (int j = 1; j <= r.pockets / 2; ++j) for (int side : {-j, j}) t.add(order + side, a * r.uneven * (0.6 + 0.8 * luck.uni()) / j, 6.28 * luck.uni());      // no two pockets alike: weaker notes a turn apart, on both sides
    }
    for (int k = 0; k < 3; ++k) if (r.pair[k] > 0) t.add(r.pockets * (k + 1) + r.pockets / 2, r.pair[k], 6.28 * luck.uni());
    if (r.mesh > 0) { t.add(r.teeth, r.mesh, 0); t.add(r.teeth - 1, 0.25 * r.mesh, 1); t.add(r.teeth + 1, 0.25 * r.mesh, 2); t.add(2 * r.teeth, 0.3 * r.mesh, 0.5); }
    return t;
}
// A compressor wheel. Slow, it sings its blades and what is left of its imbalance. Once the blade tips near the speed of sound each drags
// a small shock of its own along, and because no two are alike the note breaks up into many: the buzz saw of a jet engine.
static Turn wheelTurn(int blades, bool shocks, Rng& luck) {
    Turn t;
    if (!shocks) {
        t.add(1, 1, 0); t.add(2, 0.30, 1.1); t.add(3, 0.12, 2.3);
        t.add(blades, 0.55, 0.4); t.add(blades - 1, 0.10, 1.9); t.add(blades + 1, 0.10, 0.7); t.add(blades - 2, 0.16, 2.6); t.add(2 * blades, 0.12, 1.3);
    } else for (int k = 1; k <= 2 * blades; ++k) t.add(k, (k == 1 ? 0.9 : 0.20 + 0.45 * luck.uni()) / std::pow(k, 0.35), 6.28 * luck.uni());
    return t;
}

// A band of noise whose middle can be moved at any moment without a click.
struct Sweep {
    double lo = 0, band = 0;
    double run(double x, double hz, double damp) { const double f = 2 * std::sin(PI * std::min(hz, SR / 7) / SR); lo += f * band; band += f * (x - lo - damp * band) + 1e-24; return band * damp; }
};
