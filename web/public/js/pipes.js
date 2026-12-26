// The exhaust: where the pipes run on each kind of engine, the turbo, and the sections the simulation works with laid end to end.
// A pipe leaves its port, clears the engine and its flywheel, and never crosses another; tests/clearance.test.mjs checks them all.
import { Geo, Way } from './gl.js';
import { fitCushion, moveCushion } from './cushion.js';
import { add, sub, mul, mad, dot, cross, norm, len, mix, mix3, clamp, frame, heatInto } from './math.js';

export const STEEL = [0.46, 0.49, 0.50], ALLOY = [0.62, 0.64, 0.63], DARK = [0.20, 0.22, 0.235], IRON = [0.30, 0.31, 0.32], BRASS = [0.66, 0.56, 0.38], COLD = [0.30, 0.37, 0.41], TITAN = [0.50, 0.49, 0.53], RUST = [0.40, 0.33, 0.29];
export const PART = { Pipe: 0, Collector: 1, Turbo: 2, Cat: 3, Resonator: 4, Muffler: 5, Tip: 6, Chamber: 7 };
export const X = [1, 0, 0], Y = [0, 1, 0], Z = [0, 0, 1];
// One unit cylinder along +y, used for everything round and straight.
export const rod = (g, a, b, r, seg = 16) => { const d = sub(b, a), l = len(d), y = norm(d), x = norm(cross(Math.abs(y[1]) > 0.9 ? X : Y, y)), z = cross(x, y); return g.put(new Geo().lathe([[0, 0], [1, 0], [1, 0], [1, 1], [1, 1], [0, 1]], seg), frame(a, mul(x, r), mul(y, l), mul(z, r))); };
export const across = (d) => norm(cross(Math.abs(d[1]) > 0.9 ? X : Y, d)), facing = (p, d, x = across(d)) => frame(p, x, d, cross(x, d));     // something across d, and a place whose y looks along d

export function fitPipes(m, sections, parts) { new Pipes(m, sections, parts).fit(); }

class Pipes {
  constructor(m, sections, parts) {
    const { B, spec: s } = m; Object.assign(this, { m, sections, parts, B, A: m.A, S: m.S }); this.metal = [ALLOY, TITAN, RUST][parts.metal] || ALLOY;
    this.r = B * (parts.manifold ? 0.150 : 0.140); this.gap = this.r * 2.12; this.bend = B * 0.32; this.clear = (m.cr || 0) * 1.15 + B * 0.07;       // clear: past the crankcase and the flywheel
    this.kind = m.crossAt >= 0 ? (parts.mid === 2 ? 1 : parts.mid === 3 ? 2 : m.spec.exhaust.cross) : 0;                             // 1 an X between the two sides, 2 an H
    const main = sections.find((q) => q.part === PART.Pipe || q.part === PART.Collector) || sections[0], lanes = this.lanes = m.across && !m.vee && new Set(m.port.map((q) => q.c.bank)).size > 2, fat = Math.max(...sections.map((q) => (q.part === PART.Chamber || lanes ? q.dia : 0)));      // lanes: a motorcycle with a pipe for each cylinder
    const unit = fat ? B * 0.56 / fat : B * clamp(0.30 * main.dia / s.bore, 0.16, 0.33) / main.dia; this.rad = (q) => clamp(q.dia * unit, B * 0.07, B * 0.72); this.main = this.rad(main); this.fly = [0, 0, 0]; this.trail = [0, -0.05, 0.30];          // how the pipes at the engine, and those behind it, move in the exploded view
  }
  put(name, g, o) { const { m } = this, it = m.add(name, m.mesh(g), frame([0, 0, 0], X, Y, Z), o); m.exhaustItems.push(it); if (o.layer !== 'glow') for (let k = 1; k < g.p.length; k += 3) if (g.p[k] < m.low) m.low = g.p[k]; return it; }

  fit() {
    const { m } = this, s = m.spec, banks = [...new Set(m.port.map((q) => q.c.bank))].sort(), many = banks.length > 1, turbo = this.sections[0].part === PART.Turbo;
    if (this.lanes) return this.sideBySide(); if (banks.length > 2) return this.stubs();
    if (m.radial) return this.ring();
    if (m.across) return m.place.length > 1 && !m.vee ? this.under() : m.vee ? this.astride() : this.single();
    if (m.flat && !many) return turbo ? this.boxerTurbo() : this.crosswise();
    if (m.vee && !many) return this.centre();
    banks.forEach((bank, no) => {
      const list = m.port.filter((q) => q.c.bank === bank).sort((a, b) => a.c.x - b.c.x), c = list[0].c, u = c.hu, ex = c.hx, side = many ? c.sign : 1;
      const mean = list.reduce((t, q) => t + (s.cyl[q.c.i].header || 0.4), 0) / list.length, log = !this.parts.manifold && mean < s.bore * 4 && list.length > 1;
      const b = { no, list, u, ex, side, log, two: banks.length > 1, up: dot(list[0].p, u), out: dot(list[0].p, ex), wall: s.kind === 'rotary' || m.tight || s.train === 2 ? m.face : this.B * 0.571, first: c.x, last: list.at(-1).c.x };
      this.fly = mul(ex, 0.42); if (turbo && s.turbos > 3) this.blownTwice(b); else if (turbo) this.blown(b); else if (log) this.cast(b); else this.fan(b);
    });
    this.join(banks.length);
  }
  // In a bank's own terms: x along the crank, up its bores, out of its exhaust side.
  at(b, x, up, out) { return add(mul(this.A, x), add(mul(b.u, up), mul(b.ex, out))); }

  header(q, corners, o = {}) {
    const { m } = this, { c } = q, d = q.d, r = o.r || this.r; this.flange(q.p, d, c, r);
    const it = this.put('header', new Geo().pipe(corners, r, o.bend || this.bend, 14), { color: this.metal, rough: this.parts.manifold ? 0.25 : 0.55, wave: m.pulse[c.i], hot: [0, 0], out: this.fly, header: c.i, cyl: c.i, bank: c.bank }); return it;
  }
  flange(p, d, c, r) { const { B } = this, w = r + B * 0.055, t = B * 0.055; this.put('flange', new Geo().put(new Geo().lathe([[r, 0], [w, 0], [w, 0], [w, t], [w, t], [r, t]], 18), facing(p, d)), { color: STEEL, out: mul(this.fly, 0.86), cyl: c.i, bank: c.bank }); }
  // Where n pipes lie together: near ones in rows, the rest on top of them. Row 0 is the lowest.
  rows(n) { const m = n > 3 ? Math.ceil(n / 2) : n === 3 ? 2 : n; return Array.from({ length: n }, (_, k) => (k < m ? [k, 0, m] : [k - m, 1, n - m])); }

