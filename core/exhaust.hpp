// SPDX-License-Identifier: MIT
// The exhaust system as parts you can swap. fitExhaust() turns the parts into the list of
// pipe sections the simulation runs, so a new muffler changes the sound because it changes the
// pipe, not because a filter was put over it.
#pragma once
#include "dsp.hpp"

enum class Part { Pipe, Collector, Turbo, Cat, Resonator, Muffler, Tip, Chamber };

struct PipeSpec {
    double len, dia, lossHz, gain;              // metres, metres, Hz, 0..1 per pass
    double res = 0;                             // flow resistance at the inlet, in units of the section's own impedance
    Part   part = Part::Pipe;
    bool   valved = false;                      // an exhaust valve opens a straight path past this section
};

// The system the car left the factory with.
struct Line {
    double col = 0.25, front = 0.55, mid = 1.50, rear = 0.50;   // metres
    double dia = 0.063, tip = 0.075;                            // metres
    double quiet = 1.0;                         // how hard the factory muffler works
    bool   cats = true, resonator = true, valve = false;
    double valveRpm = 0.5;                      // share of redline where the valve opens by itself
    int    cross = 0;                           // 0 none, 1 X-pipe, 2 H-pipe
    double crossMix = 0.4;
    bool   fixed = false;                       // odd ones (two-strokes, aircraft): use EngineSpec::exhaust as written
};

// What is bolted on now. All zeros is the factory car.
struct Parts {
    int manifold = 0;                           // 0 factory, 1 equal-length, 2 long-tube
    int cat = 0;                                // 0 factory, 1 high-flow, 2 none
    int mid = 0;                                // 0 factory, 1 resonator delete, 2 X-pipe, 3 H-pipe
    int muffler = 0;                            // 0 factory, 1 sport, 2 race, 3 none
    int exit = 0;                               // 0 rear, 1 side, 2 open headers
    int valve = 0;                              // 0 automatic, 1 open, 2 closed
    int metal = 0;                              // 0 stainless, 1 titanium, 2 mild steel
    int intake = 0;                             // 0 factory airbox, 1 cold air intake: an open filter on a wider pipe
    double pipe = 1.0, tip = 1.0;               // diameter scales
    bool stock() const { return !manifold && !cat && !mid && !muffler && !exit && !valve && !metal && !intake && pipe == 1.0 && tip == 1.0; }
};

struct Fitted {
    std::vector<PipeSpec> pipes;                // per bank, collector to tip
    int    crossAfter = -1;
    double crossMix = 0;
    double back = 0;                            // steady back pressure at full flow, bar
    double pops = 1;                            // a catalyst swallows unburnt fuel, an open pipe shows it off
};

static Fitted fitExhaust(const Line& L, const std::vector<PipeSpec>& asWritten, int banks, bool turbo, const Parts& p) {
    Fitted f;
    if (L.fixed) {
        for (const PipeSpec& s : asWritten) {
            const bool box = s.part == Part::Muffler || s.part == Part::Resonator || s.part == Part::Cat;
            if (box && (p.exit == 2 || (s.part == Part::Muffler && p.muffler == 3))) continue;
            f.pipes.push_back(s);
            PipeSpec& q = f.pipes.back();
            if (s.part == Part::Muffler && p.muffler == 1) { q.lossHz *= 1.7; q.gain = std::min(0.99, q.gain * 1.045); q.res *= 0.4; }
            if (s.part == Part::Muffler && p.muffler == 2) { q.lossHz *= 2.6; q.gain = 0.985; q.res = 0; }
            if (s.part == Part::Tip) q.dia *= p.tip;
        }
        for (const PipeSpec& q : f.pipes) if (q.part == Part::Muffler) f.back += 0.05 + 0.4 * q.res;
        if (f.pipes.empty()) f.pipes.push_back(asWritten.front());
        if (banks > 1 && L.cross && f.pipes.size() > 2) { f.crossAfter = 1; f.crossMix = L.crossMix; }
        f.pops = p.exit == 2 || p.muffler == 3 ? 1.3 : 1;
        return f;
    }

    const double d = L.dia * p.pipe;
    auto add = [&](PipeSpec s) { f.pipes.push_back(s); };
    // The turbine takes energy out of every pulse and blurs what is left.
    if (turbo) add({0.16, L.dia * 0.85, 4200, 0.86, 0.25, Part::Turbo});
    if (p.exit == 2) {
        add({L.col + 0.12, L.dia * 1.12, 14000, 0.99, 0, Part::Collector});
        add({0.10, L.dia * 1.15, 15000, 0.99, 0, Part::Tip});
        f.pops = 1.4;
        return f;
    }

    add({L.col, d, 9000, 0.975, 0, Part::Collector});
    const int cat = L.cats ? p.cat : 2;
    // A catalyst is thousands of hair-thin channels: it resists the flow and eats the treble.
    if (cat == 0) add({0.13, d * 1.8, 2600, 0.84, 0.35, Part::Cat});
    if (cat == 1) add({0.10, d * 1.6, 5200, 0.94, 0.14, Part::Cat});
    f.pops = cat == 0 ? 0.55 : cat == 1 ? 0.85 : 1.15;

    const double wide = 1 / (p.pipe * p.pipe * p.pipe * p.pipe);          // twice the pipe, a sixteenth of the resistance
    f.back = wide * (cat == 0 ? 0.13 : cat == 1 ? 0.06 : 0.0) + 0.02 * wide;
    const bool side = p.exit == 1;
    add({L.front + (cat == 2 ? 0.12 : 0), d, 9000, 0.98, 0, Part::Pipe});
    const int cross = p.mid == 2 ? 1 : p.mid == 3 ? 2 : L.cross;
    if (banks > 1 && cross) {
        f.crossAfter = static_cast<int>(f.pipes.size()) - 1;
        f.crossMix = cross == 1 ? std::max(0.55, L.crossMix) : 0.28;
        if (p.mid == 0) f.crossMix = L.crossMix;
    }
    if (L.resonator && p.mid == 0) add({0.30, d * 1.7, 5200, 0.95, 0.04, Part::Resonator});
    add({side ? L.mid * 0.4 : L.mid, d, 9000, 0.975, 0, Part::Pipe});

    const bool v = L.valve;
    if (p.muffler == 0) {                       // chambers of different sizes with a narrow pipe between them
        const double q = L.quiet;
        add({0.18 + 0.05 * q, d * (1.5 + 1.0 * q), 3400 / (0.4 + 0.6 * q), 0.95 - 0.05 * q, 0.06 * q, Part::Muffler, v});
        add({0.09, d * 0.82, 6000, 0.97, 0, Part::Muffler, v});
        add({0.12 + 0.07 * q, d * (1.4 + 0.8 * q), 3800 / (0.4 + 0.6 * q), 0.95 - 0.04 * q, 0, Part::Muffler, v});
    }
    if (p.muffler == 1) add({0.38, d * 1.9, 5200, 0.96, 0.03, Part::Muffler, v});     // one packed chamber
    if (p.muffler == 2) add({0.34, d * 1.35, 8500, 0.98, 0, Part::Muffler});          // straight through, thin packing
    if (L.resonator && p.mid == 0) f.back += 0.02 * wide;
    f.back += wide * (p.muffler == 0 ? 0.13 * L.quiet : p.muffler == 1 ? 0.045 : p.muffler == 2 ? 0.02 : 0.0);
    add({side ? 0.15 : L.rear, d * 0.97, 9500, 0.98, 0, Part::Pipe});
    add({0.11, L.tip * p.tip, 13000, 0.99, 0, Part::Tip});
    return f;
}
