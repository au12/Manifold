// When to draw the engine. The display starts a new picture 60, 90 or 120 times a second and says when, and the engine is moved on by that
// clock: timed any other way its steps are uneven, and what turns seems to shake. A picture that takes too long to draw is shown one start
// late. Now and then nobody sees that; often, it looks worse than fewer pictures that all come in time. So when many are late every second
// one is left out, as long as about 60 a second remain, and below that the picture itself has to be made lighter.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>

namespace draw {

class Rhythm {
public:
    // The display starts a new picture at this moment, in seconds. True if the engine should be drawn for it.
    bool beat(double at) {
        const double g = at - before; before = at;
        if (g > 0.5) { every = 1; patience = 8; }                                  // back from being away: a new start
        else if (g > 0.002) { gaps[slot++ % gaps.size()] = g; auto s = gaps; std::sort(s.begin(), s.end()); gap = s[s.size() / 2]; if (every > 1 && gap * every > LEAST) every = every - 1; }
        if (++turn % every) return false;
        asked = at; return true;
    }
    // Called where the engine is drawn: how long the last picture stood, in seconds. heavy: many are late, and none can be left out.
    double since(bool& heavy) {
        const double at = asked, dt = drawn > 0 ? std::max(0.0, at - drawn) : 1 / 60.0; drawn = at; heavy = false;
        if (dt > 0.5) { seen = late = good = 0; return dt; }
        if (dt > gap * (every + 0.5)) ++late;
        if (++seen < 90) return dt;
        if (late > 4) { good = 0; if (gap * (every + 1) < LEAST) every = every + 1; else heavy = true; }
        else if (every > 1 && ++good > patience) { good = 0; patience = patience * 2; every = 1; }        // it may have been something else: try again, less and less often
        seen = late = 0; return dt;
    }
    int leaves() const { return every; }                                           // draws one in so many

private:
    static constexpr double LEAST = 1 / 55.0;
    std::array<double, 5> gaps{1 / 60.0, 1 / 60.0, 1 / 60.0, 1 / 60.0, 1 / 60.0}; double before = 0, drawn = 0; unsigned slot = 0, turn = 0; int seen = 0, late = 0, good = 0;
    std::atomic<double> asked{0}, gap{1 / 60.0}; std::atomic<int> every{1}, patience{8};       // on Android the clock and the drawing have a thread each
};

}  // namespace draw