  // Pipes fanning down and back into one: the front ones next to the engine and lowest, so none has to cross another.
  // Two layers a pipe's width apart, and in each the pipes turn into the bundle one after the other, the steepest last.
  fan(b) {
    const { B, m, parts } = this, { list, u, ex, side, up, out } = b, n = list.length, rows = this.rows(n), deep = rows.some((q) => q[1]), g = this.gap, far = parts.manifold === 2, equal = parts.manifold === 1, rotary = m.spec.kind === 'rotary';
    const half = (deep ? g / 2 : 0) + this.r, z = m.flat ? B * 1.30 : rotary ? b.wall + B * 0.40 : this.clear + half + B * 0.03, y = m.flat ? -Math.max(m.under, B * 0.86) - B * 0.02 - half : rotary ? up - B * 1.3 : -B * (far ? 1.0 : 0.72);
    const C = add(mul(Y, y), mul(Z, z * side)), cu = dot(C, u), co = dot(C, ex), o1 = Math.max(out + B * (far ? 0.42 : 0.34), b.wall + this.r + B * 0.1), t = [cu - up, co - o1], drop = Math.hypot(t[0], t[1]), down = [t[0] / drop, t[1] / drop], off = [down[1], -down[0]];
    const spot = rows.map(([row, lay, of]) => { const q = ((of - 1) / 2 - row) * g, e = deep ? (lay - 0.5) * g : 0; return [cu + down[0] * q + off[0] * e, co + down[1] * q + off[1] * e]; }), wide = g / Math.max(0.4, Math.abs(down[0]));
    // where each pipe turns: far enough behind the one below it for both to bend side by side
    const xa = []; rows.forEach(([row, lay], k) => { const at = b.last + B * (n === 1 ? 0.4 : 0.52) + (far ? B * 1.25 : equal ? B * 0.15 : 0); if (!row) { xa[k] = at; return; } const fall = Math.hypot(spot[k][0] - up, spot[k][1] - o1 - lay * wide), run = xa[k - 1] - list[k].c.x; xa[k] = xa[k - 1] + g * Math.tan(Math.atan2(fall, run) / 2); });
    const xc = Math.max(...xa) + B * 0.36, ends = [];
    const comb = m.flat && n > 4, way = (k, more) => { const { c } = list[k], [eu, eo] = spot[k], o = o1 + rows[k][1] * wide + more, x = dot(list[k].p, this.A); return [list[k].p, this.at(b, x, up, o), this.at(b, comb ? Math.min(xa[k], x + (up - eu) * 0.9) : xa[k], eu, eo), this.at(b, xc + B * 0.03, eu, eo)]; };      // comb: too little room to fall slowly past many ports, so each goes to its own lane at once
    const long = (w) => w.reduce((s, p, k) => (k ? s + len(sub(p, w[k - 1])) : 0), 0), want = equal ? long(way(0, 0)) + B * 0.25 : 0; let more = 0;
    list.forEach((q, k) => {
      if (equal) { let lo = more, hi = B * 1.7; for (let j = 0; j < 24; j++) { const mid = (lo + hi) / 2; if (long(way(k, mid)) < want) lo = mid; else hi = mid; } more = lo; }
      const w = way(k, more); this.header(q, w); ends.push(mad(w[3], X, -B * 0.03));
    });
    this.lay(b.no, side, [this.at(b, xc, cu, co)], 0, ends);
  }
  // A short cast manifold: every port opens into one log, which leads back and down.
  cast(b) {
    const { B, m } = this, { side, up } = b, r = B * 0.19, e = Math.max(b.out + B * 0.42, b.wall + r + B * 0.08), h = up - B * (m.spec.train === 2 ? 0.40 : 0.10), y = -B * 0.60, z = (this.clear + this.main) * side, x = b.last + B * 0.42; this.log(b, e, h, r, x);
    this.lay(b.no, side, [this.at(b, x, h, e), this.at(b, b.last + B * 0.80, h, e), [Math.max(m.xEnd + B * 0.75, b.last + B * 1.7), y, z]]);
  }
  log(b, e, h, r, to, neck = null) {
    const { B } = this, w = new Way([this.at(b, b.first - B * 0.18, h, e), this.at(b, to, h, e)], B), l = w.length, c = r * 0.5 / l, g = new Geo().along(w, 0, l, neck ? [[0, 0], [r * 0.7, 0], [r, c], [r, 1 - c], [r * 0.7, 1], [0, 1]] : [[0, 0], [r * 0.7, 0], [r, c], [r, 1]], 18);
    if (neck) g.pipe([this.at(b, neck[0], h, e), neck[1]], B * 0.18, B * 0.2, 14);
    for (const q of b.list) { const x = dot(q.p, this.A), dir = neck ? Math.sign(neck[0] - x) || 1 : 1, near = neck && Math.abs(neck[0] - x) < B * 0.1; this.header(q, near ? [q.p, this.at(b, x, b.up, e)] : [q.p, this.at(b, x, b.up, e - B * 0.06), this.at(b, x + dir * B * 0.36, h, e)], { bend: B * 0.24 }); }
    const it = this.put('log', g, { color: mix3(this.metal, RUST, 0.55), rough: 0.7, wave: new Float32Array(8), hot: [0, 0], out: mul(b.ex, 0.42), bank: b.no }); it.log = b.list.map((q) => q.c.i);
  }
  // A turbo hangs beside the block under the ports. Pipes come from the front and the back and drop into it, nearest ones innermost.
  blown(b, lay = true) {
    const { B, m, parts } = this, { list, side, up, out } = b, rotary = m.spec.kind === 'rotary', top = up, xt = (b.first + b.last) / 2, eT = b.wall + B * 0.73, hT = top - B * (rotary ? 0.95 : 1.15), centre = this.at(b, xt, hT, eT), t = this.turbo(b, centre, b.u, b.ex, m.vee || rotary ? b.u : mul(b.u, -1));
    if (b.log) { const e = Math.max(out + B * 0.42, b.wall + B * 0.30); this.log(b, e, top - B * 0.10, B * 0.19, b.last + B * 0.18, [xt, t.inlet]); }
    else {
      const g = this.gap, e0 = Math.max(out + B * 0.34, b.wall + this.r + B * 0.1), hm = Math.min(top - B * 0.40, hT + B * 0.75), ends = [], mid = list.find((q) => Math.abs(q.c.x - xt) < B * 0.3), groups = [list.filter((q) => q !== mid && q.c.x <= xt).reverse(), list.filter((q) => q !== mid && q.c.x > xt)];
      const way = (q, dir, lay, rise) => { const x = q.c.x, xi = xt + dir * g / 2, e = e0 + lay * g; return [q.p, this.at(b, x, top, e), ...(!dir ? [] : rise > B * 0.05 ? [this.at(b, x, top + rise, e), this.at(b, xi, top + rise, e)] : [this.at(b, xi, top, e)]), this.at(b, xi, hm - B * 0.03, e)]; };
      const long = (w) => w.reduce((s, p, k) => (k ? s + len(sub(p, w[k - 1])) : 0), 0), first = mid ? 1 : 0, all = [...(mid ? [[mid, 0, 0]] : []), ...groups.flatMap((l, i) => l.map((q, k) => [q, i ? 1 : -1, k + first]))], want = parts.manifold === 1 ? Math.max(...all.map(([q, dir, k]) => long(way(q, dir, k, 0)))) + B * 0.4 : 0;
      for (const [q, dir, k] of all) { const rise = want ? clamp((want - long(way(q, dir, k, 0))) / 2, 0, B * 1.15) : 0, v = way(q, dir, k, rise); this.header(q, v, { bend: B * 0.24 }); ends.push(mad(v.at(-1), b.u, B * 0.03)); }
      const w = new Way([this.at(b, xt, hm, e0 + (Math.max(groups[0].length, groups[1].length) + first - 1) * g / 2), t.inlet], B); this.put('merge', new Geo().merge(w, 0, w.length, ends, this.r, B * 0.19), { color: this.metal, rough: 0.4, hot: [0, 0], out: mul(b.ex, 0.40), bank: b.no, header: list[0].c.i, wave: null });
    }
    if (!lay) return t.outlet; const p = t.outlet, r = this.main, y = rotary ? p[1] : -B * 0.50, z = Math.max(Math.abs(p[2]) * (m.vee ? 0.72 : 1), this.clear + r) * side, x = Math.max(m.xEnd + B * 0.55, p[0] + B * 0.4 + Math.abs(p[1] - y) * 0.85);
    this.lay(b.no, side, [p, mad(p, X, B * 0.32), [x, y, z]], 1);
  }

