// SPDX-License-Identifier: MIT
// Microphones, space and mastering. Also the tape machine that makes slow motion.
#pragma once
#include <atomic>
#include "engine.hpp"

enum class Mic { Outside = 0, EngineBay = 1, Cabin = 2, Roadside = 3 };
[[maybe_unused]] static const char* micName(int m) { return m == 0 ? "Outside" : m == 1 ? "Engine bay" : m == 2 ? "Cabin" : "Roadside"; }

class Studio {
public:
    std::atomic<int> mic{0};
    std::atomic<double> volume{0.8};
    std::atomic<bool> tunnel{false};
    std::atomic<double> pace{1.0};               // 1 = real time, 0.02 = fifty times slower
    double carX = -160, carSpeed = 0;            // roadside mic: the car's place along the road, metres
    static constexpr double ROAD = 220, OFFSET = 6;

    Studio() {
        const double len[4] = {0.0297, 0.0371, 0.0411, 0.0437};
        const double big[4] = {0.0713, 0.0897, 0.1031, 0.1237};
        for (int i = 0; i < 4; ++i) {
            fdn[i].init(len[i] * RATE); fl[i] = len[i] * RATE; fdLp[i].set(2600, RATE);
            tun[i].init(big[i] * RATE); tl[i] = big[i] * RATE; tuLp[i].set(3400, RATE);
        }
        ground[0].init(400); ground[1].init(400);
        for (int c = 0; c < 2; ++c) {
            dcOut[c].set(30, RATE); boom[c].bandpass(95, 0.9, RATE); wall[c].lowpass(620, 0.6, RATE); exLp[c].lowpass(1500, 0.6, RATE);
            air[c].init(1.0 * RATE); slap[c].init(0.05 * RATE);
        }
        inLp.lowpass(1500, 0.6, RATE); meLp.lowpass(1400, 0.6, RATE);
        // half-band low-pass that takes the 96 kHz simulation down to 48 kHz
        double sum = 0;
        for (int i = 0; i < TAPS; ++i) {
            double x = i - (TAPS - 1) / 2.0;
            double h = x == 0 ? 0.46 : std::sin(PI * 0.46 * x) / (PI * x);
            h *= 0.42 - 0.5 * std::cos(2 * PI * i / (TAPS - 1)) + 0.08 * std::cos(4 * PI * i / (TAPS - 1));
            fir[i] = h; sum += h;
        }
        for (double& h : fir) h /= sum;
    }

    void render(Engine& e, float* out, int frames, double fade0 = 1, double fade1 = 1) {
        const int m = mic.load();
        e.inCabin = m == static_cast<int>(Mic::Cabin);
        const double vol = volume.load(), speed = clampd(pace.load(), 0.004, 1.0);
        const bool slow = speed < 0.999, inTunnel = tunnel.load();
        for (int n = 0; n < frames; ++n) {
            double s[5];
            if (!slow) { record(e, s); for (int q = 0; q < 5; ++q) { t0[q] = t1[q]; t1[q] = s[q]; } tapeAt = 0; }
            else {                                                              // play the tape slower than it is recorded
                tapeAt += speed;
                while (tapeAt >= 1) { tapeAt -= 1; double x[5]; record(e, x); for (int q = 0; q < 5; ++q) { t0[q] = t1[q]; t1[q] = x[q]; } }
                for (int q = 0; q < 5; ++q) s[q] = (t0[q] + (t1[q] - t0[q]) * tapeAt) * 1.6;     // low notes sound quieter
            }
            double L, R, wet;
            if (m == 3) { roadside(s, L, R); wet = 0.06; }
            else if (m == 0) { L = s[0] + 0.55 * s[2] + 0.8 * s[3]; R = s[1] + 0.55 * s[2] + 0.8 * s[3]; L += 0.6 * s[4]; R += 0.6 * s[4]; wet = 0.16; }
            else if (m == 1) { double x = 1.5 * s[2] + 2.6 * s[3] + 0.3 * s[4]; L = 0.45 * exLp[0].run(s[0]) + x; R = 0.45 * exLp[1].run(s[1]) + x; wet = 0.10; }
            else {
                double x = 1.2 * inLp.run(s[2]) + 1.2 * meLp.run(s[3]) + 0.10 * s[2] + 0.8 * s[4];
                L = wall[0].run(s[0]) * 0.85 + 0.05 * s[0] + x; R = wall[1].run(s[1]) * 0.85 + 0.05 * s[1] + x;
                L += 0.9 * boom[0].run(L); R += 0.9 * boom[1].run(R); wet = 0.05;
            }
            // reflection off the ground, then a small diffuse space
            ground[0].write(L); ground[1].write(R);
            if (m == 0) { L += 0.30 * ground[0].read(173); R += 0.30 * ground[1].read(191); }
            double f[4], sum = 0;
            for (int i = 0; i < 4; ++i) { f[i] = fdLp[i].lp(fdn[i].read(fl[i])) * 0.80; sum += f[i]; }
            for (int i = 0; i < 4; ++i) fdn[i].write((i & 1 ? R : L) * 0.5 + f[i] - 0.5 * sum);
            // A road tunnel: hard walls a lane away, then a long, bright tail.
            wetT += 0.0002 * ((inTunnel ? 1.0 : 0.0) - wetT);
            double tL = 0, tR = 0;
            if (wetT > 0.001) {
                slap[0].write(L); slap[1].write(R);
                tL = 0.45 * slap[1].read(910) + 0.28 * slap[0].read(1493); tR = 0.45 * slap[0].read(1031) + 0.28 * slap[1].read(1657);
                double g[4], sg = 0;
                for (int i = 0; i < 4; ++i) { g[i] = tuLp[i].lp(tun[i].read(tl[i])) * 0.90; sg += g[i]; }
                for (int i = 0; i < 4; ++i) tun[i].write((i & 1 ? R + tL : L + tR) * 0.42 + g[i] - 0.5 * sg);
                tL += 0.62 * (g[0] + g[2] - g[3]); tR += 0.62 * (g[1] + g[3] - g[2]);
                if (m == 2) { tL = 0.35 * tL; tR = 0.35 * tR; }
            }
            L += wet * (f[0] + f[2] - f[3]) * 1.4 + wetT * tL; R += wet * (f[1] + f[3] - f[2]) * 1.4 + wetT * tR;
            L = dcOut[0].hp(L); R = dcOut[1].hp(R);

            // A recorder's level control: idle stays audible, full throttle does not clip.
            // The roadside mic keeps its distance: there the control is slow and gentle.
            const double pk = 0.5 * (L * L + R * R);
            env += (pk > env ? 0.0009 : (m == 3 ? 0.00002 : 0.00010)) * (pk - env);
            const double lvl = std::sqrt(env) + 1e-4;
            const double g = std::pow(lvl / 0.9, m == 3 ? -0.35 : -0.55) * 0.24;
            // Loud builds get louder, but less and less: past this point peaks would be flattened.
            const double o = lvl * g, held = o > 0.17 ? (0.17 + 0.25 * (o - 0.17)) / lvl : g;
            gain += 0.002 * (std::min(held, 1.6) - gain);
            const double fade = fade0 + (fade1 - fade0) * n / frames;
            L *= gain * vol * fade * 1.15; R *= gain * vol * fade * 1.15;
            out[2 * n]     = static_cast<float>(limit(L));
            out[2 * n + 1] = static_cast<float>(limit(R));
        }
        carSpeed = e.speed() * (slow ? speed : 1.0);
    }

