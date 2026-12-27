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
    double carX = -160, carSpeed = 0;            // roadside mic: the car's place along the road, meters
    static constexpr double HELD = 2e-5;         // slow motion goes down to 0.001. This is for the pages of the walk that are held still: at 1,500 rpm the crank needs five seconds for a degree
    static constexpr double ROAD = 220, OFFSET = 6;

    Studio() {
        const double len[4] = {0.0317, 0.0389, 0.0467, 0.0593};
        const double big[4] = {0.0713, 0.0897, 0.1031, 0.1237};
        for (int i = 0; i < 4; ++i) {
            fdn[i].init(len[i] * RATE); fl[i] = len[i] * RATE; fdLp[i].set(2600, RATE);
            tun[i].init(big[i] * RATE); tl[i] = big[i] * RATE; tuLp[i].set(3400, RATE);
        }
        ground[0].init(400); ground[1].init(400); front.init(0.02 * RATE);
        for (int c = 0; c < 2; ++c) {
            tip[c].init(256); yard[c].init(0.09 * RATE); yardLp[c].set(3200, RATE); ear[c].set(170, RATE); ahead[c].init(LOOK);
            blur[c][0].init(c ? 163 : 149); blur[c][1].init(c ? 421 : 389);
            dcOut[c].set(42, RATE); boom[c].bandpass(95, 0.9, RATE); wall[c].lowpass(620, 0.6, RATE); exLp[c].lowpass(1500, 0.6, RATE);
            air[c].init(1.0 * RATE); slap[c].init(0.05 * RATE);
        }
        inLp.lowpass(1500, 0.6, RATE); meLp.lowpass(1400, 0.6, RATE);
        for (double& t : turns) t = 1;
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
        const int want = mic.load();
        if (heard < 0) heard = want;
        const double loud = volume.load(), speed = clampd(pace.load(), HELD, 1.0);
        const bool slow = speed < 0.999, inTunnel = tunnel.load();
        for (int n = 0; n < frames; ++n) {
            // Another microphone is a cut in a film: the old one fades out, then the new one comes in.
            if (want == heard) cut = std::min(1.0, cut + 1 / 480.0); else if ((cut -= 1 / 240.0) <= 0) listen(want);
            const int m = heard; e.inCabin = m == static_cast<int>(Mic::Cabin); e.inBay = m == static_cast<int>(Mic::EngineBay);
            double s[6];
            if (!slow) { record(e, s); for (int q = 0; q < 6; ++q) { t0[q] = t1[q]; t1[q] = s[q]; } tapeAt = 0; }
            else {                                                              // play the tape slower than it is recorded
                tapeAt += speed;
                while (tapeAt >= 1) { tapeAt -= 1; double x[6]; record(e, x); for (int q = 0; q < 6; ++q) { t0[q] = t1[q]; t1[q] = x[q]; } }
                for (int q = 0; q < 6; ++q) s[q] = t0[q] + (t1[q] - t0[q]) * tapeAt;
            }
            deep += 0.001 * ((slow ? 1.6 : 1.0) - deep);                        // low notes sound quieter
            for (double& x : s) x *= deep;
            double L, R, wet, near = 0;
            const double xL = 0.94 * s[0] + 0.35 * s[1], xR = 0.94 * s[1] + 0.35 * s[0];
            // Sound is always on its way to where each microphone stands, so a new one hears it from the first moment.
            tip[0].write(s[0]); tip[1].write(s[1]); const double block = e.beside() * s[3];
            front.write((e.spec.rearEngine ? 0.55 : 0.32) * s[2] + 0.62 * block);
            air[0].write((xL + xR) * 0.7); air[1].write(0.8 * s[2] + 0.5 * block + 0.9 * s[4] + 0.8 * s[5]);       // the hood keeps half of the valves and chain in
            if (m == 3) { roadside(L, R); wet = 0.06; }
            else if (m == 0) {
                // Three meters behind the car, a step to the right. The pipes on each side reach each ear at their own
                // moment, so the two banks never quite melt together. The engine is a car's length further away.
                if (e.twoTips()) { L = 0.56 * tip[0].read(60) + 0.83 * tip[1].read(1); R = 0.56 * tip[0].read(75) + 0.83 * tip[1].read(1); }
                else L = R = 0.707 * (s[0] + s[1]);
                const double x = (e.spec.rearEngine ? front.read(60) : front.read(520)) + 0.6 * s[4] + s[5];
                L += x; R += x; wet = 0.16; near = 1;
            }
            else if (m == 1) { double x = 1.5 * s[2] + 1.6 * s[3] + 0.3 * s[4] + 1.2 * s[5]; L = 0.45 * exLp[0].run(xL) + x; R = 0.45 * exLp[1].run(xR) + x; wet = 0.10; }
            else {
                double x = 1.2 * inLp.run(s[2]) + 1.2 * meLp.run(s[3]) + 0.10 * s[2] + 0.8 * s[4] + 0.45 * s[5];
                L = wall[0].run(xL) * 0.85 + 0.05 * xL + x; R = wall[1].run(xR) * 0.85 + 0.05 * xR + x;
                L += 0.6 * boom[0].run(L); R += 0.6 * boom[1].run(R); wet = 0.05;
            }
            // Echoes: off the ground, then off whatever stands around, then so many that they blur into one.
            if (near) {
                ground[0].write(L); ground[1].write(R);
                yard[0].write(yardLp[0].lp(L)); yard[1].write(yardLp[1].lp(R));
                const double gL = 0.30 * ground[0].read(49), gR = 0.30 * ground[1].read(61);
                L += gL + 0.15 * yard[1].read(911) + 0.12 * yard[0].read(1433) + 0.10 * yard[1].read(2039) + 0.08 * yard[0].read(3067) + 0.06 * yard[1].read(3919);
                R += gR + 0.14 * yard[0].read(1087) + 0.13 * yard[1].read(1693) + 0.09 * yard[0].read(2411) + 0.08 * yard[1].read(2789) + 0.06 * yard[0].read(4177);
            }
            const double bL = blur[0][1].run(blur[0][0].run(L)), bR = blur[1][1].run(blur[1][0].run(R));
            double f[4], sum = 0;
            for (int i = 0; i < 4; ++i) { f[i] = fdLp[i].lp(fdn[i].read(fl[i])) * 0.76; sum += f[i]; }
            for (int i = 0; i < 4; ++i) fdn[i].write((i & 1 ? bR : bL) * 0.5 + f[i] - 0.5 * sum);
            // A road tunnel: hard walls a lane away, then a long, bright tail.
            wetT += 0.0002 * ((inTunnel ? 1.0 : 0.0) - wetT);
            double tL = 0, tR = 0;
            if (wetT <= 0.001) wasWet = false;
            else {
                if (!wasWet) { wasWet = true; for (Delay* d : {&tun[0], &tun[1], &tun[2], &tun[3], &slap[0], &slap[1]}) d->clear(); }
                slap[0].write(bL); slap[1].write(bR);
                tL = 0.45 * slap[1].read(910) + 0.28 * slap[0].read(1493); tR = 0.45 * slap[0].read(1031) + 0.28 * slap[1].read(1657);
                double g[4], sg = 0;
                for (int i = 0; i < 4; ++i) { g[i] = tuLp[i].lp(tun[i].read(tl[i])) * 0.90; sg += g[i]; }
                for (int i = 0; i < 4; ++i) tun[i].write((i & 1 ? bR + tL : bL + tR) * 0.42 + g[i] - 0.5 * sg);
                tL += 0.62 * (g[0] + g[2] - g[3]); tR += 0.62 * (g[1] + g[3] - g[2]);
                if (m == 2) { tL = 0.35 * tL; tR = 0.35 * tR; }
            }
            L += wet * (f[0] + f[2] - f[3]) * 1.4 + wetT * tL; R += wet * (f[1] + f[3] - f[2]) * 1.4 + wetT * tR;
            L = dcOut[0].hp(L); R = dcOut[1].hp(R);

            // A recorder's level control: it halves the steps, in decibels, so idle stays audible and full throttle still hits
            // hard. It listens as an ear does, less to the bass, and it is too slow to follow single pulses, which would make
            // them pump. The roadside mic keeps its distance: there the control is slower and gentler still.
            const double hL = ear[0].hp(L), hR = ear[1].hp(R), pk = 0.5 * (hL * hL + hR * hR) + 0.06 * (L * L + R * R) + std::min(e.unheard * deep * deep * speed, 4 * (0.5 * (hL * hL + hR * hR) + 1e-9));
            env += (pk > env ? 0.00035 : (m == 3 ? 0.00002 : 0.00005)) * (pk - env);
            const double lvl = std::sqrt(env) + 1e-4;
            // 1 is a factory car near its redline. Loud builds get louder than that, but less and less, or peaks would be flattened.
            // In the walk one page follows the other, from an idle behind the car to full boost under the hood. There it evens out more, but only in
            // real time: slow motion has no room for more, its pulses are as high as the speakers take. A lone supercharger has: slowed down it is all low notes, so it is brought closer.
            // The engine comes a little closer too, because small speakers have only the edges of slow pulses to play. And how loud a lone supercharger would be next to its engine counts only so far, or a Detroit's could not be heard at all.
            const double even = e.watched ? 0.32 * speed : 0, close = e.watched && m == 1 ? 0.75 : 1;
            lone += 0.0005 * ((e.alone ? clampd(std::pow(speed, -0.4), 1, 3) : e.watched ? clampd(std::pow(speed, -0.25), 1, 2.5) : 1) - lone);
            const double g = 0.195 * close * std::pow(lvl, lvl > 1 ? -0.8 : m == 3 ? -0.35 : -0.45 - even);
            gain += 0.0015 * (std::min(g, e.spec.flap ? 0.19 : e.watched ? 4.0 : 1.6) - gain);                // it does not turn up for the pauses of the fart engine, or a small one would be as loud as a big one
            const double fade = fade0 + (fade1 - fade0) * n / frames;
            vol += 0.004 * (loud - vol);
            const double through = gain * lone * vol * 1.15 * cut * cut * (3 - 2 * cut);
            L *= through; R *= through;
            // It hears a peak coming and has turned down by the time it arrives, so nothing is ever cut off.
            const double top = std::max(std::fabs(L), std::fabs(R));
            if (top >= crest) { crest = top; hold = LOOK; } else if (hold > 0) --hold; else crest += 0.0004 * (top - crest);
            const double turn = crest > 0.9 ? 0.9 / crest : 1;
            duck += (turn - turns[at]) / LOOK; turns[at] = turn; if (++at == LOOK) at = 0;
            ahead[0].write(L); ahead[1].write(R);
            out[2 * n]     = static_cast<float>(clampd(ahead[0].read(LOOK) * duck * fade, -0.99, 0.99));
            out[2 * n + 1] = static_cast<float>(clampd(ahead[1].read(LOOK) * duck * fade, -0.99, 0.99));
        }
        carSpeed = e.speed() * (slow ? speed : 1.0);
    }

    // For the picture: distance to the mic and what motion does to the pitch.
    double distance() const { return std::sqrt(carX * carX + OFFSET * OFFSET); }
    double doppler() const { const double v = carSpeed * carX / distance(); return 343 / (343 + v); }