  // Half of a W's bank on each of two turbos. The front one's pipe dives under the rear one and joins its pipe behind it.
  blownTwice(b) {
    const { B, m } = this, n = b.list.length / 2, [front, rear] = [b.list.slice(0, n), b.list.slice(n)].map((list, k) => this.blown({ ...b, list, first: list[0].c.x, last: list.at(-1).c.x, inner: k > 0 }, false)), r = this.main, y = -B * 1.05, z = Math.max(Math.abs(rear[2]) * 0.72, this.clear + r) * b.side, x = Math.max(m.xEnd + B * 0.55, rear[0] + B * 0.4 + Math.abs(rear[1] - y) * 0.85);
    this.lay(b.no, b.side, [rear, mad(rear, X, B * 0.32), [x, y, z]], 1);
    this.put('join', new Geo().pipe([front, mad(front, X, B * 0.34), [front[0] + B * 1.2, y, z], [x - B * 0.1, y, z]], r * 0.92, B * 0.40, 18), { color: this.metal, hot: [0, 0], out: add(mul(b.ex, 0.42), [0, -0.3, 0]), rough: 0.4, bank: b.no });
  }
  // The turbine behind, the compressor in front, on one shaft along the crank. up: where the gas comes in from; out: away from the engine.
  // blow: which way the compressor blows, away: the side it does so on.
  turbo(b, c, up, out, blow = up, away = out) {
    const { B, m } = this, k = (v) => v * B, ring = k(0.40), pts = [mad(mad(c, out, -ring), up, k(0.33))], hotO = { bank: b.no, out: b.fly || mul(out, 0.42) }, along = frame(c, Y, X, Z), g = new Geo();
    for (let j = 0; j <= 25; j++) { const a = j * 12 * Math.PI / 180; pts.push(add(c, add(mul(out, -Math.cos(a) * ring), mul(up, -Math.sin(a) * ring)))); }
    g.tube(pts, (t) => k(mix(0.19, 0.075, t)), 14, 52).put(new Geo().lathe([[0, -0.22], [0.30, -0.22], [0.37, -0.13], [0.37, 0.12], [0.27, 0.22], [0.26, 0.30], [0.33, 0.30], [0.33, 0.30], [0.33, 0.36], [0.33, 0.36], [0, 0.36]].map(([r, x]) => [k(r), k(x)]), 26), along);
    const hot = this.put('turbine', g, { ...hotO, color: RUST, rough: 0.7, hot: [0, 0] }); hot.turbine = true;
    this.put('core', new Geo().put(new Geo().lathe([[0, -0.47], [0.25, -0.47], [0.25, -0.47], [0.25, -0.43], [0.25, -0.43], [0.15, -0.42], [0.15, -0.27], [0.25, -0.26], [0.25, -0.26], [0.25, -0.22], [0.25, -0.22], [0, -0.22]].map(([r, x]) => [k(r), k(x)]), 22), along), { ...hotO, color: IRON });
    const cold = compressor(B, c, X, blow, away); this.put('compressor', cold.g, { ...hotO, color: ALLOY, rough: 0.25 });
    m.wheels.push({ it: this.put('wheel', wheel(B), { ...hotO, color: STEEL, rough: 0.2, quick: true }), at: mad(c, X, k(-0.84)) });
    m.cold.push({ mouth: cold.mouth, out: cold.out, d: blow, axis: X, room: !(m.vee && b.fly) && !b.inner });
    return { inlet: pts[0], outlet: mad(c, X, k(0.36)) };
  }

