// SPDX-License-Identifier: MIT
// The engines. Copy an entry, change the numbers, and give it an id of its own.
// Loudness is set automatically. Figures are from public specifications; pipe lengths and cam
// timings are estimates, tuned against the harmonics each engine is known for.
#pragma once
#include "engine.hpp"

static std::vector<double> even(int n, double cycle = 720) { return std::vector<double>(n, cycle / n); }

// Which bank a cylinder sits in, and how far along the crank.
static int sideOf(const EngineSpec& s, int num, int n) {
    if (s.layout != Layout::V && s.layout != Layout::Flat) return 0;
    if (s.numbering == Numbering::Along) return 0;
    if (s.numbering == Numbering::Corners) return (num - 1) % 3 ? 1 : 0;
    return s.numbering == Numbering::Alternate ? (num - 1) % 2 : (num > n / 2 ? 1 : 0);
}
[[maybe_unused]] static int slotOf(const EngineSpec& s, int num, int n) {
    if (s.layout == Layout::Radial) return 0;
    if (s.layout != Layout::V && s.layout != Layout::Flat) return num - 1;
    return s.numbering == Numbering::Alternate ? (num - 1) / 2 : (num - 1) % (n / 2);
}

// Sets the cylinders from a firing order. header: length for cylinder 1, 2, 3...  gaps: crank
// degrees from each firing to the next. merged: both banks share one exhaust.
static void fires(EngineSpec& s, const std::vector<int>& order, const std::vector<double>& header,
                  std::vector<double> gaps = {}, bool merged = false, double cycle = 720) {
    const int n = static_cast<int>(order.size());
    if (gaps.empty()) gaps = even(n, cycle);
    s.order = order; s.cyl.clear();
    double deg = 0;
    for (int i = 0; i < n; ++i) {
        const int num = order[i];
        s.cyl.push_back({deg, merged ? 0 : sideOf(s, num, n), header[(num - 1) % header.size()], -1});
        deg += gaps[i];
    }
}
// A Wankel: three faces per rotor, one port each. The cycle is 1080 degrees of the shaft.
static void rotors(EngineSpec& s, const std::vector<double>& phase, const std::vector<double>& header) {
    s.kind = Kind::Rotary; s.layout = Layout::Rotary; s.cyl.clear(); s.order.clear();
    for (size_t r = 0; r < phase.size(); ++r) for (int f = 0; f < 3; ++f) {
        s.cyl.push_back({std::fmod(phase[r] + f * 360.0, 1080.0), 0, header[r % header.size()], static_cast<int>(r)});
        s.order.push_back(static_cast<int>(r) + 1);
    }
}
static void vee(EngineSpec& s, double angle, Numbering n) { s.layout = angle >= 179 ? Layout::Flat : Layout::V; s.bankAngle = angle; s.numbering = n; }
static void turbo(EngineSpec& s, double bar, double spool, Valve v, double whistle = 1) { s.blown = Blown::Turbo; s.boostBar = bar; s.spool = spool; s.bov = v; s.whistle = whistle; }
static void cams(EngineSpec& s, double evo, double evc, double ivo, double ivc) { s.evo = evo; s.evc = evc; s.ivo = ivo; s.ivc = ivc; }
// dragArea: drag coefficient times frontal area, m2.
static void car(EngineSpec& s, double mass, double dragArea, double shift, double grip) { s.mass = mass; s.dragArea = dragArea; s.shiftTime = shift; s.grip = grip; }
// The gearbox as the maker lists it: meters the driven wheels roll per turn, final drive, first gear to top.
static void gears(EngineSpec& s, double roll, double last, const std::vector<double>& box) { s.gearing.clear(); for (double g : box) s.gearing.push_back(g * last / roll); s.gears = static_cast<int>(box.size()); }
// Or, where only road tests are known, the speed each gear reaches at the redline, km/h.
static void topSpeeds(EngineSpec& s, const std::vector<double>& kmh) { s.gearing.clear(); for (double v : kmh) s.gearing.push_back(s.redline * 0.06 / v); s.gears = static_cast<int>(kmh.size()); }
static void rear(EngineSpec& s, double dia) { s.rearEngine = true; s.line.dia = dia; s.line.resonator = false; }

