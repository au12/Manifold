// SPDX-License-Identifier: MIT
// For the loudspeaker in a phone, and only for that: headphones, cars and other speakers get the sound as it is, and so do recordings.
// It is a few millimetres wide and plays next to nothing under 300 Hz, where a big engine has most of its sound. What is left of a V8
// is roughness and hiss, and the deep notes it can't play make it rattle. An ear that hears the overtones of a deep note hears the note as well,
// so this makes overtones of what lies too deep, puts them where the loudspeaker does play, and leaves the deep notes themselves out.
#pragma once
#include "../../core/dsp.hpp"

class Voice {
public:
    Voice() {
        for (int c = 0; c < 2; ++c) { cut[c][0].highpass(150, 0.54, RATE); cut[c][1].highpass(150, 1.31, RATE); }
        deep[0].lowpass(230, 0.54, RATE); deep[1].lowpass(230, 1.31, RATE); rumble.highpass(28, 0.7, RATE); from.highpass(260, 0.7, RATE); upTo[0].lowpass(1100, 0.54, RATE); upTo[1].lowpass(1100, 1.31, RATE);
    }
    void run(float* a, int n, bool on) {
        const double to = on ? 1 : 0; if (mix == 0 && !on) return;
        for (int i = 0; i < n; ++i) {
            mix = clampd(mix + (to > mix ? 1.0 : -1.0) / 4800, 0, 1);                               // plugging in headphones is no jump
            const double L = a[2 * i], R = a[2 * i + 1], low = deep[1].run(deep[0].run(rumble.run(0.5 * (L + R))));
            power += (low * low > power ? 0.002 : 0.0004) * (low * low - power); const double size = std::sqrt(power) + 1e-5;
            // Bent by as much whatever its level, or a quiet engine would have none and a loud one would buzz. Bent more one way than the other, for even and odd overtones.
            const double x = low / size, bent = size * std::tanh(1.4 * x + 0.7);
            // The note itself stays out of it (0.7 is how much of it the curve lets through), or it would meet the other half of the sound upside down and vanish.
            const double over = upTo[1].run(upTo[0].run(from.run(bent - 0.7 * low)));
            double l = cut[0][1].run(cut[0][0].run(L)) + MUCH * over, r = cut[1][1].run(cut[1][0].run(R)) + MUCH * over;
            l = L + (l - L) * mix; r = R + (r - R) * mix;
            a[2 * i] = static_cast<float>(soft(l)); a[2 * i + 1] = static_cast<float>(soft(r));
        }
    }
    static double soft(double x) { const double m = std::fabs(x); return m < 0.8 ? x : std::copysign(0.8 + 0.19 * std::tanh((m - 0.8) / 0.19), x); }      // a peak bends instead of breaking off
private:
    static constexpr double MUCH = 3;            // measured: a V8 at a third of its revs is as loud and as much a note through a phone as it is on a desk
    Biquad cut[2][2], deep[2], rumble, from, upTo[2]; double power = 0, mix = 0;
};