  // A motorcycle's row of pipes: down in front, under the crankcase, together behind it and up to the muffler.
  under() {
    const { B, m, A, S } = this, { cr } = m, list = [...m.port].sort((a, b) => a.c.x - b.c.x), n = list.length, g = this.gap, r = this.r, front = Math.max(m.face + B * 0.30, cr * 1.1 + B * 0.08 + r), y0 = -m.under - B * 0.07 - r, xc = B * 0.70, ends = [], P = (x, y, s) => add(mul(A, x), add(mul(Y, y), mul(S, s))); this.fly = [-0.15, -1.15, 0]; this.trail = [0, -1.15, 0];
    list.forEach((q, k) => {
      const mid = (n - 1) / 2, lay = n > 2 && Math.abs(k - mid) > 0.75 ? 1 : 0, to = n === 3 ? (k - 1) * g / 2 : Math.sign(k - mid) * g / 2, y = y0 - lay * g, s = front + lay * g, up = q.p[1];
      const w = [q.p, P(q.c.x, up, s), P(mix(q.c.x, to, 0.42), y, s), P(to, y, -xc + B * 0.5), P(to, y, -xc - B * 0.03)]; this.header(q, w, { bend: B * 0.42 }); ends.push(P(to, y, -xc));
    });
    const y = y0 - (n > 2 ? g / 2 : 0), x = Math.max(xc + B * 0.7, cr * 1.3); this.lay(0, 1, [[xc, y, 0], [x, y, 0], [x + B * 1.1, B * 0.05, B * 0.9]], 0, ends);
  }
  // A pipe for each of a motorcycle's cylinders: down in front, and back under the engine side by side, each in its own lane.
  sideBySide() {
    const { B, m, A, S } = this, { cr } = m, bellied = m.two, fat = Math.max(...this.sections.map((q) => this.rad(q))), r = this.r, front = Math.max(m.face + B * 0.30, cr * 1.1 + B * 0.10 + (bellied ? fat : r)), y = -m.under - B * 0.08 - fat, P = (c, up, s) => add(mul(A, c.x), add(mul(Y, up), mul(S, s))), fall = bellied ? -1.4 : -1.15; this.fly = [-0.15, fall, 0]; this.trail = [0, fall, 0];
    for (const q of m.port) {
      const { c } = q, up = q.p[1], y1 = up - B * 0.52, corners = bellied ? [q.p, P(c, up, front), P(c, y1, front)] : [q.p, P(c, up, front), P(c, y, front), P(c, y, 0)]; this.header(q, corners, { bend: B * 0.45 });
      this.lay(c.bank, 1, bellied ? [P(c, y1, front), P(c, y, front), P(c, y, -B * 0.5)] : [P(c, y, 0)], 0, null, bellied ? Infinity : 0);
    }
  }
  // A V across the frame: one pipe comes down in front and passes the crankcase, the other comes down behind and meets it.
  astride() {
    const { B, m } = this, { cr } = m, list = [...m.port], g = this.gap, r = this.r, wide = list.length > 2, beside = m.half < 40, front = list.filter((q) => q.p[0] < 0).sort((a, b) => a.p[2] - b.p[2]), rear = list.filter((q) => q.p[0] >= 0).sort((a, b) => a.p[2] - b.p[2]), ends = [];
    const z = beside ? m.long + B * 0.08 + r : 0, low = beside ? -cr * 0.90 : -m.under - B * 0.08 - r, spread = (l, k) => z + (wide ? (k - (l.length - 1) / 2) * g : 0), rx = Math.max(...rear.map((q) => q.p[0])), xc = rx + B * (beside ? 0.95 : 1.05), xf = -(cr * 1.13 + r + B * 0.10); this.fly = beside ? [0, 0, 0.75] : [0, -0.80, 0]; this.trail = this.fly;
    front.forEach((q, k) => {
      const p = q.p, d = q.d, z1 = spread(front, k), w = d[1] < -0.9 ? [p, mad(p, d, B * 0.22), [p[0] - B * 0.10, low, mix(p[2], z1, 0.3)], [cr * 0.6, low, z1], [xc + B * 0.03, low, z1]]
        : beside ? [p, mad(p, d, B * 0.34), [xf, B * 0.55, z1 * 0.45], [xf + r * 0.5, -B * 0.15, z1], [-cr * 0.5, low, z1], [xc + B * 0.03, low, z1]] : [p, mad(p, d, B * 0.34), [Math.min(xf, p[0] * 0.72), -cr * 0.7, mix(p[2], z1, 0.4)], [-cr * 0.8, low, z1], [xc - B * 0.4, low, z1], [xc + B * 0.03, low, z1]];
      this.header(q, w, { bend: B * 0.5 }); ends.push([xc, low, z1]);
    });
    rear.forEach((q, k) => { const p = q.p, z1 = spread(rear, k), y = low + g, w = [p, mad(p, q.d, B * 0.36), [xc - B * 0.42, y + B * 0.8, mix(p[2], z1, 0.7)], [xc - B * 0.34, y, z1], [xc + B * 0.03, y, z1]]; this.header(q, w, { bend: B * 0.4 }); ends.push([xc, y, z1]); });
    this.lay(0, 1, [[xc, low + g / 2, z]], 0, ends);
  }
  // One cylinder: a saw's muffler sits right on the port; a dirt bike's pipe drops in front, passes low beside the crankcase and climbs to the muffler.
  single() {
    const { B, m } = this, { cr } = m, q = m.port[0], p = q.p, r = this.r, z = m.long + B * 0.10 + r, sk = Math.max(cr * 1.1, B * 0.571);
    if (p[0] > 0) { this.fly = [0.3, 0, 0]; this.trail = [0.3, 0, 0]; const e = mad(p, X, B * 0.34); this.header(q, [p, e]); return this.lay(0, 1, [e]); }
    this.fly = this.trail = [0, 0, 0.75]; const low = -cr * 0.98, high = m.D * 0.62, x1 = cr * 1.1 + B * 0.2, tail = [[x1, low, z], [x1 + B * 1.0, high, z]];
    if (this.sections[0].part === PART.Chamber) {                                                                          // the belly of a two-stroke's pipe hangs in front
      const xf = -(sk + B * 0.64), y1 = p[1] - B * 0.52, y2 = -cr * 0.55; this.header(q, [p, [xf, p[1], 0], [xf, y1, 0]], { bend: B * 0.5 });
      return this.lay(0, 1, [[xf, y1, 0], [xf, low - B * 0.05, 0], [-sk - B * 0.16, low, z], ...tail], 0, null, y1 - y2);
    }
    const xf = -(sk + B * 0.10 + r); this.header(q, [p, [p[0] - B * 0.40, p[1], 0], [xf, B * 0.45, z * 0.45], [xf + r * 0.5, -B * 0.20, z], [-cr * 0.45, low, z], [B * 0.1, low, z]], { bend: B * 0.5 });
    this.lay(0, 1, [[B * 0.1, low, z], ...tail]);
  }
  // Two banks into one turbo behind the engine, up in the middle: each bank's pipes gather beside it and sweep in.
  centre() {
    const { B, m } = this, g = this.gap, xm = m.span / 2 + B * 0.12, xt = m.span / 2 + B * 1.12, yT = Math.max(m.cr * 1.15 + B * 0.72, B * 1.45), b = { no: 0, fly: [0.55, 0.10, 0] }, t = this.turbo(b, [xt, yT, 0], Y, Z), r = B * 0.18, meet = t.inlet, high = [meet[0], meet[1] + B * 0.26, meet[2]];
    for (const sign of [-1, 1]) {
      const list = m.port.filter((q) => q.c.sign === sign).sort((a, c) => c.c.x - a.c.x), c = list[0].c; this.fly = mul(c.ex, 0.42); const k = { u: c.u, ex: c.ex }, up = dot(list[0].p, c.u), out = dot(list[0].p, c.ex), ends = [], lanes = list.map((_, j) => out + B * 0.34 + j * g), e = (lanes[0] + lanes.at(-1)) / 2;
      list.forEach((q, j) => { this.header(q, [q.p, this.at(k, q.c.x, up, lanes[j]), this.at(k, xm + B * 0.03, up, lanes[j])], { bend: B * 0.24 }); ends.push(this.at(k, xm, up, lanes[j])); });
      const a = this.at(k, xm, up, e), w = new Way([a, mad(a, X, B * 0.75), [high[0], high[1], a[2] * 0.42], [high[0], high[1], high[2] + sign * r * 0.5]], B * 0.5), l = B * 0.55;
      this.put('merge', new Geo().merge(w, 0, l, ends, this.r, r).along(w, l, w.length, [[r, 0], [r, 1]], 18), { color: this.metal, rough: 0.3, hot: [0, 0], out: [0.1, 0.25, sign * 0.3], bank: 0, sign, header: c.i, wave: null });
    }
    const w = new Way([mad(high, Y, B * 0.20), meet], B), l = w.length, q = B * 0.19; this.put('join', new Geo().along(w, 0, l, [[0, 0], [q * 0.8, 0], [q * 1.05, 0.15], [q, 1]], 18), { color: this.metal, hot: [0, 0], out: [0.1, 0.25, 0], header: 0, wave: null });
    this.lay(0, 1, [t.outlet], 1);
  }
  // A boxer with one turbo: the far pipes cross under the crankcase, all four meet, and the turbo sits high behind the near bank.
  boxerTurbo() {
    const { B, m } = this, g = this.gap, r = this.r, near = m.port.filter((q) => q.c.sign > 0).sort((a, b) => a.c.x - b.c.x), far = m.port.filter((q) => q.c.sign < 0).sort((a, b) => a.c.x - b.c.x), z = B * 1.15, y1 = -Math.max(m.under, B * 0.60) - B * 0.09 - r, xc = near.at(-1).c.x + B * 0.95, ends = [];
    // Seen along the way, the front pipe of each pair lies outside in the bend and the rear one turns inside it.
    const pair = (list, y, turn) => { let xa = xc - B * 0.42; list.forEach((q, k) => { const p = q.p, zk = z + (k - 0.5) * g * turn; if (k) xa += g * Math.tan(Math.atan2(Math.abs(zk - p[2]), xa - p[0]) / 2); const w = [p, [p[0], y, p[2]], [xa, y, zk], [xc + B * 0.27, y, zk]]; this.header(q, w); ends.push([xc + B * 0.24, y, zk]); }); };
    this.fly = [0, -0.80, 0]; pair(near, y1, 1); pair(far, y1 - g, -1);
    const yT = B * 1.0, zT = z + B * 0.40, xt = xc + B * 1.62, t = this.turbo({ no: 0, fly: [0.08, 0.10, 0.3] }, [xt, yT, zT], [0, -1, 0], Z, [0, 0, -1], Y), i = t.inlet, w = new Way([[xc + B * 0.24, y1 - g / 2, z], [xt, y1 - g / 2, z], i], B * 0.38), l = B * 0.42, u = B * 0.19;
    this.put('merge', new Geo().merge(w, 0, l, ends, this.r, u).along(w, l, w.length, [[u, 0], [u, 1]], 18), { color: this.metal, rough: 0.4, hot: [0, 0], out: [0.1, -0.55, 0.3], bank: 0, header: near[0].c.i, wave: null });
    const p = t.outlet; this.lay(0, 1, [p, mad(p, X, B * 0.32), [p[0] + B * 1.35, -B * 0.55, zT]], 1);
  }
  // A Beetle: two pipes from each side into a muffler that lies across the back, with two tips.
  crosswise() {
    const { B, m } = this, q0 = this.sections, r = B * 0.20; this.fly = [0, -0.42, 0]; const xc = m.xEnd + B * 0.62, y = -Math.max(m.under, B * 0.62) - B * 0.10 - r, reach = B * 1.55;
    for (const sign of [-1, 1]) m.port.filter((q) => q.c.sign === sign).sort((a, b) => a.c.x - b.c.x).forEach((q, k) => { const p = q.p, z = sign * (k ? reach - B * 0.10 : reach - B * 0.62), h = y - (k ? 0 : this.gap * 0.4), up = mad(p, q.d, B * (k ? 0.36 : 0.62)); up[1] = Math.min(up[1], k ? y + B * 0.1 : h); this.header(q, [p, [p[0], up[1], p[2]], [xc - B * 0.75, h, z], [xc, y, z]]); });
    const across = (name, x, h, l, R, o, sec, j) => { const w = new Way([[x, h, l], [x, h, -l]], B), e = R * 0.35 / (l * 2), wave = new Float32Array(8), it = this.put(name, new Geo().along(w, 0, l * 2, [[0, 0], [R * 0.72, 0], [R, e], [R, 1 - e], [R * 0.72, 1], [0, 1]], 26), { color: this.metal, wave, hot: [0, 0], out: [0.2, -0.05, 0], rough: 0.35, bank: 0, j, ...o }); m.line.push({ q: sec, a: [x, h, l], b: [x, h, -l], r: R, it, wave, bank: 0, j }); return it; };
    let x = xc; q0.forEach((q, j) => {
      const R = this.rad(q);
      if (q.part === PART.Collector) across('collector', xc, y, reach, r, {}, q, j);
      else if (q.part !== PART.Tip) { const RR = Math.max(R, B * 0.34), xm = xc + r + RR + B * 0.12, h = y + (RR - r) * 0.5; across('muffler', xm, h, reach * 0.92, RR, { color: mix3(this.metal, [0.75, 0.76, 0.75], 0.3), rough: 0.2 }, q, j); for (const z of [-0.6, 0.6]) this.put('join', new Geo().pipe([[xc, y, z * B], [xm - RR * 0.7, h, z * B]], B * 0.12, B, 12), { color: this.metal, out: [0.2, -0.05, 0] }); x = xm + RR; }
      else for (const s of [1, -1]) { const h = y + B * 0.02, z = s * B * 0.72, a = [x - B * (x > xc ? 0.10 : 0), h, z], b = [x + B * 0.85, h, z]; this.tip(a, b, R, R, 0, j, s > 0 ? q : null); }
    });
  }
  // A star's pipes run back into a ring behind it.
  ring() {
    const { B, m } = this, r = B * 0.17, x = B * 1.34, rr = m.D + B * 0.02, pts = [], from = 128 * Math.PI / 180;
    for (const q of m.port) { const { c } = q, up = m.D + B * 0.217, e = m.face + B * 0.30; this.fly = add(mul(c.u, 0.30), [0.45, 0, 0]); this.header(q, [q.p, m.by(c, up, e), m.by(c, up, e, B * 0.92), m.by(c, rr * 0.955, e * 0.9, x)], { bend: B * 0.28 }); }
    for (let j = 0; j <= 48; j++) { const a = from + j / 48 * Math.PI * 2; pts.push([x, Math.cos(a) * rr, Math.sin(a) * rr]); }
    this.put('ring', new Geo().tube(pts, () => r, 12, 96), { color: this.metal, rough: 0.5, hot: [0, 0], out: [0.45, 0, 0], header: 0, wave: null });
    this.lay(0, 1, [[x, Math.cos(from) * rr, Math.sin(from) * rr]]);
  }
  stubs() {                                                                                                                  // a short pipe for every cylinder, swept back. A dragster's are long and point up
    const { B, m } = this, { raised } = m.spec; for (const q of m.port) {
      this.fly = mul(q.c.ex, 0.42);
      const d = q.d, a = q.p, b = mad(a, d, B * (raised ? 0.50 : 0.36)), e = add(b, raised ? mul(add(q.c.u, add(mul(X, 0.62), mul(d, 0.10))), B * 1.95) : add(mul(X, B * 0.46), mul(d, B * 0.10))), w = new Way([a, b, e], B * (raised ? 0.40 : 0.30)), r = this.r * (raised ? 1.45 : 1.05); this.flange(a, d, q.c, r);
      const it = this.put('stub', new Geo().along(w, 0, w.length, [[r, 0], [r, 0.6], [r * 0.92, 1], [r * 0.92, 1], [r * 0.80, 1], [r * 0.80, 1], [r * 0.80, 0.55], [0, 0.55]], 16), { color: this.metal, wave: m.pulse[q.c.i], hot: [0, 0], out: mul(q.c.ex, 0.4), header: q.c.i, cyl: q.c.i, bank: q.c.bank }); m.tips.push(this.flame(e, norm(sub(e, b)), r * 0.9, q.c.bank, it));
    }
  }

