// When to draw, after apps/phone/rhythm.hpp. The display starts a new picture 60, 120 or more times a second. One that takes too long to draw
// is shown a start late. Now and then nobody sees that; often, it looks worse than fewer pictures that all come in time. So when many are late
// every second one is left out, as long as about 60 a second remain, and below that the picture itself has to be made lighter. About 60 are enough
// anyway while the engine only runs: it is blurred as it moves, and more would only empty a battery. While you turn it, it gets all of them.
const LEAST = 1 / 55, SLOW = 1 / 44;

export class Rhythm {
  constructor() { this.every = 1; this.patience = 8; this.gaps = [1 / 60, 1 / 60, 1 / 60, 1 / 60, 1 / 60]; this.gap = 1 / 60; this.before = this.drawn = 0; this.slot = this.turn = this.seen = this.late = this.good = this.span = 0; this.heavy = false; }
  // The browser starts a new picture at this moment, in seconds. Gives how long the last one stood, or 0 if this one is left out.
  // lively: the engine is being turned, or on its way to another place. heavy is then true when many are late and none can be left out.
  // A phone's clock ticks on by itself. A browser waits for the drawing: so fewer than 44 a second is late too, and three seconds of that are enough to tell.
  beat(at, lively = true) {
    const g = at - this.before; this.before = at; this.heavy = false;
    if (g > 0.5) { this.every = 1; this.patience = 8; }                                       // back from another tab: a new start
    else if (g > 0.002) { this.gaps[this.slot++ % 5] = g; this.gap = [...this.gaps].sort((a, b) => a - b)[2]; if (this.every > 1 && this.gap * this.every > LEAST) this.every--; }
    const every = Math.max(this.every, lively ? 1 : Math.floor(1 / 60 / this.gap + 0.1)); if (++this.turn % every) return 0;
    const dt = this.drawn ? at - this.drawn : 1 / 60; this.drawn = at; if (dt > 0.5) { this.seen = this.late = this.good = this.span = 0; return dt; }
    if (dt > Math.min(SLOW, this.gap * (every + 0.5))) this.late++;
    this.span += dt; if (++this.seen < 90 && this.span < 3) return dt;
    if (this.late > 4) { this.good = 0; if (this.gap * (every + 1) < LEAST) this.every = every + 1; else this.heavy = true; }
    else if (this.every > 1 && ++this.good > this.patience) { this.good = 0; this.patience *= 2; this.every = 1; }       // it may have been something else: try again, less and less often
    this.seen = this.late = this.span = 0; return dt;
  }
}
