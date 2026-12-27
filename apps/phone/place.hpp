// SPDX-License-Identifier: MIT
// Where on the screen the engine is, with room for its glow. Only this part is drawn, so an empty background costs
// nothing. The same as place() and room() in web/public/js/gl.js; the Android and the iPhone renderer both use it.
#pragma once
#include "model.hpp"

namespace draw {

class Place {
public:
    int x = 0, y = 0, w = 0, h = 0;                                                  // on the screen, from the bottom left
    int iw = 0, ih = 0, tw = 0, th = 0;                                              // the picture drawn for it, and the textures that hold the picture
    bool grown = false;                                                              // the textures have to be made again

    void forget() { *this = {}; }
    // How far some items reach on the screen, from -1 to 1 each way: left, bottom, right, top.
    using Reach = std::array<double, 4>;
    static Reach reach(const std::vector<Item>& items, const M4& vp, Reach r = {1e9, 1e9, -1e9, -1e9}) {
        for (const Item& it : items) {
            const auto& b = it.mesh->box; const M4& m = it.m; if (it.hide || b[0] > b[3]) continue;
            for (int c = 0; c < 8; ++c) {
                const double u = b[c & 1 ? 3 : 0], v = b[c & 2 ? 4 : 1], n = b[c & 4 ? 5 : 2]; const Seen p = project(vp, {m[0] * u + m[4] * v + m[8] * n + m[12], m[1] * u + m[5] * v + m[9] * n + m[13], m[2] * u + m[6] * v + m[10] * n + m[14]});
                if (p.w < 0.1) { r = {std::min(r[0], -1.0), std::min(r[1], -1.0), std::max(r[2], 1.0), std::max(r[3], 1.0)}; break; }        // behind the eye: take it all
                r = {std::min(r[0], p.x), std::min(r[1], p.y), std::max(r[2], p.x), std::max(r[3], p.y)};
            }
        }
        return r;
    }
    // q: how finely the engine is drawn, 1 for every pixel of the screen. False when there is nothing to draw.
    bool find(const Reach& r, int W, int H, double q) {
        if (W != sw || H != sh) { sw = W; sh = H; w = 0; tw = th = 0; }
        auto [x0, y0, x1, y1] = r; const double room = 72 / q; grown = false;
        // to pixels, and a little over the edge of the screen so that no outline runs along it
        x0 = std::max(-8.0, (x0 * 0.5 + 0.5) * W - room); x1 = std::min(W + 8.0, (x1 * 0.5 + 0.5) * W + room); y0 = std::max(-8.0, (y0 * 0.5 + 0.5) * H - room); y1 = std::min(H + 8.0, (y1 * 0.5 + 0.5) * H + room); if (!(x1 > x0 + 1 && y1 > y0 + 1)) return false;
        if (!w || x0 < x || y0 < y || x1 > x + w || y1 > y + h || static_cast<double>(w) * h > 1.5 * (x1 - x0 + 64) * (y1 - y0 + 64)) {     // kept until the engine leaves it or needs far less
            x = std::max(-8, static_cast<int>(std::floor(x0 - 24))); y = std::max(-8, static_cast<int>(std::floor(y0 - 24))); w = up8(std::min(W + 8.0, x1 + 24) - x); h = up8(std::min(H + 8.0, y1 + 24) - y);
        }
        iw = up8(w * q); ih = up8(h * q); if (iw > tw || ih > th) { grown = true; tw = std::max(tw, step(iw, W)); th = std::max(th, step(ih, H)); }
        return true;
    }
    // The camera, looking only at this place.
    M4 look(const M4& vp) const {
        const double kx = static_cast<double>(sw) / w, ky = static_cast<double>(sh) / h, tx = (sw - 2.0 * x) / w - 1, ty = (sh - 2.0 * y) / h - 1; M4 m = vp;
        for (int c = 0; c < 16; c += 4) { m[c] = static_cast<float>(vp[c] * kx + vp[c + 3] * tx); m[c + 1] = static_cast<float>(vp[c + 1] * ky + vp[c + 3] * ty); }
        return m;
    }
    // The pixels of its picture that lie within a reach, with a rim of m: left, bottom, width, height. An outline is worked out from the pixels round it, so a wider rim has to be drawn than is used.
    static constexpr int RIM = 2;
    std::array<int, 4> pixels(const Reach& r, int m) const {
        const auto at = [&](double v, int n, int by, bool up) { const double k = (clamp(v, -2, 2) * 0.5 + 0.5) * n; return static_cast<int>(clamp((up ? std::ceil(k) : std::floor(k)) + by, 0, n)); };
        const int l = at(r[0], iw, -m, false), b = at(r[1], ih, -m, false); return {l, b, std::max(0, at(r[2], iw, m, true) - l), std::max(0, at(r[3], ih, m, true) - b)};
    }
    // The camera of moment k of n. Each is drawn a part of a pixel further on, so what turns gets as many steps in its edges as there are moments.
    M4 nudge(const M4& vp, int k, int n) const {
        const double x = ((k + 0.5) / n - 0.5) * 2 / iw, y = (std::fmod(k * 0.618034 + 0.5 / n, 1.0) - 0.5) * 2 / ih; M4 m = vp;
        for (int c = 0; c < 16; c += 4) { m[c] = static_cast<float>(vp[c] + vp[c + 3] * x); m[c + 1] = static_cast<float>(vp[c + 1] + vp[c + 3] * y); }
        return m;
    }
private:
    int sw = 0, sh = 0;
    static int up8(double n) { return 8 * static_cast<int>(std::ceil(n / 8 - 1e-6)); }
    static int step(int n, int all) { const int part = up8(up8(all + 16) / 4.0); return (n + part - 1) / part * part; }                      // in quarters of the screen, since making textures takes time
};

}  // namespace draw