  behind(j, side) { const t = this.trail; return [t[0] + 0.12 + j * 0.10, t[1], t[2] * side]; }

  // Lays the sections end to end along a way: corners lead to its last straight, which runs on to the right.
  // first: the section to start with. ends: the pipes that become one in it. belly: how far a two-stroke's chambers reach.
  lay(bank, side, corners, first = 0, ends = null, belly = 0) {
    const { B, m, parts, metal, sections } = this, list = sections.slice(first), last = corners.at(-1), bend = B * 0.55, turned = side < 0 ? -1 : 1; if (first) m.line.push({ q: sections[0], a: corners[0], b: corners[0], r: B * 0.4, wave: new Float32Array(8), bank, j: 0 });
    const packed = (q) => q.part === PART.Muffler && (!m.spec.exhaust.fixed || m.spec.family === 'Bikes'), boxed = (q) => q.part === PART.Muffler || q.part === PART.Resonator || q.part === PART.Cat, weigh = (q) => 0.10 + 0.72 * Math.pow(q.len, 0.62), chambers = belly ? list.filter((q) => q.part === PART.Chamber) : [], sum = list.reduce((t, q) => t + (chambers.includes(q) ? 0 : weigh(q)), 0), total = clamp(sum * 0.52, 0.35, Math.max(0.6, Math.min(1.62, 2.12 - last[0]))), cl = chambers.reduce((t, q) => t + q.len, 0);
    const lead = corners.length > 1 ? new Way([...corners, mad(last, X, B * 1.2)], bend).length - B * 1.2 : 0; belly = Math.min(belly, lead); const soft = Math.max(0, list.findIndex((q) => q.part === PART.Pipe || q.part === PART.Collector)), long = list.map((q) => (chambers.includes(q) ? q.len / cl * belly : weigh(q) / sum * total));
    // what has to be longer than its share takes the room from the plain pipes; a muffler and a catalyst keep their proportions up to a length
    const room = (need) => { let more = 0; for (const [i, l] of need) { more += Math.max(0, l - long[i]); long[i] = Math.max(long[i], l); } const spare = (i) => !need.has(i) && (list[i].part === PART.Pipe || list[i].part === PART.Collector) && (i || !ends), k = Math.max(0.6, 1 - more / long.reduce((t, l, i) => t + (spare(i) ? l : 0), 0)); long.forEach((l, i) => { if (spare(i)) long[i] = l * k; }); };
    if (ends) long[0] = Math.max(long[0], B * 0.95); room(new Map(list.flatMap((q, i) => { const most = q.part === PART.Muffler ? 1.8 : q.part === PART.Cat ? 0.55 : 0; return most ? [[i, Math.min(2 * this.rad(q) * q.len / q.dia, B * most)]] : []; })));
    // an X: both sides lean in until they touch, and part again, no further than their mufflers need
    const points = [...corners], cx = this.kind === 1 && m.port.some((q) => q.c.bank !== bank) ? m.crossAt - first : -1;
    if (cx > 0 && list[cx + 1]) {
      const z = Math.abs(last[2]), touch = Math.max(this.rad(list[cx]), this.rad(list[cx + 1])) * 0.99, z2 = Math.min(z, Math.max(...list.map((q) => this.rad(q))) * 1.12 + B * 0.06), d1 = z - touch, d2 = z2 - touch, lean = 0.62, flat = B * 0.16, l1 = B * 0.1 + Math.hypot(d1, d1 * lean) + flat, l2 = flat + Math.hypot(d2, d2 * lean) + B * 0.1; room(new Map([[cx, l1], [cx + 1, l2]]));
      let x = last[0]; for (let i = 0; i <= cx; i++) x += long[i]; x -= flat + d1 * Math.hypot(1, lean) - d1 * lean; const at = (dx, z) => [x + dx, last[1], z * turned]; points.push(at(-d1 * lean, z), at(0, touch), at(flat * 2, touch), at(flat * 2 + d2 * lean, z2));
    }
    long[soft] += lead - belly;
    // out of the side: the last pipe turns away from the car
    const run = (p) => (p.length > 1 ? new Way([...p, mad(p.at(-1), X, B * 1.2)], bend).length - B * 1.2 : 0), all = long.reduce((t, l) => t + l, 0), done = run(points), tail = parts.exit === 1 ? list.findLastIndex((q) => q.part === PART.Pipe) : -1; let left = Math.max(B * 0.3, all - done);
    if (tail > 0) { let s = -done; for (let j = 0; j < tail; j++) s += long[j]; s = Math.max(B * 0.3, s + Math.min(long[tail] * 0.45, B * 0.6)); points.push(mad(points.at(-1), X, s)); left = Math.max(B * 0.4, left - s); }
    points.push(add(points.at(-1), mul(tail > 0 ? norm([0.62, 0, 0.78 * turned]) : X, left)));
    const way = new Way(points, bend); let s = 0;
    list.forEach((q, i) => {
      const j = i + first, l = long[i], r = this.rad(q), prev = i ? this.rad(list[i - 1]) : r, next = i + 1 < list.length ? this.rad(list[i + 1]) : r, s0 = s, s1 = Math.min(way.length, s + l), wave = new Float32Array(8), g = new Geo(), a = way.at(s0), b = way.at(s1), o = { color: metal, wave, hot: [0, 0], out: this.behind(j, turned), rough: 0.35, bank, j }; let it; s = s1;
      if (q.part === PART.Tip) { it = this.tip(a.p, b.p, i && boxed(list[i - 1]) ? Math.min(prev, r) : prev, r, bank, j, null, way, s0, s1); }
      else if (packed(q) && r > prev * 1.2) {                                  // a can, drawn see-through: the pipe runs on through it, full of holes, with a plate at either end
        const c = Math.min(prev, next), R = r * 0.95, at = Math.min(0.16, r * 0.5 / l), w = B * 0.02 / l, step = (1 - 2 * at) / 7, core = [[prev * 0.98, 0], [c, at]];
        for (let k = 1; k < 7; k++) { const t = at + k * step; core.push([c, t - w], [c, t - w], [c * 1.12, t - w], [c * 1.12, t - w], [c * 1.12, t + w], [c * 1.12, t + w], [c, t + w], [c, t + w]); }
        g.along(way, s0, s1, [...core, [c, 1 - at], [next * 0.98, 1]], 20); for (const t of [at, 1 - at]) g.along(way, s0, s1, [[c, t - w], [R, t - w], [R, t - w], [R, t + w], [R, t + w], [c, t + w]], 24);
        this.put('can', new Geo().along(way, s0, s1, [[0, 0], [r * 0.9, 0], [r, 0.05], [r, 0.95], [r * 0.9, 1], [0, 1]], 28), { layer: 'shell', out: o.out, bank }); it = this.put('muffler', g, o); it.kind = q.part;
      } else if (boxed(q)) {
        const e = Math.min(0.22, r * 0.8 / l), inn = Math.min(prev, r), out = Math.min(next, r); g.along(way, s0, s1, r <= prev * 1.05 ? [[r, 0], [r, 1]] : [[inn, 0], [r * 0.92, e * 0.7], [r, e], [r, e], [r, 1 - e], [r, 1 - e], [r * 0.92, 1 - e * 0.7], [out, 1]], 26);
        if (q.part === PART.Cat) for (let c = 0; c < 3; c++) { const t = 0.30 + c * 0.18; g.along(way, s0, s1, [[r, t], [r * 1.05, t], [r * 1.05, t + 0.05], [r, t + 0.05]], 26); }
        it = this.put(q.part === PART.Cat ? 'cat' : q.part === PART.Muffler ? 'muffler' : 'resonator', g, { ...o, color: q.part === PART.Cat ? RUST : q.part === PART.Muffler ? mix3(metal, [0.75, 0.76, 0.75], 0.3) : metal, rough: q.part === PART.Muffler ? 0.2 : 0.45 }); it.kind = q.part;
      } else if (q.part === PART.Chamber) { const mid = (x, y) => (x + y) / 2, of = list[i + 1]?.part === PART.Chamber ? mid(r, next) : next; g.along(way, s0, s1, [[i ? mid(prev, r) : this.r, 0], [r, 0.5], [of, 1]], 28); it = this.put('chamberpipe', g, o); }
      else if (ends && !i) { const cone = Math.min(l * 0.62, B * 0.62); g.merge(way, s0, s0 + cone, ends, this.r, r).along(way, s0 + cone, s1, [[r, 0], [r, 1]], 20); it = this.put('collector', g, o); }
      else { g.along(way, s0, s1, [[r, 0], [r, 1]], 20); it = this.put('pipe', g, o); }
      m.line.push({ q, a: a.p, b: b.p, r, it, wave, bank, j });
    });
  }
  tip(a, b, prev, r, bank, j, q, way = null, s0 = 0, s1 = 0) {
    if (this.m.spec.flap) { const { bag, far, t } = fitCushion(this.m, a, r, bank, this.behind(j, 1)); this.m.tips.push(this.flame(far, X, t, bank, bag)); return bag; }
    const { m } = this, w = way || new Way([a, b], 1), from = way ? s0 : 0, to = way ? s1 : w.length, it = this.put('tip', new Geo().along(w, from, to, [[prev * 0.95, 0], [r, 0.25], [r * 1.02, 1], [r * 1.02, 1], [r * 0.86, 1], [r * 0.86, 1], [r * 0.80, 0.3], [r * 0.80, 0.3], [0, 0.3]], 26), { color: this.metal, wave: null, hot: [0, 0], out: this.behind(j, a[2] < -1e-6 ? -1 : 1), rough: 0.15, bank, j });
    m.tips.push(this.flame(b, w.at(to).d, r, bank, it)); if (q) m.line.push({ q, a, b, r, it, wave: new Float32Array(8), bank, j }); return it;
  }
  // Where the two sides meet: a sleeve over an X, a tube between them for an H.
  join(banks) {
    const { m, B } = this, { line } = m, a = line[m.crossAt], b = line[m.crossAt + line.length / 2]; if (banks !== 2 || !this.kind || !a || !b) return;
    const g = new Geo(), r = Math.min(a.r, b.r); if (this.kind === 2) g.pipe([a.b, b.b], r * 0.92, B, 16);
    else { const o = [], x = mix(a.b[0], b.b[0], 0.5), k = Math.abs(a.b[2]), R = r * 1.08; for (let j = 0; j < 28; j++) { const t = (j + 0.5) / 28 * Math.PI * 2; o.push([(Math.cos(t) > 0 ? k : -k) + Math.cos(t) * R, Math.sin(t) * R]); } g.put(new Geo().extrude(o, -B * 0.15, B * 0.15), frame([x, a.b[1], 0], Z, Y, mul(X, -1))); }
    this.put('crossover', g, { color: this.metal, wave: null, hot: [0, 0], out: [0.12 + m.crossAt * 0.10, -0.05, 0], rough: 0.4 });
  }
  flame(p, d, r, bank, of) { return { ...plume(this.m, 'flame', of, p, d, [[[r * 0.8, 0], [r * 1.15, 0.25], [r * 0.75, 0.62], [0.001, 1]], [[r * 0.5, 0], [r * 0.7, 0.25], [r * 0.4, 0.62], [0.001, 0.7]]]), r, bank, life: 0, size: 0 }; }
}
// What shoots out of an opening at p, along d: a flame, or air. of: the part with the opening, which takes it along. shapes: its skins, one in
// the other. Hidden until it blows, and then l long and w times as wide.
export function plume(m, name, of, p, d, shapes) {
  const y = norm(d), x = across(y), z = cross(x, y), g = new Geo(); for (const s of shapes) g.lathe(s, 22);
  const it = m.add(name, m.mesh(g), frame(p, x, y, z), { layer: 'glow', color: [0, 0, 0], soft: 2, hide: true, out: of.out, air: of.air }); m.exhaustItems.push(it); return { it, p, x, y, z };
}
export function blow(t, l, w) { const h = t.it.home; for (let k = 0; k < 3; k++) { h[k] = t.x[k] * w; h[4 + k] = t.y[k] * l; h[8 + k] = t.z[k] * w; h[12 + k] = t.p[k]; } }

