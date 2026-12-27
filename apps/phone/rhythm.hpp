// When to draw the engine. The display starts a new picture 60, 90 or 120 times a second and says when, and the engine is moved on by that
// clock: timed any other way its steps are uneven, and what turns seems to shake. A picture that takes too long to draw is shown one start
// late. Now and then nobody sees that; often, it looks worse than fewer pictures that all come in time. So when many are late every second
// one is left out, as long as about 60 a second remain, and below that the picture itself has to be made lighter. Where each stands for more
// than a tenth of a second, that is done at once. About 60 are enough anyway while the engine only runs: it is blurred as it moves, and more
// would only empty the battery. While you turn it, it gets all of them.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>

namespace draw {

class Rhythm {
public:
    // The display starts a new picture at this moment, in seconds. True if the engine should be drawn for it. An iPhone's clock waits for the
    // drawing to end, so there the display also says how long it shows a picture. lively: the engine is being turned, or on its way to another place.
    bool beat(double at, double shows = 0, bool lively = true) {
        const double g = at - before; before = at;
        if (g - busy > 0.5) { every = 1; patience = 8; away = true; }              // back from being away: a new start
        else if (g > 0.002) { gaps[slot++ % gaps.size()] = shows > 0 ? shows : g; auto s = gaps; std::sort(s.begin(), s.end()); gap = s[s.size() / 2]; if (every > 1 && gap * every > LEAST) every = every - 1; }
        leave = std::max<int>(every, lively ? 1 : static_cast<int>(1 / 60.0 / gap + 0.1)); busy = 0; if (++turn % static_cast<unsigned>(leave)) return false;
        asked = at; return true;
    }
    // Called where the engine is drawn: how long the last picture stood, in seconds. heavy: many are late, and none can be left out.
    double since(bool& heavy) {
        const double at = asked, dt = drawn > 0 ? std::max(0.0, at - drawn) : 1 / 60.0; drawn = at; heavy = false;
        if (away.exchange(false)) { seen = late = good = crawls = 0; span = 0; return dt; }
        const bool slow = dt > gap * (leave + 0.5); late += slow; crawls = crawls < 0 ? crawls + 1 : slow && dt > 0.1 ? crawls + 1 : 0;
        if (crawls == 3) { heavy = true; crawls = -3; seen = late = good = 0; span = 0; return dt; }        // the next three may have been on their way already
        span += dt; if (++seen < 90 && span < 1.5) return dt;
        if (late > 4) { good = 0; if (gap * (leave + 1) < LEAST) every = leave + 1; else heavy = true; }
        else if (every > 1 && ++good > patience) { good = 0; patience = patience * 2; every = 1; }        // it may have been something else: try again, less and less often
        seen = late = 0; span = 0; return dt;
    }
    // On an iPhone: how long the drawing held the clock up this time.
    void held(double s) { busy = s; }
    int leaves() const { return leave; }                                           // draws one in so many

private:
    static constexpr double LEAST = 1 / 55.0;
    std::array<double, 5> gaps{1 / 60.0, 1 / 60.0, 1 / 60.0, 1 / 60.0, 1 / 60.0}; double before = 0, busy = 0, drawn = 0, span = 0; unsigned slot = 0, turn = 0; int seen = 0, late = 0, good = 0, crawls = 0;
    std::atomic<double> asked{0}, gap{1 / 60.0}; std::atomic<int> every{1}, leave{1}, patience{8}; std::atomic<bool> away{false};       // on Android the clock and the drawing have a thread each
};

}  // namespace draw