private:
    static constexpr int TAPS = 47;
    double fir[TAPS]{}, hist[TAPS * 2][6]{};          // the six signals side by side, so a processor can work on several at once
    int pos = 0;
    double t0[6]{}, t1[6]{}, tapeAt = 0, wetT = 0;
    Delay fdn[4], ground[2], tun[4], slap[2], air[2], tip[2], front, yard[2], ahead[2];
    double fl[4]{}, tl[4]{};
    OnePole fdLp[4], tuLp[4], dcOut[2], far[2], yardLp[2], ear[2];
    // Turns one click into a short patter and leaves the tone alone.
    struct Blur {
        Delay d; double len = 1;
        void init(int n) { d.init(n); len = n; }
        double run(double x) { const double z = d.read(len), y = z - 0.62 * x; d.write(x + 0.62 * y); return y; }
    } blur[2][2];
    static constexpr int LOOK = 120;             // samples the peak control looks ahead: 2.5 ms
    double turns[LOOK], crest = 0, duck = 1; int at = 0, hold = 0;
    Biquad boom[2], wall[2], exLp[2], inLp, meLp;
    double env = 0.0, gain = 0.3, vol = 0.8, deep = 1, lone = 1;
    int heard = -1; double cut = 1; bool wasWet = false;
    void listen(int to) {
        heard = to; cut = 0;
        if (to == 0) for (Delay* d : {&ground[0], &ground[1], &yard[0], &yard[1]}) d->clear();         // no echoes of last time
    }

    // Two steps of the engine, filtered down to one sample of each microphone signal.
    void record(Engine& e, double* s) {
        for (int k = 0; k < 2; ++k) {
            double a, b, c, d; e.step(a, b, c, d);
            const double x[6] = {a, b, c, d, e.road, e.puff};
            for (int q = 0; q < 6; ++q) hist[pos][q] = hist[pos + TAPS][q] = x[q];     // written twice, so a window never wraps
            if (++pos == TAPS) pos = 0;
        }
        double y[6]{};
        for (int i = 0; i < TAPS; ++i) { const double f = fir[i], *h = hist[pos + i]; for (int q = 0; q < 6; ++q) y[q] += f * h[q]; }
        for (int q = 0; q < 6; ++q) s[q] = y[q];
    }

    // Standing by the road. The engine end arrives first, the tailpipes leave last, and the
    // travel time of the sound does the Doppler shift by itself.
    void roadside(double& L, double& R) {
        carX += carSpeed / RATE;
        if (carX > ROAD) { carX = -ROAD; }
        L = R = 0;
        for (int k = 0; k < 2; ++k) {
            const double x = carX + (k ? 1.9 : -1.9), d = std::sqrt(x * x + OFFSET * OFFSET);
            const double toward = -x / d;                                           // +1 driving straight at the mic
            const double aim = k ? 0.65 + 0.35 * toward : 0.74 - 0.26 * toward;      // pipes point backward, the intake forward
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
};