// A compressor: its scroll, wound around axis in front of c, which blows along blow on its away side. Its mouth is at the end of the axis. And the wheel in it, its nose along y.
export function compressor(B, c, axis, blow, away) {
  const k = (v) => v * B, g = new Geo(), way = [], c2 = mad(c, axis, k(-0.66)), ring = k(0.40); for (let j = 0; j <= 26; j++) { const a = (36 + j * 12.46) * Math.PI / 180; way.push(add(c2, add(mul(away, Math.cos(a) * ring), mul(blow, Math.sin(a) * ring)))); } way.push(add(c2, add(mul(away, ring), mul(blow, k(0.24)))), add(c2, add(mul(away, ring), mul(blow, k(0.50)))));
  g.tube(way, (t) => k(mix(0.06, 0.165, Math.min(1, t * 1.1))), 14, 56).put(new Geo().lathe([[0, -0.47], [0.32, -0.47], [0.37, -0.54], [0.37, -0.76], [0.31, -0.86], [0.30, -1.0], [0.34, -1.02], [0.34, -1.06], [0.28, -1.06], [0.28, -1.06], [0.27, -0.82], [0.27, -0.82], [0, -0.82]].map(([r, x]) => [k(r), k(x)]), 28), frame(c, Y, axis, cross(axis, Y)));
  return { g, out: way.at(-1), mouth: mad(c, axis, k(-1.06)) };
}
export function wheel(B) {
  const k = (v) => v * B, w = new Geo().lathe([[0, 0.20], [0.045, 0.17], [0.075, 0.08], [0.24, 0.015], [0.24, 0], [0, 0]].map(([r, y]) => [k(r), k(y)]), 20);
  for (let i = 0; i < 9; i++) { const a = i / 9 * Math.PI * 2, d = [Math.cos(a), 0, Math.sin(a)], t = cross(Y, d); w.put(new Geo().box(0, 0, 0, k(0.17), k(0.13), k(0.014)), frame(add(mul(d, k(0.150)), [0, k(0.085), 0]), norm(add(d, mul(t, 0.2))), norm(add(Y, mul(t, 0.55))), norm(cross(norm(add(d, mul(t, 0.2))), norm(add(Y, mul(t, 0.55))))))); }
  return w;
}