    // For the picture: distance to the mic and what motion does to the pitch.
    double distance() const { return std::sqrt(carX * carX + OFFSET * OFFSET); }
    double doppler() const { const double v = carSpeed * carX / distance(); return 343 / (343 + v); }

private:
    static constexpr int TAPS = 47;
    double fir[TAPS]{}, hist[5][TAPS * 2]{};
    int pos = 0;
    double t0[5]{}, t1[5]{}, tapeAt = 0, wetT = 0;
    Delay fdn[4], ground[2], tun[4], slap[2], air[2];
    double fl[4]{}, tl[4]{};
    OnePole fdLp[4], tuLp[4], dcOut[2], far[2];
    Biquad boom[2], wall[2], exLp[2], inLp, meLp;
    double env = 0.0, gain = 0.3;

    // Two steps of the engine, filtered down to one sample of each microphone signal.
    void record(Engine& e, double* s) {
        for (int k = 0; k < 2; ++k) {
            double a, b, c, d; e.step(a, b, c, d);
            const double x[5] = {a, b, c, d, e.road};
            for (int q = 0; q < 5; ++q) hist[q][pos] = hist[q][pos + TAPS] = x[q];     // written twice, so a window never wraps
            if (++pos == TAPS) pos = 0;
        }
        for (int q = 0; q < 5; ++q) {
            const double* h = hist[q] + pos; double y = 0;
            for (int i = 0; i < TAPS; ++i) y += fir[i] * h[i];
            s[q] = y;
        }
    }

    // Standing by the road. The engine end arrives first, the tailpipes leave last, and the
    // travel time of the sound does the Doppler shift by itself.
    void roadside(const double* s, double& L, double& R) {
        carX += carSpeed / RATE;
        if (carX > ROAD) { carX = -ROAD; }
        air[0].write(s[0] * 0.7 + s[1] * 0.7);
        air[1].write(0.8 * s[2] + 0.9 * s[3] + 0.9 * s[4]);
        L = R = 0;
        for (int k = 0; k < 2; ++k) {
            const double x = carX + (k ? 1.9 : -1.9), d = std::sqrt(x * x + OFFSET * OFFSET);
            const double toward = -x / d;                                           // +1 driving straight at the mic
            const double aim = k ? 0.65 + 0.35 * toward : 0.62 - 0.38 * toward;      // pipes point backwards, the intake forwards
            const double t = d / 343 * RATE, bounce = std::sqrt(d * d + 2.9) / 343 * RATE;
            double y = air[k].read(std::max(1.0, t)) + 0.55 * air[k].read(std::max(1.0, bounce));
            if ((n8 & 15) == 0) far[k].a = lpCoef(clampd(22000 / (1 + d / 28), 1500, 15000), RATE);     // air eats the treble
            y = far[k].lp(y) * aim * 7.5 / (d + 1.5);
            const double pan = clampd(x / d, -1, 1) * 0.85;
            L += y * std::sqrt(0.5 * (1 - pan)) * 1.414; R += y * std::sqrt(0.5 * (1 + pan)) * 1.414;
        }
        ++n8;
        const double edge = clampd((ROAD - std::fabs(carX)) / 25, 0, 1);              // fades out before it comes round again
        L *= edge; R *= edge;
    }
    unsigned n8 = 0;

    static double limit(double x) {                                           // clean to 0.6, then rounds off
        const double a = std::fabs(x);
        if (a <= 0.6) return x;
        const double y = 0.6 + 0.38 * std::tanh((a - 0.6) / 0.38);
        return x < 0 ? -y : y;
    }
};