static std::vector<EngineSpec> makeEngines() {
    std::vector<EngineSpec> list;
    auto add = [&](const char* id, const char* family, const char* name, const char* fullName, const char* code, const char* years,
                   const char* blurb, const char* note, const std::function<void(EngineSpec&)>& f) {
        EngineSpec s; s.id = id; s.family = family; s.name = name; s.car = fullName; s.code = code; s.years = years; s.blurb = blurb; s.note = note;
        f(s); list.push_back(s);
    };

    // ---- straight sixes ---------------------------------------------------------
    add("bmw-435i", "Sixes", "BMW 435i", "BMW 435i", "N55B30", "2013-2016", "3.0 turbo straight-six",
        "Six even pulses every two turns cancel the odd harmonics, so it hums where a V6 growls. One twin-scroll turbo smooths it further.", [](EngineSpec& s) {
        s.direct = true; s.hp = 306;
        fires(s, {1, 5, 3, 6, 2, 4}, {0.36, 0.27, 0.18, 0.18, 0.27, 0.36});
        s.liters = 2.98; s.boreStroke = 0.94; s.compression = 10.2; s.idle = 700; s.redline = 7000; s.inertia = 0.27; cams(s, 128, 374, 348, 586);
        s.headerDia = 0.040; s.line.dia = 0.070; s.line.tip = 0.080; s.line.quiet = 1.15; s.line.valve = true; s.line.valveRpm = 0.52;
        turbo(s, 0.75, 0.62, Valve::BlowOff, 0.6); s.crackle = 0.22; s.brap = 0.3; s.exLevel = 0.85; s.inLevel = 0.36; s.mechLevel = 0.16;
        car(s, 1600, 0.63, 0.09, 1); gears(s, 2.04, 2.813, {4.714, 3.143, 2.106, 1.667, 1.285, 1, 0.839, 0.667});
    });
    add("bmw-m3-e46", "Sixes", "BMW M3 E46", "BMW M3 (E46)", "S54B32", "2000-2006", "3.2 straight-six on six throttles",
        "Six throttle bodies sit right at the ports, so you hear each cylinder inhale. Thin-wall headers add the metallic rasp above 5,000.", [](EngineSpec& s) {
        s.hp = 338;
        fires(s, {1, 5, 3, 6, 2, 4}, {0.46, 0.43, 0.41, 0.42, 0.44, 0.47});
        s.liters = 3.25; s.boreStroke = 0.956; s.compression = 11.5; s.idle = 850; s.redline = 8000; s.inertia = 0.26; s.breath = 1.2; cams(s, 120, 384, 336, 602);
        s.headerDia = 0.044; s.line.dia = 0.060; s.line.cross = 0; s.line.quiet = 0.75; s.steep = 1.35; s.exNoise = 1.3; s.crackle = 0.12; s.popWindow = 0.8; s.runnerLen = 0.26; s.plenum = 1.6; s.ductLen = 0.30;
        s.inLevel = 0.62; car(s, 1570, 0.66, 0.2, 0.95); gears(s, 2.03, 3.62, {4.23, 2.53, 1.67, 1.23, 1, 0.83});
    });
    add("supra-mk4", "Sixes", "Toyota Supra", "Toyota Supra RZ (A80)", "2JZ-GTE", "1993-2002", "3.0 six, big single turbo",
        "A closed-deck iron six with one large turbo in place of the factory pair: slow to wake, then a deep, clean howl and a long blow-off.", [](EngineSpec& s) {
        s.hp = 600;
        fires(s, {1, 5, 3, 6, 2, 4}, {0.52, 0.47, 0.42, 0.44, 0.45, 0.50});
        s.liters = 3.0; s.boreStroke = 1.0; s.compression = 8.8; s.idle = 820; s.redline = 7800; s.inertia = 0.32;
        s.headerDia = 0.044; s.line.dia = 0.089; s.line.tip = 0.110; s.line.quiet = 0.65; s.line.cats = false; s.crackle = 0.35; s.popWindow = 1.2; s.sparkCut = true; s.exNoise = 1.2;
        turbo(s, 1.4, 1.35, Valve::BlowOff, 1.2); s.wakes = 1.4; s.vents = true; s.inLevel = 0.40; car(s, 1585, 0.62, 0.22, 0.95); gears(s, 1.96, 3.266, {3.827, 2.36, 1.685, 1.312, 1, 0.793});
    });
    add("skyline-r34", "Sixes", "Skyline GT-R R34", "Nissan Skyline GT-R (R34)", "RB26DETT", "1999-2002", "2.6 twin-turbo six",
        "Twin turbos, one per three cylinders, and six throttles. Lift off and the valves flutter as the boost gets out.", [](EngineSpec& s) {
        s.hp = 330;
        fires(s, {1, 5, 3, 6, 2, 4}, {0.24, 0.14, 0.22, 0.26, 0.16, 0.24});
        s.liters = 2.57; s.boreStroke = 1.17; s.compression = 8.5; s.idle = 950; s.redline = 8000; s.inertia = 0.20; s.breath = 1.1; cams(s, 122, 382, 340, 596);
        s.headerDia = 0.042; s.line.dia = 0.080; s.line.tip = 0.115; s.line.quiet = 0.9; s.steep = 1.25; s.crackle = 0.1; s.popWindow = 0.8; s.plenum = 4;
        turbo(s, 1.0, 0.85, Valve::Flutter, 1.3); s.turbos = 2; s.inLevel = 0.45; s.gearWhine = 0.12; car(s, 1635, 0.72, 0.2, 1.1); gears(s, 2.0, 3.545, {3.827, 2.36, 1.685, 1.312, 1, 0.793});
    });

    // ---- fives, fours, threes -----------------------------------------------------
    add("audi-quattro-s1", "Fives", "Audi Quattro S1", "Audi Sport Quattro S1 (Group B)", "2.1 20V Turbo", "1985-1986", "Group B five, anti-lag bangs",
        "Five cylinders fire every 144 degrees, so pulses overlap in a pattern that never settles: the warble. Anti-lag burns fuel in the manifold.", [](EngineSpec& s) {
        s.hp = 476;
        fires(s, {1, 2, 4, 5, 3}, {0.40, 0.52, 0.43, 0.46, 0.58});
        s.liters = 2.11; s.boreStroke = 0.94; s.compression = 7.8; s.idle = 1100; s.redline = 8000; s.inertia = 0.19; cams(s, 116, 386, 334, 600); s.burnVar = 0.07;
        s.headerDia = 0.044; s.line.dia = 0.080; s.line.tip = 0.080; s.line.cats = false; s.line.resonator = false; s.line.quiet = 0.2;
        s.steep = 1.25; s.crackle = 0.8; s.popWindow = 2; s.sparkCut = true; s.exNoise = 1.2; s.antiLag = true;
        turbo(s, 1.6, 1.2, Valve::Flutter, 1.2); s.inLevel = 0.45; s.gearWhine = 0.7; car(s, 1165, 0.9, 0.12, 0.95); topSpeeds(s, {68, 98, 128, 158, 189, 220}); s.squeal = 0.2; s.pedalTime = 0.14;
    });
    add("audi-rs3", "Fives", "Audi RS3", "Audi RS3", "DAZA 2.5 TFSI", "2017-today", "2.5 turbo five, seven-speed DSG",
        "The same 1-2-4-5-3 as the old Quattro, now with a dual-clutch box that lights a charge late on every shift: the brap.", [](EngineSpec& s) {
        s.direct = true; s.hp = 394;
        fires(s, {1, 2, 4, 5, 3}, {0.30, 0.21, 0.13, 0.22, 0.31});
        s.liters = 2.48; s.boreStroke = 0.889; s.compression = 10; s.idle = 780; s.redline = 7000; s.inertia = 0.27; cams(s, 126, 376, 346, 588);
        s.headerDia = 0.042; s.line.dia = 0.073; s.line.tip = 0.090; s.line.valve = true; s.line.valveRpm = 0.42; s.line.quiet = 1.0; s.steep = 1.1;
        s.crackle = 0.45; s.popWindow = 1.5; s.brap = 0.8; turbo(s, 1.35, 0.6, Valve::BlowOff, 0.8); s.inLevel = 0.38; car(s, 1590, 0.71, 0.06, 1.1); gears(s, 2.0, 1, {14.46, 8.71, 5.79, 4.15, 3.20, 2.63, 2.19});
    });
    add("golf-gti", "Fours", "VW Golf GTI Mk7", "Volkswagen Golf GTI (Mk7)", "EA888 Gen 3", "2013-2020", "2.0 turbo four, DSG",
        "Four pulses in two turns make a plain, buzzy note. The turbo mutes it, and the DSG's late spark puts a thud between gears.", [](EngineSpec& s) {
        s.direct = true; s.hp = 220;
        fires(s, {1, 3, 4, 2}, {0.16, 0.13, 0.13, 0.16});
        s.liters = 1.98; s.boreStroke = 0.89; s.compression = 9.6; s.idle = 760; s.redline = 6800; s.inertia = 0.225; cams(s, 128, 374, 348, 584);
        s.headerDia = 0.038; s.line.dia = 0.065; s.line.tip = 0.085; s.line.quiet = 1.4; s.brap = 0.45;
        turbo(s, 1.1, 0.5, Valve::BlowOff, 0.8); s.exLevel = 0.8; s.inLevel = 0.42; s.mechLevel = 0.2; car(s, 1400, 0.68, 0.06, 0.8); gears(s, 1.97, 1, {14.05, 8.73, 5.94, 4.38, 3.43, 2.89});
    });
    // From Meenic/firing-order #6 by HiggsWRX. There it is any EA888 hot hatch; here it is the CC with the first
    // generation, whose exhaust manifold is a casting of its own, so each port has its own pipe to the turbo.
    add("vw-cc", "Fours", "VW CC 2.0 TSI", "Volkswagen CC 2.0 TSI", "EA888 Gen 1", "2009-2012", "2.0 turbo four, modded: K04 at 32 psi, DSG",
        "Modded: a K04 turbo at 32 psi, water-methanol, a cold air intake and a catless downpipe. About 420 hp and 450 lb-ft. The turbo takes a moment, then whistles over a hard pull.", [](EngineSpec& s) {
        s.direct = true; s.hp = 200;
        fires(s, {1, 3, 4, 2}, {0.16, 0.12, 0.12, 0.16});
        s.liters = 1.98; s.boreStroke = 0.89; s.compression = 9.6; s.idle = 800; s.redline = 6800; s.inertia = 0.245; s.breath = 0.80;
        s.headerDia = 0.040; s.line.dia = 0.070; s.line.tip = 0.075; s.line.quiet = 1.4; s.steep = 0.95; s.brap = 0.4;
        turbo(s, 0.6, 0.65, Valve::BlowOff, 1.1); s.inLevel = 0.40; s.mechLevel = 0.22; car(s, 1520, 0.67, 0.08, 0.75); gears(s, 1.99, 1, {14.05, 8.73, 5.94, 4.38, 3.43, 2.89});
        s.kits = {{"K04 turbo", "The bigger turbo from the quick Audis, mapped to suit. It wakes later, then pulls all the way to the top.",
                   {{"boost", 1.45}, {"spool", 0.8}, {"whistle", 1.35}, {"redline", 7000}, {"crackle", 0.2}, {"brap", 0.6}}, {}},
                  // Adam's own car, and how the CC comes in the list: 32 psi, about 420 hp and 450 lb-ft. s.hp stays the factory's, which the scale goes by.
                  {"K04 Extreme", "32 psi on the K04, water-methanol, a cold air intake and a catless downpipe, all through the factory muffler.",
                   {{"boost", 2.2}, {"spool", 0.8}, {"whistle", 1.6}, {"redline", 7000}, {"crackle", 0.35}, {"popWindow", 1.4}, {"brap", 0.7}, {"water", 1}, {"bov", 3}},
                   {{"cat", 2}, {"intake", 1}}, 420}};
    });
    add("evo-ix", "Fours", "Mitsubishi Evo IX", "Mitsubishi Lancer Evolution IX", "4G63T", "2005-2007", "2.0 turbo four with flutter",
        "An iron-block four at high boost. Hard, flat and angry, with flutter when you lift.", [](EngineSpec& s) {
        s.hp = 286;
        fires(s, {1, 3, 4, 2}, {0.34, 0.27, 0.29, 0.36});
        s.liters = 2.0; s.boreStroke = 0.966; s.compression = 8.8; s.idle = 850; s.redline = 7300; s.inertia = 0.18; cams(s, 120, 384, 338, 598); s.burnVar = 0.05;
        s.headerDia = 0.043; s.line.dia = 0.076; s.line.tip = 0.100; s.line.quiet = 0.9; s.steep = 1.15; s.crackle = 0.1; s.popWindow = 0.8;
        turbo(s, 1.4, 0.8, Valve::Flutter, 1.2); s.inLevel = 0.40; s.gearWhine = 0.15; car(s, 1485, 0.79, 0.2, 1.1); gears(s, 1.99, 4.583, {2.909, 1.944, 1.434, 1.1, 0.868, 0.693});
    });
    // Ford's own figures, with the driver in it. Fifth and sixth run on a final drive of their own, so each gear is written with it. The exhaust ports meet inside
    // the head. Idle, the fall of the revs and the overtones without a muffler were compared with a recording of a real one.
    add("focus-rs", "Fours", "Ford Focus RS", "Ford Focus RS (Mk3)", "2.3 EcoBoost", "2016-2018", "2.3 turbo four, factory pops",
        "The exhaust ports join inside the head, so short, equal pipes give a deep, even four. A valve in the tailpipe opens it up, and Ford tuned in burbles when you lift.", [](EngineSpec& s) {
        s.direct = true; s.hp = 350;
        fires(s, {1, 3, 4, 2}, {0.15, 0.11, 0.11, 0.15});
        s.liters = 2.264; s.boreStroke = 0.931; s.compression = 9.4; s.idle = 900; s.redline = 6800; s.inertia = 0.275; cams(s, 126, 376, 346, 586);
        s.headerDia = 0.042; s.line.dia = 0.076; s.line.tip = 0.110; s.line.valve = true; s.line.valveRpm = 0.42; s.line.quiet = 0.85; s.steep = 1.12;
        s.crackle = 0.5; s.popWindow = 1.4; turbo(s, 1.55, 0.65, Valve::BlowOff, 0.85); s.inLevel = 0.42; s.mechLevel = 0.18; car(s, 1600, 0.80, 0.2, 1.1);
        gears(s, 2.0, 1, {13.128, 7.931, 5.367, 4.181, 3.336, 2.787});
    });
    add("mini-r53", "Fours", "Mini Cooper S R53", "Mini Cooper S (R53)", "W11 1.6 supercharged", "2005-2006", "1.6 four, supercharger whine",
        "A belt turns two rotors twice as fast as the engine, twelve gulps of air per turn of the crank: the whine. Lift, and a bypass opens and hushes it.", [](EngineSpec& s) {
        s.hp = 168;
        fires(s, {1, 3, 4, 2}, {0.34, 0.27, 0.27, 0.34});
        s.liters = 1.598; s.boreStroke = 0.897; s.compression = 8.3; s.idle = 800; s.redline = 6950; s.inertia = 0.17; cams(s, 126, 374, 348, 584);
        s.headerDia = 0.038; s.line.dia = 0.057; s.line.tip = 0.075; s.line.quiet = 1.0; s.steep = 1.05; s.crackle = 0.15; s.popWindow = 0.8; s.exLevel = 0.85;
        s.blown = Blown::Roots; s.boostBar = 0.7; s.rotors = {Rotors::Roots, 2.06, 6, {{1, 0.50, 0.32, 0.20, 0.06, 0, 0, 0, 0}}, 0.14, 30, 0.07}; s.rotors.pair = {{0.45, 0.12, 0.20}}; s.whistle = 1.7; s.inLevel = 0.42;
        car(s, 1215, 0.70, 0.2, 0.85); topSpeeds(s, {62, 102, 140, 172, 207, 253});
        // 14.5 psi is what a tuner measured with a smaller pulley on a stock car. What was done to the film's cars isn't known.
        s.kits = {{"The Italian Job (2003) spec", "A smaller pulley and a new belt for 14.5 psi, and a sport exhaust. Our idea of the film's Minis. The whine sits higher than stock.",
                   {{"boost", 1.0}, {"crackle", 0.3}}, {{"muffler", 1}}}};
    });
    add("honda-s2000", "Fours", "Honda S2000", "Honda S2000 (AP1)", "F20C", "1999-2003", "2.0 four, VTEC, 9,000 rpm",
        "Two engines in one: at 6,000 rpm it switches to a second, wilder set of cam lobes and the note hardens at once.", [](EngineSpec& s) {
        s.hp = 240;
        fires(s, {1, 3, 4, 2}, {0.52, 0.50, 0.50, 0.52});
        s.liters = 2.0; s.boreStroke = 1.036; s.compression = 11.7; s.idle = 850; s.redline = 9000; s.inertia = 0.17; s.breath = 1.0; cams(s, 128, 372, 350, 584);
        s.camRpm = 6000; s.cam2 = 14; s.camLift = 1.35;
        s.headerDia = 0.043; s.line.dia = 0.060; s.line.tip = 0.075; s.line.quiet = 0.75; s.steep = 1.15; s.crackle = 0.05; s.popWindow = 0.6; s.runnerLen = 0.24; s.inLevel = 0.70; car(s, 1320, 0.64, 0.18, 0.95); gears(s, 1.95, 4.756, {3.133, 2.045, 1.481, 1.161, 0.97, 0.81});
    });
    add("integra-type-r", "Fours", "Integra Type R DC5", "Honda Integra Type R (DC5)", "K20A", "2001-2006", "2.0 four, i-VTEC, 8,400 rpm",
        "Induction noise leads here: a short intake and big cams make it bark through the airbox past 5,800.", [](EngineSpec& s) {
        s.hp = 217;
        fires(s, {1, 3, 4, 2}, {0.60, 0.66, 0.64, 0.62});
        s.liters = 2.0; s.boreStroke = 1.0; s.compression = 11.5; s.idle = 850; s.redline = 8400; s.inertia = 0.165; s.breath = 1.05; cams(s, 127, 374, 348, 588);
        s.camRpm = 5800; s.cam2 = 11; s.camLift = 1.28;
        s.headerDia = 0.042; s.line.dia = 0.060; s.line.quiet = 0.85; s.crackle = 0.05; s.popWindow = 0.6; s.inLevel = 0.62; car(s, 1255, 0.64, 0.18, 0.8); gears(s, 1.93, 4.785, {3.266, 2.13, 1.517, 1.212, 0.972, 0.78});
    });
    add("ae86", "Fours", "Toyota AE86", "Toyota Sprinter Trueno (AE86)", "4A-GE on throttle bodies", "1983-1987", "1.6 twin-cam on four throttles",
        "Open trumpets on each port: more intake than exhaust, and a cam that stumbles at idle.", [](EngineSpec& s) {
        s.hp = 160;
        fires(s, {1, 3, 4, 2}, {0.62, 0.60, 0.60, 0.62});
        s.liters = 1.59; s.boreStroke = 1.052; s.compression = 11; s.idle = 1000; s.redline = 8000; s.inertia = 0.11; s.breath = 1.15; cams(s, 114, 390, 330, 606); s.burnVar = 0.06;
        s.headerDia = 0.040; s.line.dia = 0.054; s.line.tip = 0.080; s.line.cats = false; s.line.quiet = 0.45; s.steep = 1.25; s.crackle = 0.25; s.carburetor = true;
        s.runnerLen = 0.22; s.plenum = 0.9; s.ductLen = 0.12; s.inLevel = 0.95; car(s, 1010, 0.65, 0.18, 0.8); gears(s, 1.79, 4.3, {3.587, 2.022, 1.384, 1, 0.861});
    });
    add("mx5-na", "Fours", "Mazda MX-5 NA", "Mazda MX-5 (NA)", "B6-ZE", "1989-1993", "1.6 four, light and rorty",
        "Mazda tuned the exhaust to sound like an old British roadster. A tubular header helps.", [](EngineSpec& s) {
        s.hp = 115;
        fires(s, {1, 3, 4, 2}, {0.55, 0.50, 0.52, 0.57});
        s.liters = 1.6; s.boreStroke = 0.933; s.compression = 9.4; s.idle = 850; s.redline = 7200; s.inertia = 0.16; cams(s, 126, 376, 346, 588);
        s.headerDia = 0.038; s.line.dia = 0.050; s.line.tip = 0.060; s.line.quiet = 0.7; s.crackle = 0.05; s.popWindow = 0.6; s.inLevel = 0.45; s.mechLevel = 0.2; car(s, 1030, 0.65, 0.18, 0.85); gears(s, 1.79, 4.3, {3.136, 1.888, 1.33, 1, 0.814});
    });
    add("golf-tdi", "Fours", "VW Golf 1.9 TDI", "Volkswagen Golf 1.9 TDI (Mk4)", "1.9 PD", "1999-2004", "1.9 pump-injector diesel",
        "No spark: fuel sprayed in at enormous pressure lights all at once, and that first bang is the clatter.", [](EngineSpec& s) {
        s.hp = 130;
        s.diesel = true; fires(s, {1, 3, 4, 2}, {0.24, 0.25, 0.20, 0.21});
        s.liters = 1.9; s.boreStroke = 0.83; s.compression = 19; s.idle = 900; s.redline = 4700; s.inertia = 0.28; s.breath = 0.85; cams(s, 128, 372, 348, 578); s.burnVar = 0.05;
        s.headerDia = 0.036; s.line.dia = 0.055; s.line.tip = 0.055; s.line.quiet = 1.1; s.steep = 0.8; s.vanes = true; turbo(s, 1.2, 0.75, Valve::None, 0.8);
        s.inLevel = 0.32; s.mechLevel = 0.50; s.plain = true; s.pumpInjector = true; car(s, 1385, 0.66, 0.25, 0.75); gears(s, 1.97, 1, {13.0, 7.2, 4.57, 3.37, 2.69, 2.25}); s.block = {{800, 1750, 3300}};
    });
    // Gears and weight are Toyota's own; fifth and sixth run on a final drive of their own.
    add("gr-yaris", "Threes", "Toyota GR Yaris", "Toyota GR Yaris", "G16E-GTS", "2024-today", "1.6 turbo triple, four-wheel drive",
        "Three cylinders fire every 240 degrees, a slower beat than any four's: that is the growl. A turbo right on the head swaps the bark for a whoosh.", [](EngineSpec& s) {
        s.direct = true; s.hp = 276;
        fires(s, {1, 2, 3}, {0.17, 0.12, 0.18});
        s.liters = 1.618; s.boreStroke = 0.975; s.compression = 10.5; s.idle = 850; s.redline = 7000; s.inertia = 0.19; s.breath = 0.72; cams(s, 126, 376, 346, 588); s.burnVar = 0.045;
        s.headerDia = 0.042; s.line.dia = 0.070; s.line.tip = 0.090; s.line.quiet = 0.6; s.steep = 1.35; s.crackle = 0.2; s.popWindow = 0.8;
        turbo(s, 1.6, 0.6, Valve::BlowOff, 0.75); s.inLevel = 0.42; car(s, 1370, 0.77, 0.2, 1.1); gears(s, 1.97, 1, {13.94, 8.82, 6.05, 4.58, 3.62, 3.02});
    });

    // ---- V6 and VR6 ------------------------------------------------------------------
    add("alfa-156-gta", "Sixes", "Alfa 156 GTA", "Alfa Romeo 156 GTA", "3.2 Busso V6", "2002-2005", "3.2 V6, chrome runners",
        "An even-firing 60-degree V6 with long, separate intake runners that sing. Two rows of three, a third apart.", [](EngineSpec& s) {
        s.hp = 247;
        vee(s, 60, Numbering::Split); fires(s, {1, 4, 2, 5, 3, 6}, {0.36, 0.33, 0.38, 0.40, 0.36, 0.42});
        s.liters = 3.18; s.boreStroke = 1.19; s.compression = 10.5; s.idle = 800; s.redline = 7000; s.inertia = 0.265; s.breath = 1.05; cams(s, 122, 380, 342, 596);
        s.headerDia = 0.042; s.line.dia = 0.056; s.line.cross = 1; s.line.crossMix = 0.85; s.line.quiet = 0.95; s.steep = 1.15; s.crackle = 0.1; s.popWindow = 0.8; s.runnerLen = 0.42; s.inLevel = 0.62; car(s, 1485, 0.65, 0.22, 0.78); gears(s, 1.96, 3.684, {3.5, 2.235, 1.52, 1.156, 0.971, 0.818});
    });
    add("nissan-350z", "Sixes", "Nissan 350Z", "Nissan 350Z", "VQ35DE", "2002-2006", "3.5 V6, brassy and raspy",
        "Two short, separate exhausts join late. The mismatch between them is the trombone rasp people love or hate.", [](EngineSpec& s) {
        s.hp = 287;
        vee(s, 60, Numbering::Alternate); fires(s, {1, 2, 3, 4, 5, 6}, {0.28, 0.44, 0.26, 0.38, 0.30, 0.33});
        s.liters = 3.5; s.boreStroke = 1.173; s.compression = 10.3; s.idle = 700; s.redline = 6600; s.inertia = 0.34; cams(s, 124, 378, 344, 592);
        s.headerDia = 0.044; s.line.dia = 0.058; s.line.quiet = 0.55; s.line.cross = 2; s.line.crossMix = 0.3; s.steep = 1.45; s.exNoise = 1.4; s.crackle = 0.12; s.popWindow = 0.8; s.inLevel = 0.36; car(s, 1595, 0.61, 0.22, 0.92); gears(s, 2.07, 3.538, {3.794, 2.324, 1.624, 1.271, 1, 0.794});
    });
    add("nissan-gtr", "Sixes", "Nissan GT-R R35", "Nissan GT-R (R35)", "VR38DETT", "2007-2024", "3.8 twin-turbo V6",
        "Two turbos close to the block and a dual-clutch box. More machine than music: whoosh, gear whine and a flat, hard bark.", [](EngineSpec& s) {
        s.hp = 565;
        vee(s, 60, Numbering::Alternate); fires(s, {1, 2, 3, 4, 5, 6}, {0.24, 0.13, 0.22, 0.24, 0.14, 0.26});
        s.liters = 3.8; s.boreStroke = 1.08; s.compression = 9; s.idle = 750; s.redline = 7100; s.inertia = 0.32; cams(s, 124, 378, 344, 592);
        s.headerDia = 0.044; s.line.dia = 0.070; s.line.tip = 0.100; s.line.cross = 1; s.line.crossMix = 0.75; s.line.quiet = 1.0; s.steep = 1.1; s.crackle = 0.12; s.popWindow = 0.8; s.brap = 0.3;
        turbo(s, 0.95, 0.65, Valve::BlowOff, 1.0); s.turbos = 2; s.inLevel = 0.46; s.gearWhine = 0.45; s.mechLevel = 0.24; car(s, 1815, 0.6, 0.06, 1.2); gears(s, 2.17, 3.7, {4.056, 2.301, 1.595, 1.248, 1.001, 0.796});
    });
    add("golf-vr6", "Sixes", "VW Golf VR6", "Volkswagen Golf VR6 (Mk3)", "2.8 VR6", "1992-1997", "2.8 narrow-angle six",
        "Six cylinders staggered 15 degrees apart under one head. Every port is a different length, which gives the hollow, growling moan.", [](EngineSpec& s) {
        s.hp = 172;
        vee(s, 15, Numbering::Alternate); fires(s, {1, 5, 3, 6, 2, 4}, {0.30, 0.47, 0.28, 0.45, 0.31, 0.49}, {}, true);
        s.liters = 2.8; s.boreStroke = 0.897; s.compression = 10; s.idle = 720; s.redline = 6500; s.inertia = 0.28; cams(s, 125, 377, 345, 590);
        s.headerDia = 0.041; s.line.dia = 0.063; s.line.quiet = 0.65; s.steep = 1.15; s.crackle = 0.05; s.popWindow = 0.6; s.runnerLen = 0.36; s.inLevel = 0.62; car(s, 1285, 0.66, 0.24, 0.75); gears(s, 1.81, 3.39, {3.3, 1.944, 1.308, 1.034, 0.838});
    });
    add("f1-v6-hybrid", "Racing", "F1 V6 hybrid", "Formula 1 car (2014-2025)", "1.6 V6 Turbo Hybrid", "2014-2025", "1.6 V6, one huge turbo",
        "Three crankpins for six cylinders, so pulses land 90 and 150 degrees apart. The turbine swallows most of the scream.", [](EngineSpec& s) {
        s.direct = true; s.hp = 850;
        vee(s, 90, Numbering::Split); fires(s, {1, 4, 2, 5, 3, 6}, {0.42, 0.42, 0.42, 0.42, 0.42, 0.42}, {90, 150, 90, 150, 90, 150}, true);
        s.liters = 1.6; s.boreStroke = 1.51; s.compression = 16; s.idle = 4000; s.redline = 12500; s.inertia = 0.1; s.breath = 1.3; cams(s, 118, 388, 332, 602); s.rodRatio = 2.2; s.friction = 1.4;
        s.headerDia = 0.044; s.line.dia = 0.095; s.line.tip = 0.110; s.line.cats = false; s.line.resonator = false; s.line.quiet = 0; s.rearEngine = true;
        s.steep = 1.2; s.crackle = 0.12; s.popWindow = 0.6; s.brap = 0.3; s.sparkCut = true; turbo(s, 2.8, 0.4, Valve::None, 1.3); s.runnerLen = 0.14; s.inLevel = 0.42; s.gearWhine = 1.0; car(s, 820, 1.5, 0.035, 1.9); topSpeeds(s, {110, 140, 170, 205, 240, 275, 310, 345}); s.block = {{1300, 2800, 5000}}; s.pedalTime = 0.1;
    });

    // ---- V8 -----------------------------------------------------------------------------
    add("corvette-c6", "V8", "Corvette C6", "Chevrolet Corvette (C6)", "LS3 6.2", "2008-2013", "6.2 cross-plane V8",
        "On each side two cylinders fire 90 degrees apart and then nothing for 270. That stumble, on both sides, is the burble.", [](EngineSpec& s) {
        s.hp = 430;
        vee(s, 90, Numbering::Alternate); fires(s, {1, 8, 7, 2, 6, 5, 4, 3}, {0.62, 0.66, 0.70, 0.60, 0.55, 0.85, 0.90, 0.78});
        s.liters = 6.2; s.boreStroke = 1.12; s.compression = 10.7; s.idle = 680; s.redline = 6600; s.inertia = 0.50; cams(s, 118, 384, 338, 598); s.burnVar = 0.05;
        s.headerDia = 0.046; s.line.dia = 0.068; s.line.tip = 0.095; s.line.cross = 2; s.line.crossMix = 0.3; s.line.quiet = 0.75; s.line.valve = true; s.crackle = 0.15; s.steep = 0.95; s.inLevel = 0.30; car(s, 1525, 0.59, 0.22, 1); gears(s, 2.08, 3.42, {2.66, 1.78, 1.3, 1, 0.74, 0.5});
    });
    add("mustang-gt", "V8", "Ford Mustang GT", "Ford Mustang GT", "5.0 Coyote", "2015-2023", "5.0 cross-plane V8, twin-cam",
        "The same uneven beat as any American V8, but four valves per cylinder let it rev on to 7,500 and turn from burble to roar.", [](EngineSpec& s) {
        s.hp = 435;
        vee(s, 90, Numbering::Split); fires(s, {1, 5, 4, 8, 6, 3, 7, 2}, {0.50, 0.55, 0.60, 0.66, 0.52, 0.58, 0.63, 0.70});
        s.liters = 5.0; s.boreStroke = 1.0; s.compression = 12; s.idle = 700; s.redline = 7500; s.inertia = 0.44; s.breath = 1.1; cams(s, 122, 380, 342, 594); s.burnVar = 0.045;
        s.headerDia = 0.044; s.line.dia = 0.064; s.line.tip = 0.100; s.line.cross = 2; s.line.crossMix = 0.32; s.line.quiet = 0.65; s.line.valve = true; s.crackle = 0.18; s.steep = 1.05; s.inLevel = 0.34; car(s, 1755, 0.76, 0.22, 0.95); gears(s, 2.1, 3.55, {3.66, 2.43, 1.69, 1.32, 1, 0.65});
    });
    add("mustang-gt350", "V8", "Mustang GT350", "Ford Mustang Shelby GT350", "5.2 Voodoo", "2015-2020", "5.2 flat-plane V8, 8,250 rpm",
        "An American V8 with a flat-plane crank: the banks take turns, the burble goes, and a harder, higher bark takes its place.", [](EngineSpec& s) {
        s.hp = 526;
        vee(s, 90, Numbering::Split); fires(s, {1, 5, 4, 8, 3, 7, 2, 6}, {0.62, 0.50, 0.55, 0.66, 0.60, 0.52, 0.57, 0.68});
        s.liters = 5.16; s.boreStroke = 1.01; s.compression = 12; s.idle = 800; s.redline = 8250; s.inertia = 0.32; s.breath = 1.15; cams(s, 118, 384, 338, 600); s.burnVar = 0.04;
        s.headerDia = 0.046; s.line.dia = 0.070; s.line.tip = 0.105; s.line.cross = 2; s.line.crossMix = 0.28; s.line.quiet = 0.45; s.line.valve = true; s.crackle = 0.35; s.popWindow = 1.2; s.steep = 1.2; s.inLevel = 0.38; car(s, 1790, 0.82, 0.22, 1); gears(s, 2.14, 3.73, {3.25, 2.23, 1.61, 1.24, 1, 0.63});
    });
    add("hellcat", "V8", "Challenger Hellcat", "Dodge Challenger SRT Hellcat", "6.2 Hemi supercharged", "2015-2023", "6.2 blown Hemi, 707 hp",
        "The whine is the supercharger's rotors meshing, tied exactly to engine speed. Under it sits a cross-plane rumble.", [](EngineSpec& s) {
        s.hp = 707;
        vee(s, 90, Numbering::Alternate); fires(s, {1, 8, 4, 3, 6, 5, 7, 2}, {0.44, 0.50, 0.40, 0.55, 0.48, 0.43, 0.58, 0.46});
        s.liters = 6.2; s.boreStroke = 1.14; s.compression = 9.5; s.idle = 720; s.redline = 6200; s.inertia = 0.70; cams(s, 120, 382, 342, 594); s.burnVar = 0.05;
        s.headerDia = 0.046; s.line.dia = 0.070; s.line.tip = 0.100; s.line.cross = 1; s.line.crossMix = 0.5; s.line.quiet = 0.5; s.line.valve = true; s.crackle = 0.28; s.popWindow = 1.2; s.brap = 0.3; s.steep = 1.0;
        s.blown = Blown::Roots; s.boostBar = 0.8; s.rotors = {Rotors::Screw, 2.36, 5, {{1, 0.30, 0.75, 0.65, 0.30, 0.28, 0.12, 0.09, 0.08}}, 0.12, 35, 0.06}; s.rotors.electric = true; s.whistle = 1.2; s.inLevel = 0.46; car(s, 2095, 0.86, 0.1, 0.95); gears(s, 2.24, 2.62, {4.714, 3.143, 2.106, 1.667, 1.285, 1, 0.839, 0.667});
    });
    add("mustang-69", "V8", "Mustang Mach 1 '69", "Ford Mustang Mach 1 (1969)", "428 Cobra Jet", "1969-1970", "7.0 big-block, dual glasspacks",
        "Seven liters, a big cam and carburetors. At idle exhaust leaks back into the intake, so it lopes and never beats the same way twice.", [](EngineSpec& s) {
        s.hp = 335;
        vee(s, 90, Numbering::Split); fires(s, {1, 5, 4, 2, 6, 3, 7, 8}, {0.70, 0.60, 0.66, 0.85, 0.72, 0.62, 0.78, 0.90});
        s.liters = 7.0; s.boreStroke = 1.037; s.compression = 10.6; s.idle = 780; s.redline = 5800; s.inertia = 0.47; s.breath = 0.95; cams(s, 106, 394, 324, 610); s.burnVar = 0.10;
        s.headerDia = 0.048; s.line.dia = 0.063; s.line.tip = 0.063; s.line.cats = false; s.line.resonator = false; s.line.quiet = 0.3; s.line.cross = 2; s.line.crossMix = 0.2; s.crackle = 0.2; s.popWindow = 1.5; s.carburetor = true; s.steep = 1.1; s.exNoise = 1.3; s.inLevel = 0.42; s.mechLevel = 0.22; car(s, 1640, 0.95, 0.3, 0.8); gears(s, 2.07, 3.5, {2.32, 1.69, 1.29, 1});
    });
    add("gasser-55", "V8", "'55 Chevy gasser", "Chevrolet Bel Air drag gasser (1955)", "Blown 400 small-block", "drag strip", "6.6 V8, open headers, blower",
        "No mufflers at all: a pipe per cylinder into a short collector, and a belt-driven blower on top.", [](EngineSpec& s) {
        s.hp = 750;
        vee(s, 90, Numbering::Alternate); fires(s, {1, 8, 4, 3, 6, 5, 7, 2}, {0.75, 0.76, 0.85, 0.70, 0.72, 0.78, 0.88, 0.80});
        s.liters = 6.6; s.boreStroke = 1.10; s.compression = 8.8; s.idle = 950; s.redline = 7200; s.inertia = 0.58; cams(s, 108, 392, 328, 604); s.burnVar = 0.09;
        s.headerDia = 0.052; s.line.fixed = true; s.exhaust = {{0.45, 0.089, 12000, 0.99, 0, Part::Collector}, {0.35, 0.089, 12000, 0.99, 0, Part::Tip}};
        s.steep = 1.25; s.exNoise = 1.3; s.crackle = 0.3; s.popWindow = 1.5; s.carburetor = true; s.sparkCut = true; s.blown = Blown::Roots; s.boostBar = 0.8; s.rotors = {Rotors::Roots, 1.15, 6, {{1, 0.65, 0.45, 0.32, 0.22, 0.15, 0.10, 0.07, 0}}, 0.30, 44, 0.16}; s.rotors.bypass = false; s.whistle = 1.3; s.inLevel = 0.5; s.bare = 1; car(s, 1450, 1.1, 0.16, 1.3); gears(s, 2.28, 4.56, {2.2, 1.64, 1.27, 1});
    });
    add("c63-amg", "V8", "Mercedes C63 AMG", "Mercedes-Benz C 63 AMG (W204)", "M156 6.2", "2007-2015", "6.2 naturally aspirated V8",
        "A cross-plane V8 that revs like a race engine. Deep at idle, thunder at 7,000, with snaps on the way down.", [](EngineSpec& s) {
        s.hp = 451;
        vee(s, 90, Numbering::Split); fires(s, {1, 5, 4, 2, 6, 3, 7, 8}, {0.48, 0.57, 0.53, 0.63, 0.51, 0.60, 0.54, 0.67});
        s.liters = 6.2; s.boreStroke = 1.08; s.compression = 11.3; s.idle = 640; s.redline = 7200; s.inertia = 0.40; s.breath = 1.12; cams(s, 118, 384, 338, 600); s.burnVar = 0.05;
        s.headerDia = 0.047; s.line.dia = 0.068; s.line.tip = 0.090; s.line.cross = 1; s.line.crossMix = 0.6; s.line.quiet = 0.6; s.crackle = 0.5; s.popWindow = 1.5; s.brap = 0.4; s.steep = 1.12; s.inLevel = 0.36; car(s, 1780, 0.69, 0.12, 0.92); gears(s, 2.0, 2.85, {4.377, 2.859, 1.921, 1.368, 1, 0.82, 0.728});
        // A real one with this exhaust was measured: idle about 600 rpm, the fourth order loudest, next to it the half orders of a cross-plane crank.
        s.kits = {{"Downpipes and exhaust", "High-flow catalysts in new downpipes and a freer muffler, as many owners fit. Louder, and it cracks when you lift.",
                   {{"crackle", 0.8}}, {{"cat", 1}, {"muffler", 1}}}};
    });
    add("bmw-m3-e92", "V8", "BMW M3 E92", "BMW M3 (E92)", "S65B40", "2007-2013", "4.0 V8 on eight throttles, 8,300 rpm",
        "Small cylinders, a stiff block and a throttle for each: a cross-plane V8 that wails instead of rumbling.", [](EngineSpec& s) {
        s.hp = 414;
        vee(s, 90, Numbering::Split); fires(s, {1, 5, 4, 8, 7, 2, 6, 3}, {0.52, 0.56, 0.50, 0.58, 0.54, 0.50, 0.57, 0.53});
        s.liters = 4.0; s.boreStroke = 1.22; s.compression = 12; s.idle = 850; s.redline = 8300; s.inertia = 0.28; s.breath = 1.2; cams(s, 119, 384, 336, 602); s.burnVar = 0.04;
        s.headerDia = 0.041; s.line.dia = 0.060; s.line.tip = 0.075; s.line.cross = 1; s.line.crossMix = 0.6; s.line.quiet = 0.65; s.steep = 1.2; s.crackle = 0.1; s.popWindow = 0.8; s.brap = 0.3; s.runnerLen = 0.22; s.plenum = 2; s.inLevel = 0.58; car(s, 1680, 0.67, 0.07, 0.95); gears(s, 2.08, 3.154, {4.78, 2.933, 2.153, 1.678, 1.39, 1.203, 1});
    });
    add("ferrari-458", "V8", "Ferrari 458 Italia", "Ferrari 458 Italia", "F136 FB 4.5", "2009-2015", "4.5 flat-plane V8, 9,000 rpm",
        "Left, right, left, right: each bank is an even four-cylinder, and the two add up to one smooth scream at eight pulses a cycle.", [](EngineSpec& s) {
        s.direct = true; s.hp = 562;
        vee(s, 90, Numbering::Split); fires(s, {1, 5, 3, 7, 4, 8, 2, 6}, {0.620, 0.622, 0.628, 0.625, 0.624, 0.618, 0.630, 0.619});
        s.liters = 4.5; s.boreStroke = 1.16; s.compression = 12.5; s.idle = 950; s.redline = 9000; s.inertia = 0.27; s.breath = 1.2; cams(s, 122, 380, 340, 600);
        s.headerDia = 0.044; rear(s, 0.064); s.line.tip = 0.085; s.line.cross = 1; s.line.crossMix = 0.3; s.line.quiet = 0.5; s.line.valve = true; s.line.valveRpm = 0.4; s.steep = 1.2; s.crackle = 0.22; s.brap = 0.25;
        s.runnerLen = 0.24; s.inLevel = 0.42; car(s, 1560, 0.68, 0.06, 1.08); gears(s, 2.2, 5.14, {3.08, 2.19, 1.63, 1.29, 1.03, 0.84, 0.69}); s.pedalTime = 0.16;
    });
    add("ferrari-f40", "V8", "Ferrari F40", "Ferrari F40", "F120A 2.9", "1987-1992", "2.9 twin-turbo flat-plane V8",
        "A small flat-plane V8 behind two IHI turbos, with almost no silencing. Long lag, then everything at once, wastegates chattering.", [](EngineSpec& s) {
        s.hp = 471;
        vee(s, 90, Numbering::Split); fires(s, {1, 5, 3, 7, 4, 8, 2, 6}, {0.44, 0.45, 0.43, 0.46, 0.44, 0.43, 0.46, 0.45});
        s.liters = 2.94; s.boreStroke = 1.18; s.compression = 7.7; s.idle = 1000; s.redline = 7800; s.inertia = 0.21; s.breath = 1.05; cams(s, 118, 384, 338, 598); s.burnVar = 0.055;
        s.headerDia = 0.040; rear(s, 0.070); s.line.cats = false; s.line.tip = 0.080; s.line.cross = 1; s.line.crossMix = 0.6; s.line.quiet = 0.25; s.steep = 1.3; s.crackle = 0.4; s.popWindow = 1.2;
        turbo(s, 1.1, 1.3, Valve::Flutter, 1.2); s.turbos = 2; s.wakes = 1.25; s.inLevel = 0.42; s.gearWhine = 0.25; car(s, 1310, 0.63, 0.22, 1); topSpeeds(s, {95, 152, 212, 270, 335});
    });
    // Jaguar's own weight, gears and power. The pulley's ratio and the drag area are estimates.
    add("jaguar-ftype-svr", "V8", "Jaguar F-Type SVR", "Jaguar F-Type SVR", "AJ133 5.0 supercharged", "2016-2020", "5.0 blown V8, titanium exhaust",
        "Four twisted lobes a rotor smooth the blower's whine to a hum. Over it lies the cross-plane crackle, through a thin titanium exhaust with valves.", [](EngineSpec& s) {
        s.direct = true; s.hp = 567;
        vee(s, 90, Numbering::Split); fires(s, {1, 5, 4, 2, 6, 3, 7, 8}, {0.50, 0.59, 0.55, 0.65, 0.53, 0.61, 0.58, 0.69});
        s.liters = 5.0; s.boreStroke = 0.995; s.compression = 9.5; s.idle = 700; s.redline = 6800; s.inertia = 0.42; s.breath = 1.0; cams(s, 122, 380, 344, 592); s.burnVar = 0.05;
        s.headerDia = 0.044; s.line.dia = 0.071; s.line.tip = 0.090; s.line.cross = 1; s.line.crossMix = 0.7; s.line.quiet = 0.5; s.line.valve = true; s.line.valveRpm = 0.42; s.crackle = 0.55; s.popWindow = 1.5; s.brap = 0.35; s.steep = 1.15; s.exNoise = 0.8;
        s.blown = Blown::Roots; s.boostBar = 0.8; s.rotors = {Rotors::Roots, 2.1, 8, {{1, 0.28, 0.14, 0.07, 0.03, 0, 0, 0, 0}}, 0.10, 32, 0.05}; s.rotors.electric = true; s.whistle = 0.7; s.inLevel = 0.39; car(s, 1780, 0.76, 0.1, 1.15); gears(s, 2.11, 2.56, {4.714, 3.143, 2.106, 1.667, 1.285, 1, 0.839, 0.667});
    });
    add("nascar", "Racing", "NASCAR Cup car", "NASCAR Cup Series stock car", "358 pushrod V8", "1990s-today", "5.9 V8, side pipes, 9,000 rpm",
        "Two valves, pushrods and 9,000 rpm. Both banks share one X-pipe, which irons the burble into a tearing drone.", [](EngineSpec& s) {
        s.hp = 750;
        vee(s, 90, Numbering::Alternate); fires(s, {1, 8, 7, 3, 6, 5, 4, 2}, {0.80, 0.80, 0.81, 0.80, 0.82, 0.81, 0.80, 0.81});
        s.liters = 5.86; s.boreStroke = 1.28; s.compression = 12; s.idle = 1500; s.redline = 9000; s.inertia = 0.32; s.breath = 1.2; cams(s, 106, 398, 322, 614); s.burnVar = 0.08; s.friction = 1.2;
        s.headerDia = 0.048; s.line.fixed = true; s.exhaust = {{0.35, 0.082, 13000, 0.99, 0, Part::Collector}, {0.60, 0.085, 13000, 0.99}, {0.9, 0.100, 12000, 0.99, 0, Part::Tip}};
        s.line.cross = 1; s.line.crossMix = 0.6; s.steep = 1.4; s.exNoise = 1.2; s.crackle = 0.4; s.popWindow = 1.5; s.carburetor = true; s.sparkCut = true; s.inLevel = 0.42; s.gearWhine = 0.8; car(s, 1620, 0.75, 0.14, 1.25); topSpeeds(s, {133, 194, 256, 320});
    });

    // ---- V10, V12 ---------------------------------------------------------------------------
    add("bmw-m5-e60", "V10", "BMW M5 E60", "BMW M5 (E60)", "S85B50", "2005-2010", "5.0 V10 in a family sedan",
        "Ten cylinders, ten throttles, five pulses per turn. Like a race car heard through a good door.", [](EngineSpec& s) {
        s.hp = 500;
        vee(s, 90, Numbering::Split); fires(s, {1, 6, 5, 10, 2, 7, 3, 8, 4, 9}, {0.50, 0.52, 0.49, 0.53, 0.51, 0.52, 0.50, 0.54, 0.49, 0.51});
        s.liters = 5.0; s.boreStroke = 1.22; s.compression = 12; s.idle = 850; s.redline = 8250; s.inertia = 0.33; s.breath = 1.18; cams(s, 120, 382, 338, 600);
        s.headerDia = 0.041; s.line.dia = 0.063; s.line.tip = 0.080; s.line.cross = 1; s.line.crossMix = 0.55; s.line.quiet = 0.85; s.steep = 1.15; s.crackle = 0.12; s.popWindow = 0.8; s.brap = 0.25; s.runnerLen = 0.22; s.plenum = 2.4; s.inLevel = 0.5; car(s, 1830, 0.71, 0.09, 0.95); gears(s, 2.1, 3.62, {3.985, 2.652, 1.806, 1.392, 1.159, 1, 0.833});
    });
    add("huracan", "V10", "Lambo Huracan", "Lamborghini Huracán", "5.2 V10", "2014-2024", "5.2 V10, 8,700 rpm",
        "Two five-cylinder banks answering each other. The five's warble is still in there, one octave up.", [](EngineSpec& s) {
        s.direct = true; s.hp = 602;
        vee(s, 90, Numbering::Split); fires(s, {1, 6, 5, 10, 2, 7, 3, 8, 4, 9}, {0.600, 0.606, 0.612, 0.597, 0.609, 0.603, 0.598, 0.614, 0.607, 0.601});
        s.liters = 5.2; s.boreStroke = 0.91; s.compression = 12.7; s.idle = 900; s.redline = 8700; s.inertia = 0.30; s.breath = 1.2; cams(s, 122, 380, 342, 600);
        s.headerDia = 0.042; rear(s, 0.066); s.line.tip = 0.090; s.line.cross = 1; s.line.crossMix = 0.38; s.line.quiet = 0.45; s.line.valve = true; s.line.valveRpm = 0.42; s.steep = 1.15; s.crackle = 0.55; s.popWindow = 1.5; s.brap = 0.5;
        s.inLevel = 0.42; car(s, 1600, 0.72, 0.05, 1.15); topSpeeds(s, {73, 110, 151, 183, 233, 291, 337}); s.pedalTime = 0.16;
    });
    add("lexus-lfa", "V10", "Lexus LFA", "Lexus LFA", "1LR-GUE 4.8", "2010-2012", "4.8 V10 tuned by Yamaha",
        "Equal-length titanium headers and an intake shaped by Yamaha's instrument makers keep only the pure firing notes.", [](EngineSpec& s) {
        s.hp = 553;
        vee(s, 72, Numbering::Split); fires(s, {1, 6, 5, 10, 2, 7, 3, 8, 4, 9}, {0.640, 0.641, 0.640, 0.639, 0.640, 0.641, 0.639, 0.640, 0.640, 0.641});
        s.liters = 4.8; s.boreStroke = 1.114; s.compression = 12; s.idle = 850; s.redline = 9000; s.inertia = 0.28; s.breath = 1.22; cams(s, 121, 381, 340, 600); s.burnVar = 0.02;
        s.headerDia = 0.043; s.line.dia = 0.063; s.line.tip = 0.080; s.line.cross = 1; s.line.crossMix = 0.75; s.line.quiet = 0.4; s.line.valve = true; s.line.valveRpm = 0.33; s.steep = 1.0; s.crackle = 0.18; s.popWindow = 0.8; s.brap = 0.2;
        s.runnerLen = 0.25; s.inLevel = 0.72; car(s, 1560, 0.65, 0.15, 1); topSpeeds(s, {80, 118, 161, 210, 266, 325}); s.pedalTime = 0.12;
    });
    add("dodge-viper", "V10", "Dodge Viper", "Dodge Viper GTS", "8.0 V10", "1996-2002", "8.0 pushrod V10, side pipes",
        "A 90-degree block with shared crankpins fires at uneven 54 and 90 degree gaps. Loping and truck-like, nothing like an exotic V10.", [](EngineSpec& s) {
        s.hp = 450;
        vee(s, 90, Numbering::Alternate); fires(s, {1, 10, 9, 4, 3, 6, 5, 8, 7, 2}, {0.44, 0.50, 0.42, 0.55, 0.46, 0.48, 0.52, 0.45, 0.58, 0.47}, {54, 90, 54, 90, 54, 90, 54, 90, 54, 90});
        s.liters = 8.0; s.boreStroke = 1.03; s.compression = 9.6; s.idle = 700; s.redline = 6000; s.inertia = 0.66; cams(s, 116, 386, 336, 598); s.burnVar = 0.06;
        s.headerDia = 0.046; s.line.dia = 0.063; s.line.quiet = 0.45; s.crackle = 0.15; s.steep = 1.0; s.inLevel = 0.32; car(s, 1605, 0.68, 0.26, 1); gears(s, 2.04, 3.07, {2.66, 1.78, 1.3, 1, 0.74, 0.5});
    });
    add("f1-v10", "Racing", "F1 V10 2004", "Formula 1 car (2004)", "3.0 V10", "1996-2005", "3.0 V10, 18,500 rpm",
        "1,540 power strokes a second. Pressure waves in the short, open pipes pile up into shocks, and that tears the sound.", [](EngineSpec& s) {
        s.hp = 900;
        vee(s, 90, Numbering::Split); fires(s, {1, 6, 5, 10, 2, 7, 3, 8, 4, 9}, {0.420, 0.421, 0.422, 0.419, 0.420, 0.422, 0.421, 0.419, 0.422, 0.420});
        s.liters = 3.0; s.boreStroke = 2.3; s.compression = 13; s.rodRatio = 2.6; s.idle = 4200; s.redline = 18500; s.inertia = 0.07; s.breath = 1.35; cams(s, 112, 396, 324, 612); s.burnVar = 0.05; s.burnDur = 60; s.friction = 1.7;
        s.headerDia = 0.050; s.line.fixed = true; s.rearEngine = true; s.exhaust = {{0.22, 0.074, 18000, 0.99, 0, Part::Collector}, {0.18, 0.078, 18000, 0.99, 0, Part::Tip}};
        s.steep = 1.4; s.exNoise = 0.8; s.crackle = 0.35; s.popWindow = 0.8; s.brap = 0.3; s.sparkCut = true; s.runnerLen = 0.13; s.plenum = 9; s.ductLen = 0.25; s.inLevel = 0.40; s.mechLevel = 0.14; s.gearWhine = 0.9; car(s, 620, 1.4, 0.045, 1.6); topSpeeds(s, {100, 137, 174, 213, 255, 300, 350});
        s.block = {{1400, 2900, 5200}}; s.pedalTime = 0.12;
    });
    // Bore, stroke and power of the 4.9 that won Le Mans in 1971. The gears are the short tail's Le Mans set, 15:29, 21:29, 24:23 and 32:23 on 8:37.
    add("porsche-917", "Racing", "Porsche 917", "Porsche 917 K (Le Mans 1971)", "Type 912 4.9", "1969-1971", "4.9 air-cooled flat-twelve",
        "Twelve air-cooled cylinders, six a side, with one short open pipe for each six. Together they fire six times a turn: a howl with a hard edge.", [](EngineSpec& s) {
        s.hp = 592;
        vee(s, 180, Numbering::Split); fires(s, {1, 9, 5, 12, 3, 8, 6, 10, 2, 7, 4, 11}, {0.58, 0.56, 0.54, 0.55, 0.57, 0.59});
        s.liters = 4.907; s.boreStroke = 1.222; s.compression = 10.5; s.idle = 1300; s.redline = 8700; s.inertia = 0.21; s.breath = 1.2; cams(s, 110, 396, 324, 612); s.burnVar = 0.055; s.friction = 1.2;
        s.headerDia = 0.044; s.line.fixed = true; s.rearEngine = true; s.exhaust = {{0.40, 0.076, 14000, 0.99, 0, Part::Collector}, {0.42, 0.084, 14000, 0.99, 0, Part::Tip}};
        s.steep = 1.35; s.exNoise = 1.1; s.crackle = 0.4; s.popWindow = 1.5; s.carburetor = true; s.sparkCut = true; s.runnerLen = 0.18; s.plenum = 3; s.ductLen = 0.14; s.inLevel = 0.55; s.mechLevel = 0.24; s.gearWhine = 0.8;
        car(s, 920, 0.72, 0.18, 1.45); gears(s, 2.1, 4.625, {1.933, 1.381, 0.958, 0.719}); s.block = {{950, 2100, 4000}}; s.pedalTime = 0.14;
    });
    // The stroke, the power and the rear axle are known; the speeds in the lower gears are estimates.
    add("bugatti-35b", "Racing", "Bugatti Type 35B", "Bugatti Type 35B", "2.3 straight-eight", "1927-1930", "2.3 supercharged straight-eight",
        "Eight small cylinders in a row, a blower on gears and one straight pipe to the tail. People say it sounds like tearing calico.", [](EngineSpec& s) {
        s.hp = 138;
        fires(s, {1, 5, 2, 6, 3, 7, 4, 8}, {0.30, 0.24, 0.20, 0.17, 0.18, 0.21, 0.25, 0.31});
        s.liters = 2.262; s.boreStroke = 0.6; s.compression = 6.5; s.idle = 850; s.redline = 5500; s.inertia = 0.26; s.breath = 0.95; cams(s, 118, 384, 340, 592); s.burnVar = 0.07; s.rodRatio = 1.9;
        s.headerDia = 0.036; s.line.fixed = true; s.exhaust = {{0.45, 0.054, 13000, 0.985, 0, Part::Collector}, {2.05, 0.056, 13000, 0.985}, {0.18, 0.058, 13000, 0.99, 0, Part::Tip}};
        s.steep = 1.2; s.exNoise = 0.6; s.airHz = 4500; s.crackle = 0.25; s.popWindow = 1.5; s.carburetor = true; s.blown = Blown::Roots; s.boostBar = 0.65; s.rotors = {Rotors::Roots, 1.0, 6, {{1, 0.55, 0.40, 0.28, 0.16, 0.10, 0.06, 0, 0}}, 0.22, 36, 0.20}; s.rotors.bypass = false; s.whistle = 0.9;
        s.inLevel = 0.42; s.mechLevel = 0.30; s.gearWhine = 0.5; car(s, 830, 0.78, 0.35, 0.65); topSpeeds(s, {76, 106, 147, 197}); s.squeal = 0.4; s.block = {{700, 1600, 3200}}; s.pedalTime = 0.2;
    });
    add("brm-v16", "Racing", "BRM V16", "BRM Type 15 V16", "1.5 V16 supercharged", "1950-1955", "1.5 V16, 12,000 rpm",
        "Sixteen cylinders of 93 cc and a stub for each. The blower wakes up with the revs: a fifth of the power at 6,000, three quarters at 9,000.", [](EngineSpec& s) {
        s.hp = 585;
        vee(s, 135, Numbering::Split); fires(s, {1, 10, 6, 13, 2, 16, 5, 11, 8, 15, 3, 12, 7, 9, 4, 14}, {0.14});
        for (size_t i = 0; i < s.cyl.size(); ++i) s.cyl[i].bank = s.order[i] - 1;
        s.liters = 1.488; s.boreStroke = 1.026; s.compression = 7.5; s.idle = 2200; s.redline = 12000; s.inertia = 0.075; s.breath = 1.25; cams(s, 108, 398, 324, 612); s.burnVar = 0.06; s.friction = 1.4; s.rodRatio = 2.0;
        s.headerDia = 0.030; s.line.fixed = true; s.exhaust = {{0.16, 0.032, 16000, 0.99, 0, Part::Tip}};
        s.steep = 1.4; s.crackle = 0.15; s.popLoud = 0.7; s.popWindow = 1.5; s.carburetor = true; s.sparkCut = true; s.exNoise = 0.5; s.blown = Blown::Roots; s.boostBar = 3.6; s.rotors = {Rotors::Wheel, 4.0, 12}; s.rotors.stages = 2; s.rotors.full = 0.76; s.rotors.bypass = false; s.whistle = 0.8;
        s.runnerLen = 0.12; s.plenum = 2.5; s.inLevel = 0.42; s.mechLevel = 0.22; s.gearWhine = 0.8; car(s, 860, 0.85, 0.22, 0.9); topSpeeds(s, {118, 164, 212, 258, 300}); s.squeal = 0.6; s.block = {{1100, 2500, 4600}}; s.pedalTime = 0.14;
    });
    // One gear and a clutch that slips: that is all a dragster has. Its slicks and its wing hold it down with several times its weight.
    add("top-fuel", "Racing", "Top Fuel dragster", "Top Fuel dragster", "500 Hemi on nitro", "today", "8.2 blown nitro V8, 11,000 hp",
        "Nitromethane brings its own oxygen, so it can burn many times the fuel. It still burns as the valve opens: that is the crack, and the flame.", [](EngineSpec& s) {
        s.hp = 11000;
        vee(s, 90, Numbering::Alternate); fires(s, {1, 8, 4, 3, 6, 5, 7, 2}, {0.12});
        for (size_t i = 0; i < s.cyl.size(); ++i) s.cyl[i].bank = s.order[i] - 1;
        s.liters = 8.19; s.boreStroke = 0.93; s.compression = 6.5; s.idle = 2300; s.redline = 8400; s.inertia = 0.75; s.breath = 1.15; cams(s, 108, 396, 326, 608); s.burnVar = 0.12; s.burnDur = 78; s.friction = 1.4;
        s.headerDia = 0.068; s.line.fixed = true; s.exhaust = {{0.34, 0.070, 14000, 0.99, 0, Part::Tip}};
        s.steep = 1.5; s.exNoise = 0.8; s.crackle = 0.4; s.popWindow = 1.5; s.carburetor = true; s.sparkCut = true; s.blown = Blown::Roots; s.boostBar = 3.6; s.rotors = {Rotors::Roots, 1.5, 6, {{1, 0.55, 0.45, 0.30, 0.20, 0.12, 0.08, 0.05, 0}}, 0.22, 48, 0.14}; s.rotors.bypass = false; s.whistle = 1.2;
        s.inLevel = 0.45; s.bare = 1; car(s, 1060, 1.5, 0.1, 5.4); s.rolling = 0.02; gears(s, 3.45, 3.2, {1}); s.squeal = 0.3; s.pedalTime = 0.1;
    });
    // Bore, stroke, revs and race power of the car that won the 1983 title. Boost in the race and the speed in each gear are estimates.
    add("bmw-m12", "Racing", "Brabham BMW turbo", "Brabham BT52 BMW", "BMW M12/13 1.5 turbo", "1982-1987", "1.5 turbo four, 640 hp",
        "A road car's iron block at 11,000 rpm. Four big, even pulses, one turbo and one short pipe: a hard, clean blare, once the boost has come.", [](EngineSpec& s) {
        s.hp = 640;
        fires(s, {1, 3, 4, 2}, {0.44, 0.42, 0.42, 0.44});
        s.liters = 1.499; s.boreStroke = 1.487; s.compression = 6.7; s.idle = 2200; s.redline = 11000; s.inertia = 0.095; s.breath = 1.2; cams(s, 114, 390, 330, 604); s.burnVar = 0.05; s.friction = 1.3; s.rodRatio = 2.4;
        s.headerDia = 0.046; s.line.dia = 0.088; s.line.tip = 0.100; s.line.cats = false; s.line.resonator = false; s.line.quiet = 0; s.rearEngine = true;
        s.steep = 1.12; s.exNoise = 0.5; s.crackle = 0.3; s.popWindow = 1.0; s.sparkCut = true; turbo(s, 2.3, 1.5, Valve::Flutter, 1.0); s.wakes = 1.6; s.runnerLen = 0.16; s.plenum = 5; s.inLevel = 0.42; s.gearWhine = 0.5;
        car(s, 620, 1.05, 0.14, 1.5); topSpeeds(s, {118, 164, 213, 265, 322}); s.squeal = 0.4; s.block = {{1100, 2500, 4600}}; s.pedalTime = 0.14;
    });
    add("aventador", "V12 and up", "Lambo Aventador", "Lamborghini Aventador", "L539 6.5", "2011-2022", "6.5 V12, single-clutch box",
        "Six pulses a turn, loud and barely muffled, with a brutal single-clutch shift and flames on the way down.", [](EngineSpec& s) {
        s.hp = 691;
        vee(s, 60, Numbering::Split); fires(s, {1, 12, 4, 9, 2, 11, 6, 7, 3, 10, 5, 8}, {0.500, 0.510, 0.496, 0.506, 0.512, 0.498, 0.504, 0.514, 0.500, 0.508, 0.496, 0.510});
        s.liters = 6.5; s.boreStroke = 1.243; s.compression = 11.8; s.idle = 900; s.redline = 8500; s.inertia = 0.37; s.breath = 1.18; cams(s, 119, 384, 336, 602);
        s.headerDia = 0.043; rear(s, 0.070); s.line.tip = 0.110; s.line.cross = 1; s.line.crossMix = 0.5; s.line.quiet = 0.35; s.line.valve = true; s.line.valveRpm = 0.42; s.steep = 1.3; s.crackle = 0.6; s.popWindow = 1.5; s.brap = 0.6;
        s.inLevel = 0.4; car(s, 1765, 0.7, 0.08, 1.15); topSpeeds(s, {76, 122, 165, 205, 252, 308, 354}); s.pedalTime = 0.16;
    });
    add("ferrari-812", "V12 and up", "Ferrari 812", "Ferrari 812 Superfast", "F140 GA 6.5", "2017-2024", "6.5 front V12, 8,900 rpm",
        "Overlapping, perfectly even pulses. The only thing left to hear is one rising note, with silk around it.", [](EngineSpec& s) {
        s.direct = true; s.hp = 789;
        vee(s, 65, Numbering::Split); fires(s, {1, 7, 5, 11, 3, 9, 6, 12, 2, 8, 4, 10}, {0.575, 0.580, 0.586, 0.572, 0.588, 0.581, 0.577, 0.585, 0.583, 0.574, 0.590, 0.579});
        s.liters = 6.5; s.boreStroke = 1.2; s.compression = 13.6; s.idle = 850; s.redline = 8900; s.inertia = 0.37; s.breath = 1.18; cams(s, 122, 380, 340, 600); s.burnVar = 0.02;
        s.headerDia = 0.042; s.line.dia = 0.066; s.line.tip = 0.090; s.line.cross = 1; s.line.crossMix = 0.25; s.line.quiet = 0.55; s.line.valve = true; s.steep = 1.1; s.crackle = 0.28; s.brap = 0.3; s.inLevel = 0.5; car(s, 1705, 0.73, 0.06, 1); topSpeeds(s, {78, 110, 148, 187, 234, 287, 345}); s.pedalTime = 0.17;
    });
    add("mclaren-f1", "V12 and up", "McLaren F1", "McLaren F1", "BMW S70/2 6.1", "1992-1998", "6.1 V12 with a roof intake",
        "The air intake runs over the driver's head, so the induction is the loudest thing in the car. Switch the mic to Cabin.", [](EngineSpec& s) {
        s.hp = 618;
        vee(s, 60, Numbering::Split); fires(s, {1, 7, 5, 11, 3, 9, 6, 12, 2, 8, 4, 10}, {0.46, 0.47, 0.455, 0.465, 0.475, 0.46, 0.468, 0.458, 0.472, 0.462, 0.47, 0.456});
        s.liters = 6.06; s.boreStroke = 0.989; s.compression = 11; s.idle = 850; s.redline = 7500; s.inertia = 0.42; s.breath = 1.12; cams(s, 121, 382, 339, 600);
        s.headerDia = 0.042; rear(s, 0.063); s.line.tip = 0.075; s.line.cross = 1; s.line.crossMix = 0.5; s.line.quiet = 0.7; s.steep = 1.15; s.crackle = 0.1; s.popWindow = 0.8; s.runnerLen = 0.2; s.ductLen = 0.6; s.inLevel = 0.95; car(s, 1215, 0.57, 0.18, 1); topSpeeds(s, {111, 164, 210, 258, 309, 386});
    });
    // Two rows of eight that are 15 degrees apart make a bank, and two of those stand at 90 degrees. Firing order as Bugatti's.
    add("bugatti-chiron", "V12 and up", "Bugatti Chiron", "Bugatti Chiron", "8.0 W16", "2016-2022", "8.0 W16, four turbos, 1,479 hp",
        "Two narrow banks of eight, each with two turbos. Eight pulses a turn blur into one deep hum, and you hear as much air going in as gas coming out.", [](EngineSpec& s) {
        s.direct = true; s.hp = 1479;
        vee(s, 90, Numbering::Split); s.narrow = 15; fires(s, {1, 14, 9, 4, 7, 12, 15, 6, 13, 8, 3, 16, 11, 2, 5, 10}, {0.24, 0.30, 0.20, 0.26, 0.20, 0.26, 0.24, 0.30});
        s.liters = 7.993; s.boreStroke = 1.0; s.compression = 9.0; s.idle = 700; s.redline = 6700; s.inertia = 0.62; s.breath = 1.0; cams(s, 124, 378, 344, 590);
        s.headerDia = 0.040; rear(s, 0.093); s.line.tip = 0.115; s.line.cross = 1; s.line.crossMix = 0.3; s.line.quiet = 0.85; s.line.valve = true; s.line.valveRpm = 0.45; s.steep = 1.1; s.exNoise = 0.5; s.crackle = 0.15; s.popWindow = 0.8; s.brap = 0.2;
        turbo(s, 1.25, 0.8, Valve::BlowOff, 0.7); s.turbos = 4; s.plenum = 8; s.inLevel = 0.46; car(s, 2075, 0.79, 0.05, 1.25); topSpeeds(s, {103, 150, 203, 262, 323, 386, 445}); s.pedalTime = 0.17;
    });
    // Power, weight and axle are Aston Martin's. The six gears are an estimate.
    add("aston-v12-vantage", "V12 and up", "Aston V12 Vantage", "Aston Martin V12 Vantage", "AM11 5.9", "2009-2013", "5.9 V12 in the smallest Aston",
        "Six cylinders a side, each side an even-firing six with a pipe of its own. You hear the six under the twelve, until the valves open and both howl.", [](EngineSpec& s) {
        s.hp = 510;
        vee(s, 60, Numbering::Split); fires(s, {1, 7, 5, 11, 3, 9, 6, 12, 2, 8, 4, 10}, {0.46, 0.50, 0.44, 0.47, 0.52, 0.48, 0.50, 0.45, 0.51, 0.47, 0.44, 0.53});
        s.liters = 5.935; s.boreStroke = 1.119; s.compression = 10.9; s.idle = 750; s.redline = 7000; s.inertia = 0.42; s.breath = 1.05; cams(s, 121, 382, 340, 598); s.burnVar = 0.025;
        s.headerDia = 0.042; s.line.dia = 0.0655; s.line.tip = 0.095; s.line.cross = 2; s.line.crossMix = 0.28; s.line.quiet = 0.55; s.line.valve = true; s.line.valveRpm = 0.45; s.steep = 1.2; s.exNoise = 0.45; s.crackle = 0.22; s.popWindow = 1.0; s.inLevel = 0.38;
        car(s, 1755, 0.66, 0.2, 1); gears(s, 2.02, 3.71, {3.154, 1.947, 1.435, 1.148, 0.935, 0.758}); s.pedalTime = 0.17;
    });
    // Volkswagen's own figures but for the gears, which are estimates. Crankpins split by 18 degrees make it fire evenly.
    add("touareg-v10-tdi", "V10", "VW Touareg V10 TDI", "Volkswagen Touareg V10 TDI", "5.0 PD biturbo", "2002-2010", "4.9 diesel V10, two turbos",
        "Ten pump injectors clatter, and a turbo a side whistles. Each bank is a five with its own pipe, so under it lies a five's warble, deep and in stereo.", [](EngineSpec& s) {
        s.hp = 309;
        s.diesel = true; vee(s, 90, Numbering::Split); fires(s, {1, 6, 5, 10, 2, 7, 3, 8, 4, 9}, {0.23, 0.20, 0.18, 0.21, 0.24, 0.23, 0.19, 0.17, 0.20, 0.23});
        s.liters = 4.921; s.boreStroke = 0.848; s.compression = 18; s.idle = 650; s.redline = 4500; s.inertia = 0.62; s.breath = 0.62; cams(s, 128, 372, 348, 578); s.burnVar = 0.045;
        s.headerDia = 0.038; s.line.dia = 0.058; s.line.tip = 0.075; s.line.cross = 0; s.line.quiet = 0.55; s.steep = 1.15; s.exLevel = 1.45; s.vanes = true; turbo(s, 1.4, 0.9, Valve::None, 0.9); s.turbos = 2;
        s.inLevel = 0.34; s.mechLevel = 0.30; s.plain = true; s.pumpInjector = true; car(s, 2744, 1.12, 0.2, 1.0); gears(s, 2.26, 3.27, {4.15, 2.37, 1.56, 1.16, 0.86, 0.69}); s.block = {{620, 1450, 2900}};
    });

    // ---- boxers ---------------------------------------------------------------------------------
    add("porsche-993", "Boxers", "Porsche 911 (993)", "Porsche 911 Carrera (993)", "M64 3.6", "1994-1998", "3.6 air-cooled flat-six",
        "Cooling fins, a fan and no water jacket: you hear the metal. Two threes, breathing out behind the rear axle.", [](EngineSpec& s) {
        s.hp = 272;
        vee(s, 180, Numbering::Split); fires(s, {1, 6, 2, 4, 3, 5}, {0.40, 0.52, 0.47, 0.42, 0.50, 0.44});
        s.liters = 3.6; s.boreStroke = 1.31; s.compression = 11.3; s.idle = 850; s.redline = 6800; s.inertia = 0.29; cams(s, 122, 380, 342, 596); s.burnVar = 0.045;
        s.headerDia = 0.044; rear(s, 0.060); s.line.tip = 0.075; s.line.cross = 1; s.line.crossMix = 0.6; s.line.quiet = 0.8; s.steep = 1.1; s.crackle = 0.12; s.inLevel = 0.45; s.mechLevel = 0.32; car(s, 1445, 0.61, 0.2, 1); gears(s, 1.97, 3.444, {3.818, 2.15, 1.56, 1.242, 1.027, 0.82}); s.block = {{1100, 2400, 4300}};
    });
    add("porsche-gt3", "Boxers", "Porsche 911 GT3", "Porsche 911 GT3 (992)", "4.0 flat-six", "2021-today", "4.0 flat-six, 9,000 rpm",
        "Individual throttles and a race-bred valvetrain. Below 5,000 it growls, above 7,000 it shrieks.", [](EngineSpec& s) {
        s.direct = true; s.hp = 502;
        vee(s, 180, Numbering::Split); fires(s, {1, 6, 2, 4, 3, 5}, {0.500, 0.510, 0.490, 0.505, 0.495, 0.515});
        s.liters = 4.0; s.boreStroke = 1.252; s.compression = 13.3; s.idle = 850; s.redline = 9000; s.inertia = 0.27; s.breath = 1.25; cams(s, 118, 385, 336, 604);
        s.headerDia = 0.048; rear(s, 0.066); s.line.tip = 0.095; s.line.cross = 1; s.line.crossMix = 0.5; s.line.quiet = 0.45; s.line.valve = true; s.line.valveRpm = 0.42; s.steep = 1.35; s.crackle = 0.28; s.brap = 0.25; s.runnerLen = 0.2; s.inLevel = 0.55; s.mechLevel = 0.22;
        car(s, 1510, 0.75, 0.05, 1.2); topSpeeds(s, {71, 112, 155, 199, 247, 283, 318}); s.block = {{1100, 2400, 4300}}; s.pedalTime = 0.13;
    });
    add("subaru-sti", "Boxers", "Subaru WRX STI", "Subaru Impreza WRX STI", "EJ257", "2004-2021", "2.5 turbo boxer four",
        "The rumble is a plumbing accident: two cylinders have a meter more pipe to the turbo. Fit equal-length headers and it vanishes.", [](EngineSpec& s) {
        s.hp = 300;
        vee(s, 180, Numbering::Alternate); fires(s, {1, 3, 2, 4}, {0.50, 1.35, 0.58, 1.48}, {}, true);
        s.liters = 2.46; s.boreStroke = 1.26; s.compression = 8.4; s.idle = 780; s.redline = 6900; s.inertia = 0.25; s.burnVar = 0.06;
        s.headerDia = 0.044; s.line.dia = 0.076; s.line.tip = 0.090; s.line.quiet = 0.6; s.steep = 0.95; s.crackle = 0.12; s.popWindow = 0.8;
        turbo(s, 1.0, 0.9, Valve::BlowOff, 1.0); s.inLevel = 0.32; car(s, 1570, 0.77, 0.22, 1.05); gears(s, 1.96, 3.9, {3.636, 2.375, 1.761, 1.346, 1.062, 0.842});
    });
    add("vw-beetle", "Boxers", "VW Beetle 1600", "Volkswagen Beetle 1600", "Type 1 1600", "1971-1979", "1.6 air-cooled flat-four",
        "Two pea-shooter tailpipes with tiny mufflers whistle along with every pulse. The fan does the rest.", [](EngineSpec& s) {
        s.hp = 50;
        vee(s, 180, Numbering::Split); fires(s, {1, 4, 3, 2}, {0.55, 0.32, 0.55, 0.32}, {}, true);
        s.liters = 1.58; s.boreStroke = 1.24; s.compression = 7.5; s.idle = 850; s.redline = 4600; s.inertia = 0.21; s.breath = 0.75; cams(s, 126, 374, 348, 580); s.burnVar = 0.08;
        s.headerDia = 0.034; s.rearEngine = true; s.line.fixed = true;
        s.exhaust = {{0.10, 0.045, 7000, 0.96, 0, Part::Collector}, {0.42, 0.130, 3600, 0.94, 0.05, Part::Muffler}, {0.27, 0.026, 9000, 0.98, 0, Part::Tip}};
        s.steep = 0.9; s.crackle = 0.15; s.popWindow = 1.5; s.carburetor = true; s.runnerLen = 0.45; s.plenum = 1; s.inLevel = 0.3; s.mechLevel = 0.42; car(s, 900, 0.86, 0.32, 0.8); gears(s, 1.98, 4.125, {3.78, 2.06, 1.26, 0.89}); s.block = {{1050, 2300, 4100}};
    });

    // ---- rotaries ----------------------------------------------------------------------------------
    add("rx7-fd", "Rotary", "Mazda RX-7 FD", "Mazda RX-7 (FD)", "13B-REW", "1992-2002", "1.3 twin-rotor, twin turbo",
        "No pistons and no valves. Each rotor face uncovers the port suddenly, so every pulse starts with an edge.", [](EngineSpec& s) {
        s.hp = 255;
        rotors(s, {0, 180}, {0.34, 0.40});
        s.liters = 1.3; s.compression = 9.0; s.idle = 850; s.redline = 8000; s.inertia = 0.125; cams(s, 122, 366, 352, 580); s.burnVar = 0.045; s.burnDur = 64;
        s.headerDia = 0.050; s.line.dia = 0.073; s.line.tip = 0.100; s.line.quiet = 0.7; s.steep = 1.3; s.crackle = 0.35; s.popWindow = 1.2; s.exNoise = 1.2; turbo(s, 0.8, 0.7, Valve::BlowOff, 1.2); s.turbos = 2;
        s.inLevel = 0.42; s.mechLevel = 0.08; car(s, 1350, 0.56, 0.2, 0.95); gears(s, 1.97, 4.1, {3.483, 2.015, 1.391, 1, 0.719}); s.pedalTime = 0.16;
    });
    add("rx3-peripheral", "Rotary", "Mazda RX-3 race car", "Mazda RX-3 (peripheral port)", "13B peripheral port", "track car", "1.3 twin-rotor, brapping idle",
        "Ports cut straight through the housing leave intake and exhaust open together. At idle it misses in rhythm: brap, brap, brap.", [](EngineSpec& s) {
        s.hp = 300;
        rotors(s, {0, 180}, {0.56, 0.62});
        s.liters = 1.3; s.compression = 9.4; s.idle = 1150; s.redline = 9200; s.inertia = 0.095; s.breath = 1.1; cams(s, 112, 380, 338, 592); s.burnVar = 0.08; s.burnDur = 66;
        s.headerDia = 0.050; s.line.dia = 0.070; s.line.tip = 0.070; s.line.cats = false; s.line.resonator = false; s.line.quiet = 0.2; s.steep = 1.4; s.crackle = 0.6; s.popWindow = 2; s.carburetor = true; s.sparkCut = true; s.exNoise = 1.2; s.inLevel = 0.45; s.mechLevel = 0.08;
        car(s, 975, 0.8, 0.16, 1); topSpeeds(s, {82, 125, 168, 212, 255}); s.pedalTime = 0.16;
    });
    add("mazda-787b", "Rotary", "Mazda 787B", "Mazda 787B (Le Mans 1991)", "R26B four-rotor", "1991", "2.6 four-rotor, open pipes",
        "Four rotors fire every 90 degrees, as often as a V8, but with the rotary's hard edge. Nothing else sounds like it.", [](EngineSpec& s) {
        s.hp = 700;
        rotors(s, {0, 180, 90, 270}, {0.60, 0.60, 0.60, 0.60});
        s.liters = 2.6; s.compression = 10; s.idle = 1900; s.redline = 9000; s.inertia = 0.12; s.breath = 1.2; cams(s, 108, 384, 334, 598); s.burnVar = 0.05; s.burnDur = 62; s.friction = 0.8;
        s.headerDia = 0.052; s.rearEngine = true; s.line.fixed = true; s.exhaust = {{0.40, 0.100, 14000, 0.99, 0, Part::Collector}, {0.55, 0.095, 14000, 0.99}, {0.15, 0.100, 14000, 0.99, 0, Part::Tip}};
        s.steep = 1.5; s.crackle = 0.6; s.popWindow = 2; s.sparkCut = true; s.exNoise = 1.1; s.runnerLen = 0.22; s.inLevel = 0.5; s.mechLevel = 0.1; s.gearWhine = 0.8; car(s, 900, 0.95, 0.1, 1.5); topSpeeds(s, {126, 178, 232, 288, 340}); s.pedalTime = 0.12;
    });

    // ---- bikes ----------------------------------------------------------------------------------------
    add("harley", "Bikes", "Harley V-twin", "Harley-Davidson Softail", "Milwaukee-Eight 107", "2018-today", "1.75 L, 45 degree twin",
        "Both rods share one crankpin, so it fires, waits 315 degrees, fires again and waits 405: potato, potato.", [](EngineSpec& s) {
        s.hp = 86;
        vee(s, 45, Numbering::Alternate); fires(s, {1, 2}, {0.45, 0.62}, {315, 405}, true);
        s.liters = 1.75; s.boreStroke = 0.9; s.compression = 10; s.idle = 780; s.redline = 5600; s.inertia = 0.25; cams(s, 116, 388, 332, 604); s.burnVar = 0.09;
        s.headerDia = 0.046; s.line.fixed = true; s.exhaust = {{0.50, 0.050, 12000, 0.98, 0, Part::Collector}, {0.45, 0.070, 1200, 0.91, 0.25, Part::Muffler, false, 0.4}, {0.08, 0.054, 12000, 0.99, 0, Part::Tip}};
        s.steep = 1.4; s.exNoise = 1.5; s.crackle = 0.2; s.popWindow = 1.5; s.inLevel = 0.35; s.mechLevel = 0.22; s.runnerLen = 0.16; s.plenum = 0.7; car(s, 400, 0.6, 0.24, 0.85); gears(s, 2.1, 1, {9.311, 6.454, 4.793, 3.882, 3.307, 2.79}); s.block = {{700, 1500, 3100}}; s.squeal = 0.7;
    });
    add("ducati-1098", "Bikes", "Ducati 1098", "Ducati 1098", "Testastretta 1099", "2007-2009", "1.1 L, 90 degree twin",
        "Two big pistons a quarter-turn apart: 270 degrees, then 450. A gallop low down, a hard drum roll up high.", [](EngineSpec& s) {
        s.hp = 160;
        vee(s, 90, Numbering::Alternate); fires(s, {1, 2}, {0.75, 0.90}, {270, 450}, true);
        s.liters = 1.1; s.boreStroke = 1.607; s.compression = 12.5; s.idle = 1300; s.redline = 10300; s.inertia = 0.066; s.breath = 1.25; cams(s, 116, 386, 336, 604); s.burnVar = 0.06; s.friction = 1.2; s.rodRatio = 1.9;
        s.headerDia = 0.050; s.line.fixed = true; s.exhaust = {{0.40, 0.058, 13000, 0.985, 0, Part::Collector}, {0.35, 0.082, 1200, 0.91, 0.25, Part::Muffler, false, 0.4}, {0.08, 0.054, 13000, 0.99, 0, Part::Tip}};
        s.steep = 1.35; s.crackle = 0.35; s.popWindow = 1.2; s.sparkCut = true; s.runnerLen = 0.16; s.plenum = 1.4; s.inLevel = 0.5; s.mechLevel = 0.3; car(s, 275, 0.36, 0.09, 0.95); gears(s, 1.98, 4.658, {2.467, 1.765, 1.4, 1.182, 1.043, 0.958}); s.squeal = 0.7; s.block = {{1200, 3100, 5200}}; s.pedalTime = 0.13;
    });
    add("panigale-v4", "Bikes", "Ducati Panigale V4", "Ducati Panigale V4", "Desmosedici Stradale", "2018-today", "1.1 L V4, twin-pulse",
        "Pairs of cylinders fire 90 degrees apart, like a twin with an echo. Then it revs to 14,500.", [](EngineSpec& s) {
        s.hp = 214;
        vee(s, 90, Numbering::Corners); fires(s, {1, 3, 4, 2}, {0.52, 0.55, 0.50, 0.57}, {90, 200, 90, 340}, true);
        s.liters = 1.103; s.boreStroke = 1.512; s.compression = 14; s.idle = 1350; s.redline = 14500; s.inertia = 0.036; s.breath = 1.3; cams(s, 116, 388, 332, 606); s.rodRatio = 2.0; s.friction = 1.4;
        s.headerDia = 0.038; s.line.fixed = true; s.exhaust = {{0.45, 0.054, 13000, 0.985, 0, Part::Collector}, {0.30, 0.085, 1200, 0.91, 0.25, Part::Muffler, false, 0.4}, {0.08, 0.052, 13000, 0.99, 0, Part::Tip}};
        s.steep = 1.3; s.crackle = 0.32; s.popWindow = 1.2; s.brap = 0.2; s.sparkCut = true; s.runnerLen = 0.14; s.plenum = 2; s.ductLen = 0.3; s.inLevel = 0.5; s.mechLevel = 0.24; car(s, 278, 0.36, 0.05, 1); topSpeeds(s, {128, 165, 201, 240, 275, 305}); s.squeal = 0.7; s.block = {{1300, 2700, 4800}}; s.pedalTime = 0.13;
    });
    add("yamaha-r1", "Bikes", "Yamaha YZF-R1", "Yamaha YZF-R1", "CP4 crossplane", "2009-2024", "1.0 L crossplane four",
        "Pistons a quarter-turn apart fire at 270, 180, 90 and 180 degrees. An inline four that growls like a V4.", [](EngineSpec& s) {
        s.hp = 197;
        fires(s, {1, 3, 2, 4}, {0.480, 0.486, 0.478, 0.484}, {270, 180, 90, 180});
        s.liters = 0.998; s.boreStroke = 1.552; s.compression = 13; s.rodRatio = 2.0; s.idle = 1300; s.redline = 13700; s.inertia = 0.037; s.breath = 1.28; cams(s, 118, 386, 334, 606); s.friction = 1.4;
        s.headerDia = 0.036; s.line.fixed = true; s.exhaust = {{0.65, 0.052, 13000, 0.98, 0, Part::Collector}, {0.30, 0.085, 1200, 0.91, 0.25, Part::Muffler, false, 0.4}, {0.08, 0.052, 13000, 0.99, 0, Part::Tip}};
        s.steep = 1.25; s.crackle = 0.22; s.brap = 0.2; s.sparkCut = true; s.runnerLen = 0.15; s.plenum = 2.2; s.ductLen = 0.3; s.inLevel = 0.55; car(s, 280, 0.36, 0.05, 1); gears(s, 1.98, 4.188, {2.6, 2.176, 1.842, 1.579, 1.381, 1.25}); s.squeal = 0.7; s.block = {{1300, 2700, 4800}}; s.pedalTime = 0.13;
    });
    add("gsxr-1000", "Bikes", "Suzuki GSX-R1000", "Suzuki GSX-R1000", "999 cc four", "2005-2024", "1.0 L screamer, 14,000 rpm",
        "The classic even-firing superbike: a perfectly regular four spun to 14,000. Pure pitch.", [](EngineSpec& s) {
        s.hp = 199;
        fires(s, {1, 2, 4, 3}, {0.480, 0.484, 0.486, 0.478});
        s.liters = 1.0; s.boreStroke = 1.55; s.compression = 13; s.rodRatio = 2.0; s.idle = 1300; s.redline = 14000; s.inertia = 0.036; s.breath = 1.3; cams(s, 118, 386, 334, 606); s.friction = 1.4;
        s.headerDia = 0.036; s.line.fixed = true; s.exhaust = {{0.70, 0.052, 13000, 0.98, 0, Part::Collector}, {0.30, 0.085, 1200, 0.91, 0.25, Part::Muffler, false, 0.4}, {0.08, 0.052, 13000, 0.99, 0, Part::Tip}};
        s.steep = 1.25; s.crackle = 0.18; s.brap = 0.2; s.sparkCut = true; s.runnerLen = 0.15; s.plenum = 2.2; s.ductLen = 0.3; s.inLevel = 0.55; car(s, 280, 0.36, 0.055, 1); gears(s, 1.98, 4.188, {2.562, 2.052, 1.714, 1.5, 1.36, 1.269}); s.squeal = 0.7; s.block = {{1300, 2700, 4800}}; s.pedalTime = 0.13;
    });
    add("street-triple", "Bikes", "Triumph Street Triple", "Triumph Street Triple", "765 triple", "2017-today", "765 cc inline three",
        "Fires every 240 degrees: 1.5 pulses per turn, between a twin's thump and a four's scream.", [](EngineSpec& s) {
        s.hp = 121;
        fires(s, {1, 2, 3}, {0.470, 0.455, 0.475});
        s.liters = 0.765; s.boreStroke = 1.46; s.compression = 13.2; s.rodRatio = 1.9; s.idle = 1250; s.redline = 12600; s.inertia = 0.029; s.breath = 1.25; cams(s, 120, 382, 338, 602); s.friction = 1.3; s.burnVar = 0.04;
        s.headerDia = 0.038; s.line.fixed = true; s.exhaust = {{0.60, 0.050, 12000, 0.98, 0, Part::Collector}, {0.32, 0.090, 1200, 0.91, 0.25, Part::Muffler, false, 0.4}, {0.08, 0.048, 12000, 0.99, 0, Part::Tip}};
        s.steep = 1.2; s.crackle = 0.15; s.brap = 0.2; s.sparkCut = true; s.runnerLen = 0.17; s.plenum = 1.8; s.ductLen = 0.3; s.inLevel = 0.60; s.mechLevel = 0.20; s.gearWhine = 0.15; car(s, 268, 0.5, 0.06, 1); topSpeeds(s, {103, 138, 171, 200, 226, 250}); s.squeal = 0.7; s.block = {{1150, 2400, 4400}}; s.pedalTime = 0.13;
    });
    add("ktm-450", "Bikes", "KTM 450 SX-F", "KTM 450 SX-F", "450 single", "2013-today", "450 cc four-stroke single",
        "One big piston, one bang every two turns. You can count them at idle; at 11,000 they blur into a bark.", [](EngineSpec& s) {
        s.hp = 60;
        fires(s, {1}, {0.70});
        s.liters = 0.45; s.boreStroke = 1.50; s.compression = 12.8; s.idle = 1900; s.redline = 11200; s.inertia = 0.022; s.breath = 1.25; cams(s, 114, 390, 330, 606); s.burnVar = 0.07; s.friction = 1.4; s.rodRatio = 1.8;
        s.headerDia = 0.042; s.line.fixed = true; s.exhaust = {{0.25, 0.046, 13000, 0.985, 0, Part::Collector}, {0.38, 0.075, 1200, 0.91, 0.25, Part::Muffler, false, 0.4}, {0.06, 0.042, 13000, 0.99, 0, Part::Tip}};
        s.steep = 1.4; s.crackle = 0.45; s.popWindow = 1.5; s.sparkCut = true; s.runnerLen = 0.13; s.plenum = 1.2; s.ductLen = 0.2; s.inLevel = 0.45; s.mechLevel = 0.25; car(s, 190, 0.65, 0.09, 0.7); topSpeeds(s, {57, 75, 95, 117, 140}); s.squeal = 0; s.block = {{1300, 2800, 5000}}; s.pedalTime = 0.12;
    });
    add("ktm-200", "Bikes", "KTM 200 EXC", "KTM 200 EXC two-stroke", "200 two-stroke", "1998-2016", "200 cc, expansion chamber",
        "Fires every turn. The fat pipe is a tuned echo that pushes fresh mixture back in, but only near one speed: that is the powerband.", [](EngineSpec& s) {
        s.hp = 40;
        s.kind = Kind::TwoStroke; fires(s, {1}, {0.18}, {360}, false, 360);
        s.liters = 0.20; s.friction = 1.5; s.boreStroke = 0.92; s.compression = 8.5; s.idle = 1700; s.redline = 9200; s.inertia = 0.015; s.breath = 1.6; s.evo = 86; s.ivo = 116; s.burnVar = 0.10; s.burnDur = 46;
        s.headerDia = 0.040; s.line.fixed = true;
        s.exhaust = {{0.20, 0.052, 12000, 0.99, 0, Part::Chamber}, {0.16, 0.078, 12000, 0.99, 0, Part::Chamber}, {0.22, 0.110, 12000, 0.99, 0, Part::Chamber},
                     {0.10, 0.060, 12000, 0.99, 0, Part::Chamber}, {0.22, 0.026, 12000, 0.98, 0, Part::Pipe}, {0.24, 0.036, 5000, 0.93, 0.10, Part::Muffler}, {0.05, 0.030, 12000, 0.99, 0, Part::Tip}};
        s.steep = 1.2; s.runnerLen = 0.12; s.plenum = 0.6; s.ductLen = 0.25; s.inLevel = 0.40; s.mechLevel = 0.20; car(s, 185, 0.65, 0.09, 0.65); topSpeeds(s, {42, 58, 77, 98, 125}); s.squeal = 0; s.block = {{1300, 2800, 5000}}; s.pedalTime = 0.12;
    });
    // Bore, stroke, power and weight are Honda's; the seven speeds are estimates.
    add("honda-rc166", "Bikes", "Honda RC166", "Honda RC166 (Grand Prix 250)", "250 cc six", "1966-1967", "250 cc six, six megaphones",
        "Six cylinders the size of egg cups, four valves in each, and an open megaphone for every one. At 18,000 rpm it fires 900 times a second.", [](EngineSpec& s) {
        s.hp = 60;
        fires(s, {1, 5, 3, 6, 2, 4}, {0.34, 0.345, 0.35, 0.348, 0.343, 0.338});
        for (size_t i = 0; i < s.cyl.size(); ++i) s.cyl[i].bank = s.order[i] - 1;
        s.liters = 0.2456; s.boreStroke = 1.323; s.compression = 11; s.idle = 4200; s.redline = 18500; s.inertia = 0.0042; s.breath = 1.3; cams(s, 112, 394, 326, 612); s.burnVar = 0.05; s.burnDur = 58; s.friction = 1.6; s.rodRatio = 2.1;
        s.headerDia = 0.023; s.line.fixed = true; s.exhaust = {{0.16, 0.030, 15000, 0.99, 0, Part::Chamber}, {0.14, 0.041, 15000, 0.99, 0, Part::Chamber}, {0.12, 0.053, 15000, 0.99, 0, Part::Tip}};
        s.steep = 1.35; s.exNoise = 0.7; s.crackle = 0.25; s.popLoud = 0.7; s.popWindow = 1; s.carburetor = true; s.sparkCut = true; s.runnerLen = 0.09; s.plenum = 1.2; s.ductLen = 0.08; s.inLevel = 0.5; s.mechLevel = 0.24; s.gearWhine = 0.4;
        car(s, 190, 0.24, 0.12, 0.85); topSpeeds(s, {104, 136, 163, 187, 208, 227, 246}); s.squeal = 0.4; s.block = {{1600, 3400, 5600}}; s.pedalTime = 0.1;
    });
    add("ninja-h2", "Bikes", "Kawasaki Ninja H2", "Kawasaki Ninja H2", "998 supercharged", "2015-2018", "1.0 supercharged four that chirps",
        "Gears spin a palm-sized wheel nine times faster than the crank. Shut the throttle, and a valve lets the packed air out in quick puffs: the chirp.", [](EngineSpec& s) {
        s.hp = 197;
        fires(s, {1, 2, 4, 3}, {0.430, 0.436, 0.438, 0.428});
        s.liters = 0.998; s.boreStroke = 1.382; s.compression = 8.5; s.rodRatio = 2.0; s.idle = 1200; s.redline = 14000; s.inertia = 0.046; s.breath = 0.95; cams(s, 122, 380, 342, 598); s.friction = 1.4;
        s.headerDia = 0.039; s.line.fixed = true; s.exhaust = {{0.55, 0.054, 13000, 0.98, 0, Part::Collector}, {0.34, 0.095, 1200, 0.91, 0.25, Part::Muffler, false, 0.4}, {0.08, 0.055, 13000, 0.99, 0, Part::Tip}};
        s.steep = 1.25; s.crackle = 0.2; s.brap = 0.2; s.sparkCut = true; s.runnerLen = 0.13; s.plenum = 2.2; s.ductLen = 0.25; s.blown = Blown::Roots; s.boostBar = 1.1; s.rotors = {Rotors::Wheel, 9.2, 6}; s.rotors.full = 0.70; s.whistle = 1.2; s.bov = Valve::Flutter; s.vents = true;
        s.inLevel = 0.55; s.mechLevel = 0.22; s.gearWhine = 0.2; car(s, 315, 0.36, 0.05, 1.05); gears(s, 2.0, 3.791, {3.188, 2.526, 2.045, 1.727, 1.524, 1.348}); s.squeal = 0.7; s.block = {{1300, 2700, 4800}}; s.pedalTime = 0.13;
    });
    // Overall gear ratios, 4,610 turns of the crank to the mile in top and the weight are from Cycle World's road test.
    add("kawasaki-h1", "Bikes", "Kawasaki H1 500", "Kawasaki H1 Mach III", "500 two-stroke triple", "1969-1975", "500 cc two-stroke triple",
        "A two-stroke fires on every turn, so three cylinders beat like a six. Each has a pipe tuned to one speed: below 5,500 it burbles, then it goes.", [](EngineSpec& s) {
        s.hp = 60;
        s.kind = Kind::TwoStroke; fires(s, {1, 2, 3}, {0.20, 0.205, 0.202}, {}, false, 360);
        for (size_t i = 0; i < s.cyl.size(); ++i) s.cyl[i].bank = s.order[i] - 1;
        s.liters = 0.4985; s.friction = 1.4; s.boreStroke = 1.02; s.compression = 6.8; s.idle = 1200; s.redline = 8800; s.inertia = 0.030; s.breath = 1.5; s.evo = 90; s.ivo = 118; s.burnVar = 0.12; s.burnDur = 46;
        s.headerDia = 0.036; s.line.fixed = true;
        s.exhaust = {{0.30, 0.047, 12000, 0.99, 0, Part::Chamber}, {0.24, 0.066, 12000, 0.99, 0, Part::Chamber}, {0.26, 0.082, 12000, 0.99, 0, Part::Chamber},
                     {0.12, 0.052, 12000, 0.99, 0, Part::Chamber}, {0.20, 0.026, 12000, 0.98, 0, Part::Pipe}, {0.22, 0.040, 3200, 0.93, 0.10, Part::Muffler}, {0.06, 0.032, 12000, 0.99, 0, Part::Tip}};
        s.steep = 1.2; s.carburetor = true; s.runnerLen = 0.12; s.plenum = 1.6; s.ductLen = 0.25; s.inLevel = 0.48; s.mechLevel = 0.24; car(s, 249, 0.45, 0.16, 0.75); gears(s, 2.039, 1, {15.95, 10.15, 7.90, 6.66, 5.84}); s.squeal = 0.6; s.block = {{1200, 2700, 4900}}; s.pedalTime = 0.13;
    });

    // ---- work, war and other business ---------------------------------------------------------------------
    add("volvo-fh", "Heavy and odd", "Volvo FH truck", "Volvo FH semi-truck", "D13 diesel", "2005-today", "13 L turbo diesel six",
        "Thirteen liters that never pass 2,150 rpm. Clatter from the injection, and a turbo whistling the tune.", [](EngineSpec& s) {
        s.hp = 500;
        s.diesel = true; fires(s, {1, 5, 3, 6, 2, 4}, {0.54, 0.38, 0.21, 0.21, 0.38, 0.54});
        s.liters = 13; s.boreStroke = 0.81; s.compression = 16.5; s.idle = 600; s.redline = 2150; s.inertia = 9; cams(s, 126, 372, 348, 580); s.burnVar = 0.05; s.friction = 1.3;
        s.headerDia = 0.055; s.line.dia = 0.127; s.line.tip = 0.127; s.line.cats = false; s.line.quiet = 0.9; s.steep = 0.8; turbo(s, 1.9, 1.9, Valve::None, 1.0); s.plenum = 12;
        s.inLevel = 0.30; s.mechLevel = 0.62; car(s, 17000, 5.5, 0.45, 0.35); topSpeeds(s, {8, 13, 20, 29, 41, 56, 73, 90, 110}); s.block = {{620, 1450, 2700}}; s.pedalTime = 0.30;
    });
    add("cummins", "Heavy and odd", "Ram 2500 Cummins", "Dodge Ram 2500 Cummins", "5.9 24-valve", "1998-2007", "5.9 turbo diesel six",
        "A truck engine in a pickup. Big mechanical clatter at idle, then the turbo takes over completely.", [](EngineSpec& s) {
        s.hp = 325;
        s.diesel = true; fires(s, {1, 5, 3, 6, 2, 4}, {0.43, 0.31, 0.19, 0.19, 0.31, 0.43});
        s.liters = 5.9; s.boreStroke = 0.85; s.compression = 17; s.idle = 780; s.redline = 3300; s.inertia = 2.6; cams(s, 126, 372, 348, 580); s.burnVar = 0.06; s.friction = 1.2;
        s.headerDia = 0.046; s.line.dia = 0.100; s.line.tip = 0.125; s.line.cats = false; s.line.resonator = false; s.line.quiet = 0.35; s.steep = 0.9; turbo(s, 1.7, 1.2, Valve::None, 1.5); s.plenum = 7;
        s.inLevel = 0.36; s.mechLevel = 0.60; car(s, 3080, 1.4, 0.4, 0.7); gears(s, 2.48, 3.73, {5.63, 3.38, 2.04, 1.39, 1, 0.73}); s.block = {{700, 1600, 3000}}; s.pedalTime = 0.25;
    });
    add("john-deere-b", "Heavy and odd", "John Deere B", "John Deere Model B tractor", "2.9 twin", "1935-1952", "2.9 L, 1,250 rpm two-popper",
        "Two sideways cylinders fire 180 degrees apart, then rest for 540. Farmers called it Johnny Popper.", [](EngineSpec& s) {
        s.hp = 25;
        fires(s, {1, 2}, {0.30, 0.42}, {180, 540});
        s.liters = 2.87; s.boreStroke = 0.82; s.compression = 5.5; s.idle = 420; s.redline = 1350; s.inertia = 3.4; s.breath = 0.8; cams(s, 128, 372, 350, 572); s.burnVar = 0.12; s.friction = 0.9;
        s.headerDia = 0.050; s.line.fixed = true; s.exhaust = {{0.25, 0.060, 8000, 0.98, 0, Part::Collector}, {0.50, 0.100, 4500, 0.95, 0, Part::Muffler}, {0.45, 0.058, 9000, 0.98, 0, Part::Tip}};
        s.steep = 1.0; s.exNoise = 1.3; s.crackle = 0.1; s.popWindow = 2; s.carburetor = true; s.plenum = 2; s.inLevel = 0.25; s.mechLevel = 0.30; car(s, 1900, 2, 0.6, 0.6); topSpeeds(s, {2.6, 4.3, 6.0, 7.8, 10, 17.4}); s.squeal = 0; s.block = {{480, 1100, 2300}}; s.pedalTime = 0.6;
    });
    add("model-t", "Heavy and odd", "Ford Model T", "Ford Model T", "2.9 flathead four", "1908-1927", "2.9 L, 20 horsepower",
        "Low compression, tiny valves and a pipe out of the back. It putters. Fifteen million were sold sounding like this.", [](EngineSpec& s) {
        s.hp = 20;
        fires(s, {1, 2, 4, 3}, {0.30, 0.24, 0.20, 0.26});
        s.liters = 2.9; s.boreStroke = 0.94; s.compression = 4.0; s.idle = 420; s.redline = 1900; s.inertia = 1.2; s.breath = 0.55; cams(s, 134, 366, 356, 564); s.burnVar = 0.14; s.friction = 0.8;
        s.headerDia = 0.036; s.line.fixed = true; s.exhaust = {{0.40, 0.040, 7000, 0.97, 0, Part::Collector}, {1.2, 0.040, 7000, 0.97}, {0.42, 0.120, 3600, 0.94, 0.05, Part::Muffler}, {0.25, 0.030, 9000, 0.98, 0, Part::Tip}};
        s.steep = 0.8; s.crackle = 0.25; s.popWindow = 2; s.carburetor = true; s.inLevel = 0.25; s.mechLevel = 0.45; car(s, 750, 1.6, 0.5, 0.45); gears(s, 2.39, 3.64, {2.75, 1}); s.squeal = 0; s.block = {{560, 1300, 2600}}; s.pedalTime = 0.4;
    });
    add("chainsaw", "Heavy and odd", "Chainsaw", "Professional chainsaw", "70 cc two-stroke", "any forest", "70 cc, 13,000 rpm",
        "A two-stroke with a box instead of a tuned pipe. No gears, no road: just revs and a chain to drag round. The brake pedal is the wood.", [](EngineSpec& s) {
        s.hp = 5.6;
        s.kind = Kind::TwoStroke; fires(s, {1}, {0.05}, {360}, false, 360);
        s.liters = 0.070; s.friction = 1.4; s.boreStroke = 1.45; s.compression = 8.5; s.idle = 2800; s.redline = 13000; s.inertia = 0.0024; s.breath = 1.5; s.evo = 96; s.ivo = 120; s.burnVar = 0.12; s.burnDur = 46;
        s.headerDia = 0.030; s.line.fixed = true; s.exhaust = {{0.06, 0.070, 7000, 0.96, 0, Part::Muffler}, {0.05, 0.026, 13000, 0.99, 0, Part::Tip}};
        s.steep = 1.3; s.exNoise = 1.4; s.runnerLen = 0.06; s.plenum = 0.25; s.ductLen = 0.08; s.inLevel = 0.5; s.mechLevel = 0.35; s.squeal = 0; s.block = {{1500, 3200, 5600}}; s.pedalTime = 0.08;
    });
    add("spitfire", "Heavy and odd", "Spitfire Merlin", "Supermarine Spitfire", "Rolls-Royce Merlin", "1936-1948", "27 L V12, twelve open stubs",
        "Twelve cylinders, twelve stubby pipes, no muffler. The propeller turns at half speed and chops everything.", [](EngineSpec& s) {
        s.hp = 1470;
        vee(s, 60, Numbering::Split); fires(s, {1, 12, 4, 9, 2, 11, 6, 7, 3, 10, 5, 8}, {0.16});
        for (size_t i = 0; i < s.cyl.size(); ++i) s.cyl[i].bank = s.order[i] - 1;           // every cylinder has a "bank", and a stack, of its own
        s.liters = 27; s.boreStroke = 0.9; s.compression = 6.0; s.idle = 600; s.redline = 3000; s.inertia = 22; cams(s, 114, 384, 340, 598); s.burnVar = 0.10;
        s.headerDia = 0.062; s.line.fixed = true; s.exhaust = {{0.16, 0.066, 14000, 0.99, 0, Part::Tip}};
        s.steep = 1.3; s.crackle = 0.4; s.popWindow = 2.5; s.carburetor = true; s.exNoise = 0.35; s.airHz = 1600; s.plenum = 14; s.runnerLen = 0.4; s.blown = Blown::Roots; s.boostBar = 0.6; s.rotors = {Rotors::Wheel, 9.09, 16}; s.rotors.bypass = false; s.whistle = 0.35;
        s.inLevel = 0.25; s.mechLevel = 0.20; s.propeller = true; s.propGear = 0.477; s.propBlades = 4; s.propLevel = 0.5; s.block = {{600, 1300, 2600}}; s.pedalTime = 0.8;
    });
    add("wright-cyclone", "Heavy and odd", "Wright Cyclone", "Wright R-1820 Cyclone", "R-1820 radial", "1931-1950s", "30 L nine-cylinder radial",
        "Nine cylinders in a star around one crankpin, firing every second one: 1-3-5-7-9-2-4-6-8. The pipes differ in length, so it chuffs.", [](EngineSpec& s) {
        s.hp = 1000;
        s.layout = Layout::Radial; fires(s, {1, 3, 5, 7, 9, 2, 4, 6, 8}, {0.35, 0.42, 0.48, 0.55, 0.62, 0.70, 0.75, 0.82, 0.90});
        s.liters = 30; s.boreStroke = 0.89; s.compression = 6.7; s.idle = 520; s.redline = 2400; s.inertia = 30; cams(s, 112, 390, 338, 600); s.burnVar = 0.13;
        s.headerDia = 0.072; s.line.fixed = true; s.exhaust = {{0.60, 0.120, 9000, 0.98, 0, Part::Collector}, {0.40, 0.120, 9000, 0.98, 0, Part::Tip}};
        s.steep = 1.1; s.crackle = 0.25; s.popWindow = 2.5; s.carburetor = true; s.exNoise = 0.7; s.airHz = 3200; s.plenum = 14; s.runnerLen = 0.6; s.inLevel = 0.2; s.mechLevel = 0.22; s.propeller = true; s.propGear = 0.5625; s.propBlades = 3; s.propLevel = 0.75; s.block = {{520, 1200, 2400}}; s.pedalTime = 0.9;
    });
    add("fiat-s76", "Heavy and odd", "Fiat S76", "Fiat S76, the Beast of Turin", "28.4 four", "1910-1911", "28 L four, four open stubs",
        "Each cylinder holds seven liters and ends in a short open pipe. At idle you can count the blasts, and whatever hasn't burned by then burns outside.", [](EngineSpec& s) {
        s.hp = 290; s.byHand = true;
        fires(s, {1, 3, 4, 2}, {0.24});
        for (size_t i = 0; i < s.cyl.size(); ++i) s.cyl[i].bank = s.order[i] - 1;
        s.liters = 28.353; s.boreStroke = 0.76; s.compression = 4.8; s.idle = 380; s.redline = 1900; s.inertia = 14; s.breath = 0.8; cams(s, 122, 376, 350, 582); s.burnVar = 0.13; s.friction = 0.9;
        s.headerDia = 0.100; s.line.fixed = true; s.exhaust = {{0.20, 0.105, 12000, 0.99, 0, Part::Tip}};
        s.steep = 1.3; s.exNoise = 0.7; s.airHz = 3000; s.crackle = 0.6; s.popWindow = 2.5; s.carburetor = true; s.plenum = 12; s.runnerLen = 0.5; s.inLevel = 0.25; s.mechLevel = 0.26; s.gearWhine = 0.25;
        car(s, 1800, 1.35, 0.6, 0.55); topSpeeds(s, {62, 104, 155, 216}); s.squeal = 0.3; s.block = {{420, 1000, 2100}}; s.pedalTime = 0.5;
    });
    // Firing order from Detroit Diesel's own tune-up sheet, for an engine that turns to the right. The angle of the V is an estimate.
    add("detroit-8v71", "Heavy and odd", "Detroit 8V-71", "Detroit Diesel 8V-71 truck", "8V-71N two-stroke diesel", "1957-1995", "9.3 two-stroke diesel V8, 318 hp",
        "A two-stroke fires on every turn, so at 2,100 rpm it sounds like 4,200. The blower that feeds its cylinders from below screams along.", [](EngineSpec& s) {
        s.hp = 318;
        s.kind = Kind::TwoStroke; s.uniflow = true; s.diesel = true; vee(s, 63.5, Numbering::Split); fires(s, {1, 7, 3, 8, 4, 6, 2, 5}, {0.22, 0.17, 0.17, 0.22}, {26.5, 63.5, 26.5, 63.5, 26.5, 63.5, 26.5, 63.5}, false, 360);
        s.liters = 9.3; s.boreStroke = 0.85; s.compression = 18.7; s.rodRatio = 2.0; s.idle = 520; s.redline = 2250; s.inertia = 5.5; s.evo = 98; s.evc = 236; s.ivo = 132; s.ivc = 228; s.burnVar = 0.05; s.friction = 1.2;
        s.headerDia = 0.055; s.line.dia = 0.108; s.line.tip = 0.127; s.line.cats = false; s.line.resonator = false; s.line.quiet = 0.52; s.steep = 1.25; s.plenum = 9; s.runnerLen = 0.08; s.blown = Blown::Roots; s.boostBar = 0.3; s.rotors = {Rotors::Roots, 2.05, 6, {{1, 0.45, 0.30, 0.20, 0.10, 0.06, 0, 0, 0}}, 0.12, 40, 0.10}; s.rotors.bypass = false; s.whistle = 1.2;
        s.inLevel = 0.42; s.mechLevel = 0.55; car(s, 15000, 7, 0.45, 0.4); topSpeeds(s, {9, 12, 16, 22, 29, 38, 50, 66, 86, 110}); s.squeal = 0.6; s.block = {{640, 1480, 2800}}; s.pedalTime = 0.25;
    });
    // Bore, stroke, speed and flywheels as listed for the 1909 Type T, one of the few that stood upright.
    add("hit-and-miss", "Heavy and odd", "Hit-and-miss engine", "Fairbanks-Morse farm engine", "Type T, 2 hp", "1909", "1.2 L single, fires when it has to",
        "When it runs fast enough it props its exhaust valve open and coasts. Slower, it fires once. The gas sets the speed, and the brake is the work.", [](EngineSpec& s) {
        s.hp = 2;
        s.hitMiss = s.byHand = true; fires(s, {1}, {0.12});
        s.liters = 1.236; s.boreStroke = 0.667; s.compression = 4.2; s.idle = 280; s.redline = 420; s.inertia = 5.0; s.breath = 0.55; cams(s, 134, 372, 368, 566); s.burnVar = 0.10; s.friction = 0.45; s.rodRatio = 2.3;
        s.headerDia = 0.036; s.line.fixed = true; s.exhaust = {{0.16, 0.036, 9000, 0.98, 0, Part::Pipe}, {0.20, 0.090, 2000, 0.95, 0.05, Part::Muffler}, {0.10, 0.034, 9000, 0.98, 0, Part::Tip}};
        s.steep = 1.0; s.exNoise = 0.6; s.airHz = 3500; s.carburetor = true; s.plenum = 1.0; s.runnerLen = 0.10; s.ductLen = 0.12; s.inLevel = 0.5; s.mechLevel = 0.45; s.squeal = 0; s.block = {{520, 1300, 2700}}; s.pedalTime = 0.3;
    });
    add("fart", "Heavy and odd", "Fart Engine", "The Fart Engine", "100 cc, natural gas", "after lunch", "100 cc, one loose valve",
        "One loose valve and a pressure problem. Press the gas to let it out, hold the brake to hold it in. Physically accurate, sadly.", [](EngineSpec& s) {
        s.hp = 1;
        s.kind = Kind::TwoStroke; fires(s, {1}, {0.05}, {360}, false, 360);
        s.liters = 0.10; s.compression = 7; s.idle = 1500; s.redline = 8000; s.inertia = 0.006; s.friction = 0.8; s.breath = 1.6; s.evo = 86; s.ivo = 116; s.burnVar = 0.25; s.burnDur = 60; s.flap = true;
        s.headerDia = 0.040; s.line.fixed = true; s.exhaust = {{0.10, 0.034, 2600, 0.90, 0, Part::Pipe}, {0.05, 0.045, 2600, 0.90, 0, Part::Tip}};
        s.crackle = 0.4; s.runnerLen = 0.12; s.plenum = 0.6; s.ductLen = 0.25; s.inLevel = 0; s.mechLevel = 0; car(s, 80, 0.66, 0.15, 0.7); topSpeeds(s, {12, 23, 40}); s.squeal = 0; s.pedalTime = 0.10;
        // popLoud is lunch, popSharp tension, brap moisture: see retune()
        s.popSharp = 0.6; s.brap = 0.1;
        s.kits = {{"Beans", "More of it, for longer. Allow twenty minutes.", {{"popLoud", 2.3}, {"popSharp", 0.65}, {"brap", 0.25}}, {}},
                  {"Tuba", "Low, slow and proud of it.", {{"popLoud", 1.6}, {"popSharp", 0.5}, {"brap", 0.1}}, {}},
                  {"Loose seal", "Proceed with caution.", {{"popLoud", 1.3}, {"popSharp", 1.1}, {"brap", 1}}, {}},
                  {"Motorboat", "Steady, brisk and going nowhere.", {{"popLoud", 2.0}, {"popSharp", 0.85}, {"brap", 0}}, {}},
                  {"It was the chair", "One long creak. Nobody believes you.", {{"popLoud", 0.8}, {"popSharp", 0.3}, {"brap", 0.3}}, {}},
                  {"Chili night", "All of it, and then some. Open a window.", {{"popLoud", 2.6}, {"popSharp", 1.1}, {"brap", 0.7}}, {}}};
    });
    // Where the parts sit under each car, meters of pipe: collector to catalyst, catalyst to resonator, resonator to muffler,
    // muffler to tip, and how many tailpipes share the gas of one bank. Estimates that follow from the wheelbase and from where the engine and the catalyst are. No two cars
    // have the same, so no two ring at the same notes.
    struct Run { const char* id; double col, front, mid, rear; int tails = 1; };
    for (const Run& r : std::initializer_list<Run>{
        {"bmw-435i", 0.13, 0.93, 0.97, 0.40, 2}, {"bmw-m3-e46", 0.15, 0.58, 1.45, 0.33, 4}, {"supra-mk4", 0.32, 0.48, 1.04, 0.30},
        {"skyline-r34", 0.48, 0.62, 0.87, 0.31}, {"audi-quattro-s1", 0.28, 0.73, 0.86, 0.49}, {"audi-rs3", 0.14, 0.73, 1.08, 0.42, 2},
        {"golf-gti", 0.10, 0.80, 1.00, 0.41, 2}, {"focus-rs", 0.13, 1.06, 1.19, 0.51, 2}, {"vw-cc", 0.14, 1.16, 0.63, 0.74, 2}, {"evo-ix", 0.68, 0.26, 0.97, 0.31},
        {"honda-s2000", 0.29, 0.73, 0.86, 0.29, 2}, {"mini-r53", 0.24, 0.55, 0.79, 0.26, 2}, {"integra-type-r", 0.34, 0.87, 0.91, 0.21}, {"ae86", 0.52, 0.56, 1.05, 0.26},
        {"mx5-na", 0.80, 0.28, 0.85, 0.25}, {"golf-tdi", 0.16, 0.68, 1.25, 0.23, 2}, {"alfa-156-gta", 0.43, 0.50, 0.98, 0.47},
        {"nissan-350z", 0.29, 0.71, 1.04, 0.53}, {"nissan-gtr", 0.31, 0.75, 1.00, 0.35, 2}, {"golf-vr6", 0.45, 0.34, 0.82, 0.50, 2},
        {"corvette-c6", 0.25, 0.52, 1.32, 0.27, 2}, {"mustang-gt", 0.16, 0.66, 1.37, 0.26}, {"mustang-gt350", 0.16, 0.60, 1.30, 0.34, 2},
        {"hellcat", 0.18, 0.73, 1.33, 0.38}, {"mustang-69", 0.36, 0.93, 0.94, 0.73}, {"c63-amg", 0.13, 1.02, 1.17, 0.42, 2},
        {"bmw-m3-e92", 0.15, 0.62, 1.47, 0.30, 2}, {"bmw-m5-e60", 0.13, 0.71, 1.43, 0.34, 2}, {"lexus-lfa", 0.33, 0.37, 1.43, 0.26},
        {"dodge-viper", 0.31, 0.45, 0.52, 0.24}, {"ferrari-812", 0.17, 0.51, 1.36, 0.26, 2}, {"subaru-sti", 0.45, 0.64, 0.69, 0.36, 4},
        {"rx7-fd", 0.40, 0.42, 0.90, 0.31}, {"rx3-peripheral", 0.35, 0.65, 1.05, 0.40}, {"ferrari-458", 0.21, 0.26, 0.22, 0.41},
        {"ferrari-f40", 0.29, 0.42, 0.40, 0.23}, {"huracan", 0.20, 0.26, 0.36, 0.34, 2}, {"aventador", 0.20, 0.29, 0.40, 0.23},
        {"mclaren-f1", 0.22, 0.28, 0.52, 0.22, 2}, {"porsche-993", 0.26, 0.36, 0.32, 0.22}, {"porsche-gt3", 0.18, 0.26, 0.38, 0.30},
        {"f1-v6-hybrid", 0.22, 0.33, 0.39, 0.16}, {"volvo-fh", 0.50, 0.70, 1.90, 1.60}, {"cummins", 0.40, 0.75, 2.20, 0.55},
        {"gr-yaris", 0.37, 1.08, 1.47, 0.25, 2}, {"bugatti-chiron", 0.33, 0.37, 0.54, 0.43, 2}, {"detroit-8v71", 0.43, 0.86, 1.74, 1.51},
        {"jaguar-ftype-svr", 0.17, 0.84, 1.37, 0.55, 2}, {"aston-v12-vantage", 0.19, 0.62, 1.20, 0.54}, {"touareg-v10-tdi", 0.24, 0.98, 1.31, 0.62, 2}, {"bmw-m12", 0.19, 0.30, 0.28, 0.20}
        }) for (EngineSpec& s : list) if (s.id == r.id) { s.line.col = r.col; s.line.front = r.front; s.line.mid = r.mid; s.line.rear = r.rear; s.line.tails = r.tails; }
    // What the drawing needs besides: how many valves, what works them, and which engines are cooled by air.
    const auto each = [&](std::initializer_list<const char*> ids, auto set) { for (const char* id : ids) for (EngineSpec& s : list) if (s.id == id) set(s); };
    each({"golf-tdi", "touareg-v10-tdi", "golf-vr6", "corvette-c6", "hellcat", "mustang-69", "gasser-55", "nascar", "dodge-viper", "porsche-993", "vw-beetle", "john-deere-b", "model-t", "wright-cyclone", "porsche-917", "brm-v16", "top-fuel", "hit-and-miss", "bugatti-35b"}, [](EngineSpec& s) { s.valves = 2; });      // the Bugatti has a second one for the intake, all of them under one camshaft
    each({"corvette-c6", "hellcat", "mustang-69", "gasser-55", "nascar", "dodge-viper", "vw-beetle", "harley", "cummins", "john-deere-b", "wright-cyclone", "top-fuel", "detroit-8v71", "hit-and-miss"}, [](EngineSpec& s) { s.train = Valvetrain::Pushrods; });
    each({"model-t"}, [](EngineSpec& s) { s.train = Valvetrain::SideValves; });
    each({"porsche-993", "vw-beetle", "harley", "chainsaw", "wright-cyclone", "porsche-917", "honda-rc166", "kawasaki-h1"}, [](EngineSpec& s) { s.finned = true; });
    each({"bugatti-35b", "brm-v16", "ninja-h2", "detroit-8v71"}, [](EngineSpec& s) { s.geared = true; });
    each({"hit-and-miss"}, [](EngineSpec& s) { s.wheels = 3; }); each({"top-fuel"}, [](EngineSpec& s) { s.raised = true; });
    // The order every app shows: Adam's twelve families, and in each the smallest engine first.
    static const std::vector<std::string> families{"Threes", "Fours", "Fives", "Sixes", "V8", "V10", "V12 and up", "Boxers", "Racing", "Rotary", "Bikes", "Heavy and odd"};
    const auto place = [](const EngineSpec& s) { return std::make_pair(std::find(families.begin(), families.end(), s.family), s.liters); };
    std::stable_sort(list.begin(), list.end(), [&](const EngineSpec& a, const EngineSpec& b) { return place(a) < place(b); });
    return list;
}