// ---- motion: heat and pressure in the pipes, the turbo's wheel, flames ------------------------------------------------
export function moveLine(m, st, dt) {
  moveCushion(m, st);
  m.whirl = Math.max(0, st.spool - m.spool); m.spool = st.spool;
  const H = st.heat, { line } = m;
  for (const it of m.exhaustItems) {
    if (it.header !== undefined) { it.hot[0] = H * 0.78; it.hot[1] = H * 0.62; } else if (it.turbine) it.hot[0] = it.hot[1] = H * 0.70; else if (it.log) { it.hot[0] = it.hot[1] = H * 0.72; for (let k = 0; k < 8; k++) { let y = 0; for (const i of it.log) y = Math.max(y, m.pulse[i][Math.min(7, 4 + (k >> 1))]); it.wave[k] = y * 0.8; } } else if (it.hot) it.hot[0] = it.hot[1] = H * 0.35;
    if (it.fresh > 0) it.fresh = Math.max(0, it.fresh - dt * 2.2);
  }
  const two = line.length ? line[line.length - 1].bank + 1 : 1; m.smear(900, m.swept / m.cycle);
  for (const l of line) {
    if (l.it) { const f = l.j / Math.max(1, line.length / two), base = l.q.part === PART.Cat ? 0.66 : 0.55 - f * 0.55; l.it.hot[0] = H * Math.max(0, base); l.it.hot[1] = H * Math.max(0, base - 0.06); }
    if (st.pipe && l.bank < 2) { const o = (l.bank * 12 + l.j) * 4; for (let k = 0; k < 8; k++) l.wave[k] = st.pipe[o + (k >> 1)] * 3.4; } else for (let k = 0; k < 8; k++) l.wave[k] = l.wave[k] * (1 - m.fresh) + m.fresh * follow(m, l, k, st, two);
  }
  for (const t of m.tips) {
    t.life = Math.max(0, t.life - dt * 9); const p = t.life; t.it.hide = p <= 0; if (p <= 0) continue;
    blow(t, t.size * (0.45 + 0.55 * p) * (0.85 + 0.3 * m.flicker(t.bank)), 0.7 + 0.5 * p); heatInto(t.it.color, 0.45 + 0.5 * p, 0.9 * p);
  }
}
// Further down, the pulses of one bank follow one another.
function follow(m, l, k, st, two) {
  let y = 0, count = 0; const s = m.spec, cyc = m.cycle, f = (l.j + (k + 0.5) / 8) * 0.55 / Math.max(3, m.line.length);
  for (const c of s.cyl) { if (s.kind !== 'rotary' && two > 1 && c.bank !== l.bank) continue; count++; for (const at of m.at) { let a = m.phase(st.deg - m.went * (1 - at), c.fire) / cyc - s.evo / 720 - 0.20 - f; a -= Math.floor(a); if (a > 0.5) a -= 1; y += Math.exp(-a * a * m.thin); } }
  return y / m.at.length * m.lift(count * 0.0555) * m.faint * (0.10 + 0.60 * st.load) * Math.max(st.fuel, 0.1) * (1 - l.j * 0.06);
}
// The turbo's wheel, a part of the way back to where it was in the last picture.
export function turnWheels(m, back) {
  const a = m.spool - m.whirl * back, c = Math.cos(a), q = Math.sin(a); for (const w of m.wheels) { const h = w.it.home; h[0] = 0; h[1] = c; h[2] = q; h[4] = -1; h[5] = h[6] = 0; h[8] = 0; h[9] = q; h[10] = -c; h[12] = w.at[0]; h[13] = w.at[1]; h[14] = w.at[2]; }
}
