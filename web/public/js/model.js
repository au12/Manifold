// Builds a working drawing of any engine from the same numbers the simulation uses, and moves it. valves.js adds the valves, pipes.js the exhaust, intake.js the way in.
// Lengths are meters times a scale that makes a motorcycle and a truck engine fill the same stage.
// Nothing goes through anything else: tests/clearance.test.mjs turns every engine over with every exhaust, and looks.
import { S } from './audio.js';
import { Geo } from './gl.js';
import { RAD, add, clamp, cross, dot, frame, hull, mad, mix, mul, norm, smooth } from './math.js';
import { ALLOY, BRASS, COLD, DARK, IRON, PART, STEEL, X, Y, Z, fitPipes, moveLine, rod, turnWheels } from './pipes.js';
import { BRIGHT, coldSide, coldWheel, spread, supercharger } from './boosters.js';
import { fitIntake, moveIntake } from './intake.js';
import { can, fitChambers, fitGas, moveChambers, moveGas, readGas, shineGas } from './gas.js';
import { fitValves, moveValves } from './valves.js';
import { flapLips } from './cushion.js';
export { PART };

const angle = (a) => Math.abs(((a + 540) % 360 + 360) % 360 - 180);                    // between two directions, 0..180
// Something round about the crank's axis, turned from [radius, place along x] pairs. What turns with the crank is drawn along x.
const drum = (g, x, dir, profile, seg) => g.put(new Geo().lathe(profile, seg), frame([x, 0, 0], Y, mul(X, dir), Z));

export class EngineModel {
  constructor(renderer, spec) {
    this.r = renderer; this.spec = spec; this.items = []; this.meshes = []; this.exhaustItems = []; this.tips = []; this.wheels = []; this.poppets = []; this.disc = null; if (!this.size) this.ways = null; this.line = [];
    this.turning = []; this.pistons = []; this.gas = []; this.valves = []; this.wankel = []; this.port = []; this.place = [];
    this.pulse = spec.cyl.map(() => new Float32Array(8)); this.suck = spec.cyl.map(() => new Float32Array(8)); this.flash = spec.cyl.map(() => 0);
    this.cycle = spec.kind === 'two-stroke' ? 360 : spec.kind === 'rotary' ? 1080 : 720; this.run = this.more = this.time = this.spool = this.whirl = this.near = 0; this.gain = 1;
    if (spec.kind === 'rotary') this.rotary(); else this.build();
    this.engineLow = this.low; this.fires = this.gas[0].tip ? this.gas.map((q) => mad(q.tip, q.c.u, -this.B * 0.4)) : [[0, 0, 0]];      // where the fire is, in every cylinder
  }
  free() { this.meshes.forEach((m) => m.free()); this.meshes = []; }
  mesh(g) { const m = this.r.mesh(g); this.meshes.push(m); return m; }
  // name: what it is. out: which way it flies in the exploded view, and how far.
  add(name, mesh, m, o = {}) {
    const it = { name, mesh, home: m, m: new Float32Array(m), color: STEEL, layer: 'solid', out: [0, 0, 0], part: GROUP[name] || (o.cyl === undefined || this.spec.cyl[o.cyl].num > 1 ? 'Rest' : 'One'), ...o }; this.items.push(it); return it;
  }
  still() { return frame([0, 0, 0], this.A, Y, this.S); }
  // A part that turns with the crank, rate times as fast, about a line along it through at. On a belt it goes faster still with a smaller pulley.
  turns(it, rate, at = [0, 0, 0], belt = false) { it.quick = true; this.turning.push({ it, rate, at, belt }); return it; }
  // A point beside cylinder c: up the bore, out of its exhaust side, x along the crank.
  by(c, up, out, x = 0) { return add(c.o, add(mul(this.A, x), add(mul(c.u, up), mul(c.ex, out)))); }
  // The same in terms of a head that two narrow rows share.
  head(c, up, out) { return add(c.axis, add(mul(c.hu, up), mul(c.hx, out))); }

  build() {
    const s = this.spec, n = s.cyl.length, vee = s.layout === 'v', vr = vee && s.bankAngle < 30, w = s.narrow > 0, tight = this.tight = vr || w, flat = s.layout === 'flat', radial = s.layout === 'radial', two = s.kind === 'two-stroke' && !s.uniflow, bike = s.family === 'Bikes';      // tight: two rows under one head. w: two of those
    const slots = Math.max(...s.cyl.map((c) => c.slot)) + 1, half = vee || flat ? s.bankAngle / 2 : 0, L = s.rod, r0 = s.stroke / 2, bore = s.bore, pitch = bore * (vr ? 1.6 : w ? 0.8 : 1.2), deck = r0 + L + bore * 0.28, tall = deck + bore * 0.62;

    // ---- how it lies ----------------------------------------------------------------
    // Two rods share a crankpin when both pistons reach the top as the firing order says: that decides which bank is on which side.
    const gap = (sign) => Math.max(0, ...s.cyl.map((c) => { const d = !c.side && s.cyl.find((q) => q.slot === c.slot && q.side); return d ? angle(-2 * half * sign - c.fire + d.fire) : 0; }));
    const near = (side) => Math.min(...s.cyl.filter((c) => c.side === side).map((c) => c.header));
    const flip = flat ? s.blown === 'turbo' && near(0) < near(1) : vee && !vr && gap(-1) < gap(1) - 1;       // a flat engine shows the side its turbo is on
    // A car carries its crank lengthwise. A motorcycle carries it across, cylinder 1 in front, and a single is best seen along its crank too.
    const across = this.across = bike || n === 1, S = this.S = !across ? Z : bike && (!vee || flip) ? [-1, 0, 0] : X, A = this.A = cross(Y, S);
    const lean = across && n === 2 && half >= 40 ? 35 : 0;                                                   // an L-twin: one cylinder lies forward, the other stands
    const below = flat && s.train === 1, top = deck + bore * 1.06, under = below ? r0 + bore * 0.81 : (r0 + bore * 0.323) * 1.18, tilt = (vr ? 0 : half) * RAD, high = radial ? tall * 1.72 : flat ? bore * 3 : top * Math.cos(tilt) + bore * (w ? 1.2 : 0.57) * Math.sin(tilt) + Math.max(under, bore * s.wheels);
    const width = flat || radial ? tall * 2 : vee ? tall * 1.5 : bore * 2.6, k = this.k = Math.min(1.62 / Math.max(slots * pitch * 1.25, width * 0.86, bore * 2.2), 1.30 / high);
    const B = this.B = bore * k, P = this.P = pitch * k, R = this.R = r0 * k, LL = this.LL = L * k, D = this.D = deck * k, cr = this.cr = R + B * 0.323, span = this.span = slots * P;
    this.two = two; this.vr = vr; this.flat = flat; this.vee = vee && !vr; this.radial = radial; this.half = half; this.lean = lean;
    this.under = under * k; this.low = radial ? -(D + B * 1.06) : -Math.max(this.under, B * s.wheels);                                 // under: how far the crankcase reaches down
    this.face = B * (tight ? 1.14 : two ? (s.finned ? 0.67 : 0.575) : s.train === 2 ? 1.07 : 0.56);                    // face: how far out the exhaust side of the head is

    // ---- each cylinder's place ---------------------------------------------------
    // u: up the bore, w: across it, ex: its exhaust side, axis: where the crank passes it. off: how far the bore passes beside the crank's middle.
    // hu, hw, hx: the same for its head, which stands between two narrow rows. lane: the row it is in.
    this.place = s.cyl.map((c, i) => {
      const sign = (c.side ? 1 : -1) * (flip ? -1 : 1), row = c.slot % 2 ? 1 : -1, mid = radial ? (c.num - 1) * 360 / n : vee || flat ? sign * half + lean : 0, a = mid + (w ? row * s.narrow / 2 : 0), off = vr ? sign * B * 0.154 : w ? row * B * 0.19 : 0;
      const u = add(mul(Y, Math.cos(a * RAD)), mul(S, Math.sin(a * RAD))), w_ = cross(A, u), x = -span / 2 + P * (c.slot + 0.5) + (vr ? sign * P * 0.25 : vee || flat ? sign * B * 0.15 : 0), axis = mul(A, x);
      const hu = vr ? Y : w ? add(mul(Y, Math.cos(mid * RAD)), mul(S, Math.sin(mid * RAD))) : u, hw = vr ? S : w ? cross(A, hu) : w_;
      return { i, x, a, u, w: w_, ex: mul(w_, this.vee || flat ? sign : 1), hu, hw, hx: mul(hw, this.vee || flat ? sign : 1), lane: w ? sign * 2 + row : sign, axis, o: mad(axis, w_, off), off, fire: c.fire, pin: a + Math.asin(off / (R + LL)) / RAD - c.fire, bank: c.bank, slot: c.slot, sign };
    });
    this.long = radial ? B * 0.6 : Math.max(...this.place.map((c) => Math.abs(c.x))) + B * 0.545;           // half the length of the block
    this.xEnd = span / 2 + B * (radial ? 0.45 : 0.3); this.nose = this.across && this.vee && s.train === 1 ? this.long + B * 0.50 : this.xEnd + (s.geared ? B * 0.12 : 0);      // where the flywheel sits, and the pulley at the other end, in front of the gears if there are any
    this.cam = this.camAt(s.train);
    this.crankshaft();
    if (radial) this.star(); else this.rods();
    this.casings();
    if (!two) fitValves(this);
    this.sparks();
    this.ends();
    if (radial) this.breathers(); else if (!s.flap) this.inlet();
    if (s.blown === 'roots' && !s.propeller) { if (s.wheel) this.scroll(); else this.blower(); }
    this.near = (this.place.find((c) => c.sign > 0) || this.place[0]).bank;
    this.port = this.place.map((c) => ({ p: tight ? this.head(c, D + B * 0.217, this.face) : this.by(c, D + B * (two ? -0.34 : s.train === 2 ? -0.26 : 0.217), this.face, s.train === 2 ? B * 0.235 : 0), d: c.hx, c }));
    fitGas(this);
  }

  // Where a camshaft in the block turns: in the valley of a V, under a boxer, beside a row of cylinders, round the crank of a star.
  camAt(train) {
    const { B, R, S, cr, radial, vee, flat, across } = this, far = cr + B * 0.25, side = train === 2 ? 1 : -1; if (!train) return null;
    return radial ? [0, 0, 0] : vee && across ? mul(Y, B * 0.45) : vee ? mul(Y, far + Math.max(0, R - B * 0.55) * 2.2) : flat ? mul(Y, -far) : add(mul(S, side * B * 0.80), mul(Y, Math.sqrt(Math.max(B * B * 0.1, far * far - B * B * 0.64))));
  }

  // ---- the crank: a pin for every rod, or one for two where their angles meet, and a web on either side ------------
  crankshaft() {
    const { B, R, LL, cr, place, vr, radial, xEnd, nose, A } = this, pairs = this.vee || this.flat, g = new Geo(), jr = B * 0.17, pr = B * 0.146, back = this.across ? (A[2] > 0 ? -1 : 1) : this.flat && this.spec.rear ? -1 : 1, ends = back > 0 ? [-nose, xEnd] : [-xEnd, nose];
    const w0 = B * (radial ? 0.27 : pairs ? 0.25 : vr ? 0.11 : 0.12), th = B * (vr ? 0.12 : 0.13), rw = Math.min(R + B * 0.19, LL - R - B * 0.24, cr - B * 0.07), journals = [ends[0] - B * 0.12], cheek = []; this.back = back;                       // back: the flywheel's end, away from you
    for (let j = 0; j <= 8; j++) { const a = (0.5 - j / 8) * Math.PI; cheek.push([Math.sin(a) * pr * 1.3, R + Math.cos(a) * pr * 1.3]); }
    cheek.push([-jr * 1.3, 0]); for (let j = 0; j <= 10; j++) { const a = (200 + j * 14) * RAD; cheek.push([Math.cos(a) * rw, Math.sin(a) * rw]); } cheek.push([jr * 1.3, 0]);
    const at = (x, deg) => [x, Math.cos(deg * RAD) * R, Math.sin(deg * RAD) * R], web = (x, deg) => { const d = norm(at(0, deg)); g.put(new Geo().extrude(cheek, -th / 2, th / 2, true, [0, 0]), frame([x, 0, 0], cross(X, d), d, X)); };
    const throws = []; for (const c of radial ? [place[0]] : place) { const t = pairs && throws.find((q) => q[0].slot === c.slot); if (t) t.push(c); else throws.push([c]); }
    for (const t of throws) t.sort((a, b) => a.x - b.x); throws.sort((a, b) => a[0].x - b[0].x);
    for (const [a, b] of throws) {
      const x = b ? (a.x + b.x) / 2 : a.x, last = b || a, split = b && angle(a.pin - b.pin) > 1, more = w0 + B * 0.02;
      rod(g, at(x - more, a.pin), at(split ? x : x + more, a.pin), pr, 18);
      if (split) {                                                                  // two pins, and a thin web between them
        rod(g, at(x, b.pin), at(x + more, b.pin), pr, 18);
        const p = at(x, a.pin), q = at(x, b.pin), h = Math.atan2(q[1] - p[1], q[2] - p[2]), pts = []; for (let j = 0; j < 18; j++) { const e = j < 9 ? q : p, r = h - Math.PI / 2 + (j < 9 ? j : j - 1) / 8 * Math.PI; pts.push([e[2] + Math.cos(r) * pr * 1.25, e[1] + Math.sin(r) * pr * 1.25]); }
        g.put(new Geo().extrude(pts, -B * 0.05, B * 0.05), frame([x, 0, 0], Z, Y, X));
      }
      web(x - w0 - th / 2, a.pin); web(x + w0 + th / 2, last.pin); journals.push(x - w0 - th * 0.9, x + w0 + th * 0.9);
    }
    journals.push(ends[1] + B * 0.12); for (let j = 0; j < journals.length; j += 2) if (journals[j + 1] > journals[j]) rod(g, [journals[j], 0, 0], [journals[j + 1], 0, 0], jr, 20);
    this.turns(this.add('crank', this.mesh(g), this.still(), { rough: 0.25, out: [0, -0.55, 0] }), 1);
  }

  // ---- pistons and rods ------------------------------------------------------------
  pistonMesh() {
    const { B } = this, r = B * 0.485, h = B * (this.radial ? 0.27 : 0.42), bowl = this.spec.diesel ? [[0, -B * 0.04], [r * 0.40, -B * 0.09], [r * 0.58, 0]] : [[0, 0]];
    return this.mesh(new Geo().lathe([...bowl, [r * 0.95, 0], [r, -B * 0.02], [r, -B * 0.08], [r * 0.965, -B * 0.08], [r * 0.965, -B * 0.11], [r, -B * 0.11], [r, -B * 0.16], [r * 0.965, -B * 0.16], [r * 0.965, -B * 0.19], [r, -B * 0.19], [r, -h], [r * 0.86, -h]], 28));
  }
  // A rod of length l up from the origin: an eye of radius r there and a small one with the piston's pin at the top. from: where its shank starts.
  shank(g, l, r, wide, from) {
    const { B } = this, eye = (y, a, b) => g.put(new Geo().lathe([[a, -wide], [b, -wide], [b, -wide], [b, wide], [b, wide], [a, wide], [a, wide], [a, -wide]], 20), frame([0, y, 0], Z, X, Y)), to = l - B * 0.12, z0 = Math.min(r * 0.55, B * 0.12), z1 = B * 0.07;
    if (r) eye(0, r * 0.64, r); eye(l, B * 0.085, B * 0.15); rod(g, [-B * 0.36, l, 0], [B * 0.36, l, 0], B * 0.08, 14);
    g.put(new Geo().extrude([[z0, from], [z1, to], [-z1, to], [-z0, from]], -B * 0.03, B * 0.03), frame([0, 0, 0], Z, Y, X));
    const long = Math.hypot(to - from, z0 - z1); for (const q of [-1, 1]) g.put(new Geo().box(0, 0, 0, B * 0.13, long, B * 0.03), frame([0, (from + to) / 2, q * (z0 + z1) / 2], X, [0, (to - from) / long, q * (z1 - z0) / long], [0, -q * (z1 - z0) / long, (to - from) / long]));
    return g;
  }
  rods() {
    const { B, A, LL } = this, piston = this.pistonMesh(), g = this.shank(new Geo(), LL, B * 0.235, B * 0.075, B * 0.18);
    for (const q of [-1, 1]) g.box(0, 0, q * B * 0.205, B * 0.10, B * 0.20, B * 0.06);              // the bolts that hold the cap on
    const mesh = this.mesh(g); for (const c of this.place) this.piston(c, piston, mesh, LL, 0, A);
  }
  piston(c, piston, mesh, long, hang, A) {
    this.pistons.push({ c, long, hang, piston: this.add('piston', piston, frame(c.o, A, c.u, c.w), { cyl: c.i, color: ALLOY, rough: 0.35, out: mul(c.u, 0.18), quick: true }), rod: this.add('rod', mesh, frame(c.o, A, c.u, c.w), { cyl: c.i, color: IRON, out: mul(c.u, this.radial ? 0 : 0.02), quick: true }) });
  }
  // A star of cylinders has one crankpin: a master rod sits on it, and the others hang on pins around its big end.
  star() {
    const { B, A, LL, place } = this, piston = this.pistonMesh(), hang = B * 0.36, n = place.length, g = this.shank(new Geo(), LL, 0, B * 0.055, B * 0.22), rim = hang + B * 0.115, link = this.mesh(this.shank(new Geo(), LL - hang, B * 0.105, B * 0.055, B * 0.08));
    for (const q of [-1, 1]) g.put(new Geo().lathe([[B * 0.23, 0], [B * 0.23, B * 0.065], [B * 0.23, B * 0.065], [rim, B * 0.065], [rim, B * 0.065], [rim, B * 0.10], [rim, B * 0.10], [B * 0.155, B * 0.10], [B * 0.155, B * 0.10], [B * 0.155, 0], [B * 0.23, 0]], 36), frame([0, 0, 0], Z, mul(X, q), Y));
    for (let j = 1; j < n; j++) { const a = j * Math.PI * 2 / n, p = [0, Math.cos(a) * hang, Math.sin(a) * hang]; rod(g, add(p, [-B * 0.12, 0, 0]), add(p, [B * 0.12, 0, 0]), B * 0.055, 10); }
    const master = this.mesh(g), first = place.reduce((a, c) => (c.a < a.a ? c : a)); this.piston(first, piston, master, LL, 0, A); for (const c of place) if (c !== first) this.piston(c, piston, link, LL - hang, hang, A);
  }

  // ---- casings, drawn as ghosts --------------------------------------------------------
  casings() {
    const { B, A, S, R, LL, D, cr, place, vr, tight, vee, flat, radial, two, across, half, long: l, under } = this, { finned, train, narrow } = this.spec, rods = train === 1, side = train === 2, end = rods && (radial || (vee && across));
    const hw = B * (tight ? 1.08 : 0.571), sn = Math.sin(half * RAD), cs = Math.cos(half * RAD), n = place.length, slab = frame([0, 0, 0], S, Y, mul(A, -1)), meet = radial ? Math.tan(Math.PI / n) : vee ? sn / cs : 0;
    const shell = (name, g, m, out, o) => this.add(name, this.mesh(g), m, { layer: 'shell', out, ...o }), block = (p, mid) => shell('block', new Geo().extrude(p, -l, l, true, mid), slab, [0, flat ? 0 : 0.3, 0]), both = (p) => [...p, ...p.map(([x, y]) => [-x, y]).reverse()];
    const foot = Math.max(LL - R - B * 0.05, meet && B * 0.54 / meet, flat ? cr * 1.02 : 0), liner = this.mesh(new Geo().lathe([[B * 0.52, foot], [B * 0.52, D]], 32));
    for (const c of place) this.add('liner', liner, frame(c.o, A, c.u, c.w), { layer: 'shell', cyl: c.i, out: mul(c.u, 0.36) });
    if (finned) {
      const g = new Geo(), y0 = flat ? cr * 1.36 : meet ? Math.max(foot, B * 0.68 / meet) : foot + B * 0.05, y1 = D - B * 0.05, k = Math.round(clamp((y1 - y0) / (B * 0.11), 6, 11));
      for (let j = 0; j < k; j++) { const y = mix(y0, y1, j / (k - 1)); g.lathe([[B * 0.53, y], [B * 0.66, y], [B * 0.66, y], [B * 0.66, y + B * 0.018], [B * 0.66, y + B * 0.018], [B * 0.53, y + B * 0.018]], 30); }
      const m = this.mesh(g); for (const c of place) this.add('fins', m, frame(c.o, A, c.u, c.w), { layer: 'shell', cyl: c.i, out: mul(c.u, 0.36) });
    }
    // heads and covers, one to a bank
    const banks = this.banks = []; for (const c of place) { const b = !radial && banks.find((q) => vr || q.sign === c.sign); if (b) b.list.push(c); else banks.push({ sign: c.sign, list: [c], u: c.hu, w: c.hw }); }
    for (const b of banks) {
      const xs = b.list.map((c) => c.x), lo = Math.min(...xs), hi = Math.max(...xs), len = radial ? B * 1.05 : hi - lo + B * (vr ? 0.98 : 1.17), at = mul(A, (lo + hi) / 2), wide = B * (tight ? 2.24 : side ? 1.63 : 1.12), cw = wide / 2 + B * (tight ? 0.12 : 0.04), top = two || side ? 0.36 : narrow ? 0.47 : 0.52, cyl = radial ? b.list[0].i : undefined;
      shell('head', new Geo().box(0, D + B * top / 2, side ? B * 0.255 : 0, len, B * top, wide), frame(at, A, b.u, b.w), mul(b.u, 0.62), { cyl });
      const z = len / 2 - Math.min(len * 0.01, B * 0.072), z0 = end && !radial ? (lo + hi) / 2 - l - B * 0.44 : -z, z1 = radial && end ? B * 0.90 : z;                        // a star's rocker boxes reach forward to the pushrods, a motorcycle's toward you
      if (!two && !side) shell('cover', new Geo().extrude([[-cw, 0], [cw, 0], [cw, B * 0.36], [cw - B * 0.21, B * 0.53], [-cw + B * 0.21, B * 0.53], [-cw, B * 0.36]], z0, z1), frame(mad(at, b.u, D + B * (top + 0.01)), b.w, b.u, mul(A, -1)), mul(b.u, 1.05), { cyl });
    }
    // the block, and the crankcase under it
    if (radial) {
      const pts = []; for (let j = 0; j < n; j++) { const a = (0.25 - (j + 0.5) / n) * Math.PI * 2, r = foot / Math.cos(Math.PI / n); pts.push([Math.cos(a) * r, Math.sin(a) * r]); } shell('case', new Geo().extrude(pts.reverse(), -l, l), slab, [0, 0, 0]);
      shell('case', drum(new Geo(), -l, -1, [[B * 1.24, 0], [B * 1.24, B * 0.32], [B * 0.44, B * 0.58], [B * 0.24, B * 0.58]], 36), this.still(), [-0.25, 0, 0]); return;
    }
    if (flat) {
      const z = finned ? cr * 1.34 : D - B * 0.01, y = finned ? B * 0.45 : hw, in_ = finned ? [] : [[cr * 1.05, hw]];
      block(both([[cr * 0.86, -under], ...in_.map(([a, b]) => [a, -b]), [z, -y], [z, y], ...in_, [cr * 0.8, cr * 1.02]]), [0, 0]); return;
    }
    if (across && vee) {                                                       // a round crankcase; finned barrels stand on two faces of it
      const pts = []; for (let j = 0; j < 20; j++) { const a = (j + 0.5) / 20 * Math.PI * 2; pts.push([Math.cos(a) * cr * 1.13, Math.max(-cr * 1.12, Math.sin(a) * cr * 1.13)]); }
      if (finned) for (const c of place) for (const q of [-1, 1]) { const p = mad(mul(c.u, foot + B * 0.04), c.w, q * B * 0.60); pts.push([dot(p, S), p[1]]); } shell('case', new Geo().extrude(finned ? hull(pts) : pts, -l, l), slab, [0, 0, 0]);
      if (end) { const o = []; for (let j = 0; j < 24; j++) { const a = j / 12 * Math.PI; o.push([Math.cos(a) * B * 0.27, Math.sin(a) * B * 0.27], [Math.cos(a) * B * 0.38, B * 0.45 + Math.sin(a) * B * 0.38]); } shell('case', new Geo().extrude(hull(o), -l - B * 0.44, -l), slab, mul(A, 0.4)); }          // the cams' own chest
      if (!finned) for (const b of banks) { const x = b.list.map((c) => c.x), lo = Math.min(...x), hi = Math.max(...x); shell('block', new Geo().box(0, (D + cr * 0.95) / 2, 0, hi - lo + B * 1.17, D - cr * 0.95, hw * 2), frame(mul(A, (lo + hi) / 2), A, b.u, b.w), mul(b.u, 0.3)); } return;
    }
    if (vee) {
      const wide = Math.max(cr * 1.1, hw / cs), y = Math.max(0, (wide - hw * cs) / sn * cs - hw * sn), p = (s, e) => [s * sn + e * cs, s * cs - e * sn], floor = rods ? cr + B * 0.55 : cr - B * 0.07, inner = rods || floor > hw / sn ? [[(floor - hw * sn) / cs * sn - hw * cs, floor]] : [[0.0001, hw / sn]];       // the valley, with a floor over the camshaft, or over the crank where the V is wide
      block(both([[wide, 0], [wide, y], p(D, hw), p(D, -hw), ...inner]), [0, hw / sn * 0.4]); this.sump(slab, wide, l, shell); return;
    }
    // A long stroke swings its rods out further than the bore is wide: there the wall comes in higher up.
    const swing = (y) => { let far = 0; for (let a = 30; a <= 120; a += 5) { const q = R * Math.sin(a * RAD); far = Math.max(far, q * (1 - (y - R * Math.cos(a * RAD)) / Math.sqrt(LL * LL - q * q))); } return far + B * 0.14; }; let neck = cr * 1.05; while (swing(neck) > hw) neck += B * 0.05;
    const sk = Math.max(cr * 1.1, hw), plain = finned ? [[sk, 0], [sk, cr * 0.35], [B * 0.6, foot + B * 0.03]] : sk > hw ? [[sk, 0], [sk, cr * 0.35], [hw, neck], [hw, D]] : [[sk, 0], [hw, D]], c = this.cam ? this.cam[1] : 0;
    const right = side ? [[sk, 0], [this.face, Math.max(B * 0.1, c - B * 0.24)], [this.face, D]] : plain, left = rods ? [[sk, 0], [Math.max(sk, B * 1.04), Math.max(B * 0.1, c - B * 0.24)], [B * 1.04, c + B * 0.14], [B * 0.86, c + B * 0.42], [B * 0.60, D - B * 0.10], [hw, D]] : plain;
    block([...right, ...left.map(([x, y]) => [-x, y]).reverse()], [0, cr]); this.sump(slab, sk, l, shell);
  }
  sump(slab, w, l, shell) { const { cr } = this; shell('case', new Geo().extrude([[-w, 0], [-w, -cr * 0.35], [-cr * 0.8, -cr * 1.18], [cr * 0.8, -cr * 1.18], [w, -cr * 0.35], [w, 0]], -l, l), slab, [0, -0.9, 0]); }

  sparks() {
    const { B, A, D, two, row, to, spec: s } = this, g = new Geo().lathe([[0, 0], [B * 0.05, 0], [B * 0.05, B * 0.12], [B * 0.09, B * 0.14], [B * 0.09, B * 0.30], [B * 0.06, B * 0.32], [B * 0.06, B * 0.54], [B * 0.10, B * 0.56], [B * 0.10, B * 0.68], [0, B * 0.68]], 14);
    rod(g, [0, 0, 0], [0, -B * 0.022, 0], B * (s.diesel ? 0.022 : 0.012), 8); if (!s.diesel) g.box(B * 0.042, -B * 0.028, 0, B * 0.014, B * 0.056, B * 0.022).box(B * 0.018, -B * 0.051, 0, B * 0.062, B * 0.012, B * 0.022);      // the wire in the middle, and the strap the spark jumps to
    const plug = this.mesh(g);
    for (const c of this.place) {
      const beside = row && s.train !== 2, u = beside ? norm(mad(c.u, c.ex, -to * 0.25)) : c.u, at = this.by(c, D + B * (two || s.train === 2 ? 0.05 : this.tight ? 0.13 : 0.10), beside ? -to * B * 0.18 : s.train === 2 ? B * 0.40 : 0, s.valves === 2 && !row ? B * 0.14 : 0);                 // beside a row of valves, or between two rows
      this.gas.push({ c, tip: at, plug: this.add('plug', plug, frame(at, A, u, cross(A, u)), { cyl: c.i, color: s.diesel ? STEEL : ALLOY, out: mul(c.u, 0.85), quick: true }) });                      // it stands still, but its light comes and goes
    }
  }
  ball() { return this.mesh(new Geo().lathe([[0, -1], [0.55, -0.8], [0.95, -0.3], [1, 0], [0.95, 0.3], [0.55, 0.8], [0, 1]], 16)); }

  // ---- flywheel, pulley, propeller ----------------------------------------------------------------
  ends() {
    const { B, A, D, cr, xEnd, nose, across, radial, back: to, spec: s } = this, jr = B * 0.17, fr = cr * 1.15, e = B * 0.03;
    if (s.propeller) {
      const pg = new Geo(), long = Math.min(1.9, (D + B * 0.62) * 1.25), nb = s.blades, ahead = B * (radial ? 0.75 : 0.35);
      pg.lathe([[0, -B * 0.9], [B * 0.16, -B * 0.74], [B * 0.30, -B * 0.4], [B * 0.34, 0], [B * 0.34, 0], [B * 0.12, 0], [B * 0.12, 0], [B * 0.12, ahead - B * 0.1]], 28);
      for (let j = 0; j < nb; j++) {
        const a = j / nb * Math.PI * 2, d = [Math.cos(a), 0, Math.sin(a)], t = cross(Y, d), blade = new Geo(), N = 12;
        for (let q = 0; q <= N; q++) { const f = q / N, w = B * (0.12 + 0.30 * Math.sin(Math.PI * Math.min(1, f * 0.8 + 0.15))) * (f > 0.92 ? 0.6 : 1), tw = mix(0.95, 0.35, f), m = add(mul(d, B * 0.25 + f * long), [0, -B * 0.3, 0]), w2 = add(mul(t, Math.cos(tw) * w), [0, Math.sin(tw) * w, 0]), nn = norm(cross(d, w2)); blade.vert(mad(m, w2, -1), nn, f); blade.vert(add(m, w2), nn, f); }
        for (let q = 0; q < N; q++) { const b = q * 2; blade.i.push(b, b + 1, b + 2, b + 2, b + 1, b + 3); }
        pg.put(blade, frame([0, 0, 0], X, Y, Z));
      }
      const o = new Geo().put(pg, frame([-xEnd - ahead, 0, 0], Y, X, Z)); this.turns(this.add('prop', this.mesh(o), this.still(), { color: STEEL, rough: 0.5, out: [-0.5, 0, 0] }), s.propGear);
      return this.impeller(radial ? this.long + B * 0.03 : xEnd - B * 0.10);
    }
    if (s.wheels) {                                                              // two big ones on spokes, heavy at the rim, where weight does most
      const r = B * s.wheels, w = B * 0.40; for (const q of [to, -to]) {
        const g = new Geo(), x = q * (q === to ? xEnd : nose); drum(g, x, q, [[r * 0.90, 0], [r, 0], [r, 0], [r, w], [r, w], [r * 0.90, w], [r * 0.90, w], [r * 0.90, 0]], 72); drum(g, x, q, [[0, w * 0.1], [B * 0.34, 0], [B * 0.34, 0], [B * 0.34, w], [B * 0.34, w], [0, w]], 28);
        for (let j = 0; j < 6; j++) { const a = j / 6 * Math.PI * 2, d = [0, Math.cos(a), Math.sin(a)], m = [x + q * w / 2, 0, 0]; rod(g, mad(m, d, B * 0.25), mad(m, d, r * 0.93), B * 0.09, 12); }
        this.turns(this.add('flywheel', this.mesh(g), this.still(), { color: IRON, rough: 0.5, out: mul(A, 0.35 * q) }), 1);
      } return;
    }
    const g = new Geo(); drum(g, xEnd * to, to, [[jr, 0], [fr * 0.96, 0], [fr * 0.96, 0], [fr, e], [fr, e * 4], [fr * 0.96, e * 5], [fr * 0.96, e * 5], [fr * 0.80, e * 5], [fr * 0.78, e * 3.6], [fr * 0.46, e * 3.6], [fr * 0.44, e * 5], [jr, e * 5]], 48);
    for (let j = 0; j < 6; j++) { const a = j / 6 * Math.PI * 2; g.put(new Geo().lathe([[0, 0], [fr * 0.07, 0], [fr * 0.07, 0], [fr * 0.07, e], [fr * 0.07, e], [0, e]], 10), frame([to * (xEnd + e * 5), Math.cos(a) * fr * 0.33, Math.sin(a) * fr * 0.33], Y, mul(X, to), Z)); }
    this.turns(this.add('flywheel', this.mesh(g), this.still(), { color: IRON, rough: 0.35, out: mul(A, 0.35 * to) }), 1);
    const drive = this.rotors(), belt = drive?.r0, q = belt || B * (across ? 0.26 : 0.42), p = new Geo(); drum(p, -to * nose, -to, [[0, 0], [q, 0], [q, 0], [q * 0.88, B * 0.05], [q, B * 0.10], [q, B * 0.10], [q * 0.7, B * 0.10], [q * 0.66, B * 0.07], [0, B * 0.07]], 30);
    p.box(-to * (nose + B * 0.09), q * 0.42, 0, B * 0.04, q * 0.5, B * 0.045); this.turns(this.add('pulley', this.mesh(p), this.still(), { color: IRON, ...(belt && { part: 'Drive', apart: mul(X, -to * (drive.o.L + 191) * drive.k) }), out: mul(A, (nose > xEnd ? -0.6 : -0.3) * to) }), 1);
  }
  // An aircraft engine's blower: a wheel in a drum behind the crankcase. Where it is worked out, it has the speed its gears give it.
  impeller(x) {
    const { B, cr } = this, r = this.drum = cr * 1.2, g = new Geo(); this.drumX = x;
    this.add('drum', this.mesh(drum(new Geo(), x, 1, [[0, 0], [r, 0], [r, 0], [r * 1.04, B * 0.1], [r * 1.04, B * 0.5], [r * 0.9, B * 0.6], [r * 0.9, B * 0.6], [r * 0.42, B * 0.6], [r * 0.38, B * 0.9]], 36)), this.still(), { layer: 'shell', out: [0.4, 0, 0], apart: [B * 1.4, 0, 0] });
    drum(g, x + B * 0.14, 1, [[0, 0], [r * 0.80, 0], [r * 0.80, 0], [r * 0.80, B * 0.03], [r * 0.34, B * 0.12], [r * 0.20, B * 0.38], [0, B * 0.42]], 32);
    const blades = this.spec.wheel ? this.spec.pockets : 12; for (let j = 0; j < blades; j++) { const a = j / blades * Math.PI * 2, c = Math.cos(a), q = Math.sin(a), n = [0, -q, c]; g.put(new Geo().extrude([[r * 0.24, B * 0.10], [r * 0.79, B * 0.02], [r * 0.79, B * 0.12], [r * 0.34, B * 0.40], [r * 0.22, B * 0.38]], -B * 0.012, B * 0.012), frame([x + B * 0.14, 0, 0], [0, c, q], X, mul(n, -1))); }
    this.turns(this.add('impeller', this.mesh(g), this.still(), { color: ALLOY, rough: 0.25, out: [0.4, 0, 0] }), this.spec.wheel ? this.spec.drive : 1);
  }

  // ---- intake: a plenum, and a runner to each port on the cool side --------------------------------
  inlet() {
    const { B, A, S, D, span, place, vee, tight, flat, two, half, lean, spec: s } = this, n = place.length, flow = B * 0.13, rr = B * (n < 3 ? 0.27 : 0.33), size = this.rotors(), low = size && size.low, wheel = s.wheel && !s.propeller, roots = size && !low, long = Math.max(span * (s.narrow ? 1 : 0.94), B * 1.1), M = add(mul(Y, Math.cos(lean * RAD)), mul(S, Math.sin(lean * RAD))), N = cross(A, M), hi = s.uniflow ? D - this.R * 2 + B * 0.12 : D + B * (two ? -0.46 : 0.217), face = B * (tight ? 1.14 : two ? (s.finned ? 0.67 : 0.575) : 0.56);
    const h = (D + B * 0.217) * Math.cos(half * RAD) + B * (tight ? 1.14 : 0.56) * Math.sin(half * RAD) + B * 0.62, cool = -face - B * 1.06, side = s.train === 2;
    const middle = vee ? mul(M, roots ? size.y - size.half + B * 0.1 : h) : flat ? mul(Y, B * 1.62) : side ? add(mul(Y, D + B * 0.34), mul(S, this.face + B * 0.62)) : add(mul(Y, D + B * (two ? 0.1 : 0.5)), mul(S, cool));
    const fly = roots ? [0, 0.9, 0] : vee || flat ? mul(M, 0.9) : side ? mul(S, 0.7) : mul(S, -0.6);
    // where the air comes in: at the end away from the flywheel, or next to a turbo that sits behind the engine; on a motorcycle behind the plenum or above it, on a Harley at your side
    const behind = s.blown === 'turbo' && (vee || flat) && new Set(s.cyl.map((c) => c.bank)).size < 2, e = behind ? 1 : -1, beside = vee || flat;
    if (!s.propeller) this.mouth = { out: fly, ...(size ? {} : wheel && this.across ? { p: mad(middle, Y, -rr * 0.9), d: mul(Y, -1) } : !this.across ? { p: mad(middle, X, e * long / 2), d: mul(X, e), turn: beside ? Z : mul(Y, -1), reach: beside ? Math.max(B * 0.34, this.long + B * 0.16 - long / 2) : 0 }
      : !vee ? { p: mad(middle, S, -rr * 0.9), d: norm(add(mul(S, -1), mul(Y, 0.35))) } : s.train === 1 ? { p: mad(middle, A, -this.back * long / 2), d: mul(A, -this.back) } : { p: mad(middle, M, rr * 0.9), d: M }) };
    this.plenum = middle; if (!roots) this.add('plenum', this.mesh(new Geo().lathe([[0, -long / 2], [rr * 0.75, -long / 2], [rr, -long / 2 + rr * 0.4], [rr, long / 2 - rr * 0.4], [rr * 0.75, long / 2], [0, long / 2]], 24)), frame(middle, Y, A, S), { color: DARK, rough: 0.7, out: fly });
    if (s.propeller) this.add('trunk', this.mesh(new Geo().pipe([[this.drumX + B * 0.30, this.drum, 0], [this.drumX + B * 0.30, h, 0], [long / 2 - rr * 0.1, h, 0]], B * 0.22, B * 0.4, 16)), frame([0, 0, 0], X, Y, Z), { color: DARK, rough: 0.7, out: mul(M, 0.9) });
    for (const c of place) {
      const at = add(c.axis, middle); let way;
      if (side) { const p = this.by(c, D - B * 0.26, this.face, -B * 0.235); way = [p, mad(p, S, B * 0.22), add(p, [0, B * 0.42, B * 0.40]), add(p, [0, B * 0.55, B * 0.46])]; }
      else {
        const P0 = tight ? this.head(c, hi, -face) : this.by(c, hi, -face), out = mul(c.hx, -1); (this.lets ||= [])[c.i] = P0;
        way = roots ? [P0, mad(P0, out, B * 0.27), mad(mad(at, N, c.sign * B * 0.34), M, -B * 0.35), mad(mad(at, N, c.sign * B * 0.34), M, -B * 0.05)]
          : vee ? [P0, mad(P0, out, B * 0.27), mad(mad(at, N, c.sign * rr * 0.62), M, -rr * 0.75), mad(at, N, c.sign * rr * 0.3)] : flat ? [P0, mad(P0, out, B * 0.62), mad(at, N, c.sign * (hi - B * 0.8)), mad(at, N, c.sign * rr * 0.7)] : [P0, mad(P0, out, B * 0.40), mad(at, S, rr + B * 0.22), mad(at, S, rr * 0.7)];
      }
      this.add('runner', this.mesh(new Geo().pipe(way, flow, B * 0.3, 12)), frame([0, 0, 0], X, Y, Z), { cyl: c.i, color: COLD, rough: 0.5, wave: this.suck[c.i], cold: true, out: vee || flat ? mul(M, 0.8) : side ? mul(S, 0.5) : mul(S, -0.45) });
    }
  }
  breathers() {                                                                // a star breathes from the drum behind it, one pipe to each head
    const { B, D } = this, x = this.drumX + B * 0.30, r = this.drum * 1.02;
    for (const c of this.place) this.add('runner', this.mesh(new Geo().pipe([this.by(c, D + B * 0.217, -this.face), this.by(c, D + B * 0.217, -B * 0.86), this.by(c, D + B * 0.05, -B * 0.86, B * 0.75), this.by(c, r + B * 0.3, -B * 0.42, x), this.by(c, r, -B * 0.32, x)], B * 0.11, B * 0.25, 12)), frame([0, 0, 0], X, Y, Z), { cyl: c.i, color: COLD, rough: 0.5, wave: this.suck[c.i], cold: true, out: add(mul(c.u, 0.5), [0.3, 0, 0]) });
  }

  // How big the rotors are follows from the air one turn of them moves: an M45's are 82 mm across and 121 long, for 737 cc. The old kind on a dragster or a truck
  // is longer and slimmer, and breathes through its top. Four lobes are twisted by 160 degrees, three by 60, and a screw's by more.
  rotors() {
    const { B, spec: s } = this; if (s.blown !== 'roots' || s.wheel || s.propeller) return null; if (this.size) return this.size;
    const low = s.layout === 'inline', old = s.geared || (!low && s.pockets === 6), long = old ? 2.6 : 1.476, D = Math.cbrt(s.liters * (s.kind === 'two-stroke' ? 1e6 : 5e5) * 1.05 * (1 + s.tune.boost) / s.drive / 0.9056 / long), k = 0.001 * B / s.bore, n = s.screw ? s.pockets : s.pockets / 2, small = Math.cbrt(D / 82);
    const p = s.geared ? 0 : old ? D * 0.42 : 32.75 * small, top = old && !low, half = (D / 2 + 14) * k, o = { D, L: D * long, n, m: s.screw ? 3 : n, twist: s.screw ? 170 : n > 3 ? 160 : 60, pulley: p, top, over: low ? 1 : -1 };
    return this.size = { k, o, low, top, half, r0: p * s.drive * k, y: low ? this.D - Math.max(B * 1.05, (D * 0.84 + 9) * k - B * 0.09) : (this.D + B * 0.62) * 0.94 - B * 0.42 + half, z: low ? -(B * 0.62 + half) : 0 };
  }
  // On top of a V, blowing down, or beside a row of cylinders, one rotor above the other, blowing out and up into the plenum.
  blower() {
    const { B, D, A, xEnd, back, plenum, spec: s } = this, { k, o, low, top, r0, y, z, half } = this.rotors(), rate = s.drive, fly = low ? [0, 0, -0.6] : [0, 0.9, 0], x0 = -back * (xEnd + B * 0.05), far = (xEnd + B * 0.05) / k - o.L / 2 - 43;      // far: from the case to the belt
    const t = supercharger({ ...o, snout: low && o.pulley ? Math.min(far, 78) : far }), ez = mul(X, back), ey = low ? [0, 0, -1] : [0, -1, 0], ex = cross(ey, ez), turn = (p) => add(mul(ex, p[0] * k), add(mul(ey, p[1] * k), mul(ez, p[2] * k))), c = [x0 - back * t.plane * k, y, z], here = frame([0, 0, 0], mul(ex, k), mul(ey, k), mul(ez, k)), at = (p) => add(c, turn(p));
    for (const q of t.parts) { const g = new Geo().put(q.g, here), it = this.add(q.name, this.mesh(g), q.x === null ? frame(c, X, Y, Z) : this.still(), { color: q.color, rough: q.rough, out: fly, apart: turn(q.apart), layer: q.name === 'blower' ? 'shell' : 'solid', opens: q.name === 'bypass' }); if (q.x !== null) this.turns(it, rate * q.rate * back, at([q.x, 0, 0]), true); }
    const gone = turn([0, 0, -o.L - 191]), out = at(t.outlet), drive = at([t.xa, 0, t.plane]); if (low) { const w = out[2] - B * 0.24; this.add('duct', this.mesh(new Geo().pipe([out, [out[0], y, w], [out[0], plenum[1], w], [out[0], plenum[1], plenum[2] - B * 0.2]], B * 0.17, B * 0.24, 14)), frame([0, 0, 0], X, Y, Z), { color: COLD, rough: 0.5, out: fly, apart: turn([0, 60, 0]) }); }
    // the air goes round the outside of the rotors, never between them
    const a = t.c / 2, h = o.L / 2, r = t.r[0], way = (q) => spread([[0, 0, h + 110], [0, 0, h + 30], [q * a, -r * 0.6, h - 4], [q * (a + r * 0.5), -r * 0.66, h * 0.5], [q * (a + r * 0.83), 0, 0], [q * (a + r * 0.5), r * 0.66, -h * 0.4], [0, r + 4, 24 - h], [0, r + 60, 22 - h]].map(at), k * 8); this.ways = { air: way(1), pair: way(-1) };
    if (t.loop) {                                                               // the flap in the pipe round the rotors
      const d = new Geo().lathe([[0, -0.6], [11.4, -0.6], [11.4, -0.6], [11.4, 0.6], [11.4, 0.6], [0, 0.6]], 24); rod(d, [-13, 0, 0], [13, 0, 0], 1.6, 10); this.disc = { it: this.add('disc', this.mesh(new Geo().put(d, frame([0, 0, 0], mul(X, k), mul(Y, k), mul(Z, k)))), frame(at(t.loop.at), X, Y, Z), { color: BRASS, rough: 0.3, out: fly, apart: turn(t.parts.find((q) => q.name === 'bypass').apart) }), at: at(t.loop.at), d: ez, x: ex }; this.ways.loop = spread(t.loop.way.map(at), k * 14);
    }
    this.mouth = top ? { p: at([0, -half / k, 0]), d: Y, turn: [-1, 0, 0], out: fly } : { p: at([0, 0, t.mouth]), d: ez, out: fly, apart: turn([0, 0, 60]) };
    if (s.geared) return this.gears([0, drive[1], drive[2]], rate, fly, gone);
    const r1 = t.pulley * k, [, yc, zc] = drive, to = Math.atan2(yc, zc), part = Math.acos((r0 - r1) / Math.hypot(zc, yc)), belt = (e) => { const o = []; for (let j = 0; j <= 20; j++) { const t = to + part + (Math.PI - part) * j / 10; o.push([Math.cos(t) * (r0 + e), Math.sin(t) * (r0 + e)]); } for (let j = 0; j <= 10; j++) { const t = to - part + part * j / 5; o.push([zc + Math.cos(t) * (r1 + e), yc + Math.sin(t) * (r1 + e)]); } return o; };
    this.add('belt', this.mesh(new Geo().band(belt(B * 0.035), belt(B * 0.005), -k * 11, k * 11)), frame([x0, 0, 0], Z, Y, mul(X, -1)), { color: DARK, rough: 0.8, out: [-0.5 * back, 0.2, 0], apart: gone });
  }

  // A row of gears from the crank to what turns rate times as fast at at: the last is that much smaller, and one or three in between fill the way. They mesh as they turn.
  gears(at, rate, fly, apart) {
    const { B, A, S, back, xEnd } = this, x = -back * (xEnd + B * 0.05), s = dot(at, S), to = Math.hypot(at[1], s), way = Math.atan2(s, at[1]), z0 = 40, z1 = Math.round(z0 / Math.min(rate, 4)), all = to / (B * 0.01), many = all - z0 - z1 > 170 ? 3 : 1, zi = Math.max(8, Math.round((all - z0 - z1) / (2 * many))), one = 2 * to / (z0 + z1 + 2 * many * zi);
    let turn = 1, far = 0, was = 0, first = way; for (let k = 0; k < many + 2; k++) {                       // one: how much wider a gear gets for each tooth. first: where one of its teeth stands
      const z = !k ? z0 : k > many ? z1 : zi, r = z * one / 2, step = Math.PI * 2 / z, line = [], g = new Geo(); if (k) { far += (was + z) * one / 2; first = way + Math.PI - ((first - way) / (Math.PI * 2 / was) + 0.5) * step; turn *= -was / z; }
      for (let j = 0; j < z; j++) for (const [e, h] of [[-0.34, -1.1], [-0.15, 0.9], [0.15, 0.9], [0.34, -1.1]]) { const t = first + (j + e) * step, q = r + h * one / 2; line.push([Math.sin(t) * q, Math.cos(t) * q]); }
      g.put(new Geo().extrude(line, -B * 0.045, B * 0.045, true, [0, 0]), frame([x, 0, 0], Z, Y, X)); drum(g, x - B * 0.07, 1, [[0, 0], [B * 0.07, 0], [B * 0.07, 0], [B * 0.07, B * 0.14], [B * 0.07, B * 0.14], [0, B * 0.14]], 14);
      this.turns(this.add('gear', this.mesh(g), this.still(), { color: k % 2 ? BRASS : STEEL, rough: 0.3, apart, out: add(mul(A, -0.55 * back), mul(fly, 0.4 * k / (many + 1))) }), turn, add(mul(Y, Math.cos(way) * far), mul(S, Math.sin(way) * far))); was = z;
    }
  }
  // A supercharger that throws the air outward: a wheel in a scroll like a turbo's, but on gears. Behind a motorcycle's cylinders, or in front of a V. It blows into the throttle.
  scroll() {
    const { B, A, S, D, xEnd, nose, back, across, spec: s } = this, axis = across ? mul(A, -back) : X, at = across ? add(mul(Y, D - B * 1.16), mul(S, -B * 1.22)) : [-xEnd - B * 0.34, B * 1.35, 0], k = B * 0.0105, c = mad(at, axis, k * 60), away = across ? mul(S, -1) : Z, fly = across ? add(mul(S, -0.6), mul(Y, -0.5)) : [-0.7, 0.2, 0];
    const { g, plate, way } = coldSide(0), here = frame(c, mul(axis, k), mul(Y, k), mul(away, k)), place = (p) => add(c, add(mul(axis, p[0] * k), add(mul(Y, p[1] * k), mul(away, p[2] * k)))), dir = Math.sign(dot(cross(away, Y), A)), q = new Geo(), gear = -back * (xEnd + B * 0.05);
    this.add('compressor', this.mesh(new Geo().put(g, here).put(plate, here)), frame([0, 0, 0], X, Y, Z), { color: ALLOY, rough: 0.25, out: fly, apart: mul(axis, k * -110), opens: true });
    this.turns(this.add('impeller', this.mesh(new Geo().put(coldWheel(), frame([0, 0, 0], mul(away, k), mul(axis, -k), mul(Y, k)))), this.still(), { color: BRIGHT, rough: 0.2, out: fly }), s.drive * dir, mad(c, axis, k * -49.4), true);
    rod(q, [gear, 0, 0], [dot(mad(c, axis, -B * 0.45), A), 0, 0], B * 0.05, 12); this.gears(across ? mad(at, A, -dot(at, A)) : [0, at[1], 0], s.drive, fly, mul(axis, k * 50)); this.turns(this.add('snout', this.mesh(q), this.still(), { color: IRON, out: fly, apart: mul(axis, k * 50) }), s.drive, mad(at, A, -dot(at, A)), true);
    this.fed = { mouth: place([-96, 0, 0]), out: place(way.at(-1)), d: Y, axis, r: k * 26, room: true, fly: mad(fly, axis, -0.25) };
  }

  // ---- rotary: housings, rotors, eccentric shaft ----------------------------------------------------------
  rotary() {
    const s = this.spec, n = s.cyl.length / 3, e = 0.10, Rr = e * 7.0, wide = Rr * 0.62, gap = wide * 1.32, scale = Math.min(0.80, 1.9 / (n * gap)), V = (v) => v * scale, span = this.span = V(n * gap), x0 = -span / 2 + V(gap / 2);
    this.k = 9; this.B = V(Rr * 0.62); this.D = V(Rr); this.low = -V(Rr * 1.29); this.A = X; this.S = Z; this.rotScale = scale; this.long = span / 2;
    const house = []; for (let j = 0; j < 72; j++) { const t = j / 72 * Math.PI * 2; house.push([V(Rr * 1.03 * Math.sin(t) + e * Math.sin(3 * t)), V(Rr * 1.03 * Math.cos(t) + e * Math.cos(3 * t))]); }
    const outer = house.map(([a, b]) => [a * 1.13, b * 1.10]), bulge = outer.reduce((q, p) => (p[0] > q[0] + 1e-9 && p[1] > 0 ? p : q), [0, 0]), flank = []; this.face = bulge[0]; this.bulge = bulge;        // bulge: where the housing reaches out furthest, and the ports are
    for (let f = 0; f < 3; f++) for (let j = 0; j < 24; j++) { const a0 = f * 120 * RAD, u = j / 24, p = [Math.cos(a0), Math.sin(a0)], q = [Math.cos(a0 + 120 * RAD), Math.sin(a0 + 120 * RAD)], m = mix(p[0], q[0], u), o = mix(p[1], q[1], u), rise = Math.sin(u * Math.PI) * 0.235 - 0.05 * Math.exp(-(((u - 0.5) / 0.17) ** 4)), d = [Math.cos(a0 + 60 * RAD), Math.sin(a0 + 60 * RAD)]; flank.push([V(Rr * 0.985 * (m + d[0] * rise)), V(Rr * 0.985 * (o + d[1] * rise))]); }
    const hm = this.mesh(new Geo().extrude(house, V(-wide / 2), V(wide / 2), false)), om = this.mesh(new Geo().extrude(outer, V(-wide / 2), V(wide / 2), true)), rg = new Geo().extrude(flank, V(-wide * 0.46), V(wide * 0.46));
    rg.put(new Geo().lathe([[V(Rr * 0.30), -1], [V(Rr * 0.36), -1], [V(Rr * 0.36), 1], [V(Rr * 0.30), 1]], 40), frame([0, 0, 0], X, mul(Z, V(wide * 0.50)), Y));
    const rm = this.mesh(rg), round = this.mesh(can()), ball = this.ball(), shaft = new Geo(), xEnd = this.xEnd = span / 2 + V(gap * 0.18); rod(shaft, [-span / 2 - V(gap * 0.2), 0, 0], [xEnd + V(gap * 0.1), 0, 0], V(Rr * 0.13), 20);
    for (let r = 0; r < n; r++) {
      const x = x0 + V(r * gap), phase = s.cyl.find((c) => c.num === r + 1).fire % 360, out = [(r - (n - 1) / 2) * 0.45, 0, 0];
      this.add('chamber', hm, frame([x, 0, 0], Z, Y, X), { layer: 'shell', cyl: r, out }); this.add('housing', om, frame([x, 0, 0], Z, Y, X), { layer: 'shell', cyl: r, out });
      const it = this.add('rotor', rm, frame([x, 0, 0], Z, Y, X), { cyl: r, rough: 0.3, out, quick: true, lamp: new Float32Array(12) });
      const al = (phase - 90) * RAD, c = [x, V(e) * Math.cos(al), V(e) * Math.sin(al)]; rod(shaft, add(c, [V(-wide * 0.42), 0, 0]), add(c, [V(wide * 0.42), 0, 0]), V(Rr * 0.26), 26);
      this.wankel.push({ x, phase, it, r }); fitChambers(this, round, ball, x, r, this.reach = V(Rr * 1.03 + e), this.thick = V(wide), out);
      this.port.push({ p: [x, -bulge[1], bulge[0]], d: Z, c: { i: r, x, ex: Z, u: Y, hu: Y, hx: Z, bank: 0, sign: 1 } });
      this.add('runner', this.mesh(new Geo().pipe([[x, bulge[1], bulge[0]], [x, bulge[1], V(Rr * 1.42)], [x, V(Rr * 0.95), V(Rr * 1.55)], [x, V(Rr * 1.30), V(Rr * 1.55)]], V(Rr * 0.11), V(Rr * 0.24), 12)), frame([0, 0, 0], X, Y, Z), { cyl: r, color: COLD, wave: this.suck[r], cold: true, out: [0, 0.5, 0.2] });
    }
    const pl = V(Rr * 0.22), long = span * 0.45; this.add('plenum', this.mesh(new Geo().lathe([[0, -long], [pl * 0.75, -long], [pl, -long + pl * 0.4], [pl, long - pl * 0.4], [pl * 0.75, long], [0, long]], 24)), frame([0, V(Rr * 1.42), V(Rr * 1.55)], Y, X, Z), { color: DARK, rough: 0.7, out: [0, 0.6, 0.2] });
    this.mouth = { p: [-long, V(Rr * 1.42), V(Rr * 1.55)], d: [-1, 0, 0], turn: mul(Y, -1), out: [0, 0.6, 0.2] };
    this.turns(this.add('crank', this.mesh(shaft), this.still(), { rough: 0.2 }), -1);                   // it turns so that a chamber passes the way in, then the plugs, then the way out
    const fr = V(Rr * 0.95), fly = new Geo(); drum(fly, xEnd, 1, [[0, 0], [fr, 0], [fr, 0], [fr, V(0.10)], [fr, V(0.10)], [fr * 0.8, V(0.10)], [fr * 0.78, V(0.07)], [fr * 0.4, V(0.07)], [fr * 0.38, V(0.10)], [0, V(0.10)]], 44); this.cr = fr / 1.15;
    this.turns(this.add('flywheel', this.mesh(fly), this.still(), { color: IRON, rough: 0.35, out: [0.35 + (n - 1) * 0.225, 0, 0] }), -1);
  }

  // ---- the exhaust and the way in, rebuilt every time a part changes ---------------------------------------------
  exhaust(sections, parts) {
    const had = new Map(this.exhaustItems.map((it) => [it.key, it.fresh])), count = {}, last = (it) => Math.max(0, it.out[0]);
    for (const it of this.exhaustItems) { it.mesh.free(); this.meshes.splice(this.meshes.indexOf(it.mesh), 1); }
    this.items = this.items.filter((i) => !this.exhaustItems.includes(i)); this.exhaustItems = []; this.tips = []; this.wheels = []; this.poppets = []; if (!this.size) this.ways = null; this.cold = this.fed ? [this.fed] : []; this.line = []; this.cushion = this.down = null; this.low = this.engineLow;
    fitPipes(this, sections, parts); fitIntake(this, parts);
    // Only what was not there before drops in: the front ones first, each from its own side. A slider stretches parts, it doesn't make new ones.
    for (const it of this.exhaustItems) { const n = count[it.name] = (count[it.name] ?? -1) + 1, [x, y, z] = it.out; it.key = `${it.name} ${n} ${madeFor(it.name, n, parts)}`; it.fresh = had.get(it.key) || 0; it.from ||= norm(Math.hypot(y, z) > 0.02 ? [0, y, z] : [x, y, z]); }
    const made = this.exhaustItems.filter((it) => !had.has(it.key)), first = Math.min(...made.map(last)); for (const it of made) it.fresh = 1 + 1.6 * (last(it) - first);
  }

  // ---- motion ----------------------------------------------------------------------------------------------------
  // st: deg (crank), heat 0..1 of the headers, load 0..1, fuel 0..1, late 0..1, spool angle, explode, rock.
  // At speed an engine turns more than once from one picture to the next. So a picture is made of several moments, the way a camera with its
  // shutter open makes it: st.by is how far the crank came since the last picture, and st.at at which parts of that way it is looked at, the
  // last being 1, where it is now. Without them there is one moment, now. What only shines is averaged here; pose() moves what turns.
  update(st, dt) {
    const cyc = this.cycle, first = this.deg === undefined, at = this.at = st.at || NOW, n = at.length;
    const by = this.went = first ? 0 : st.by ?? st.deg - this.deg - Math.round((st.deg - this.deg) / cyc) * cyc; this.deg = st.deg; this.run += (first ? st.deg : by) * RAD; this.more += by * RAD * ((st.pulley ?? 1) - 1); this.time += dt; this.swept = Math.abs(by) / n; this.fresh = st.fresh ?? 1; this.st = st;
    readGas(this, st, dt); this.shine(st);
    moveLine(this, st, dt); moveIntake(this, st);
    for (const it of this.items) { if (it.opens) it.layer = st.close > 0.5 ? 'shell' : 'solid'; if (!it.quick) this.stand(it, st); } this.pose(n - 1);
  }
  // Everything that turns with the crank, where it is at one of the picture's moments.
  pose(k) {
    const { st, S } = this, back = this.went * (1 - this.at[k]), deg = st.deg - back, run = this.run - back * RAD, more = this.more - back * RAD * ((st.pulley ?? 1) - 1);
    for (const t of this.turning) { const m = t.it.home, a = (t.belt ? run + more : run) * t.rate, c = Math.cos(a), q = Math.sin(a); m[4] = S[0] * q; m[5] = c; m[6] = S[2] * q; m[8] = S[0] * c; m[9] = -q; m[10] = S[2] * c; m[12] = t.at[0]; m[13] = t.at[1]; m[14] = t.at[2]; }
    if (this.spec.kind === 'rotary') this.turnRotors(st, deg); else { this.movePistons(st, deg); moveValves(this, deg); } turnWheels(this, 1 - this.at[k]); flapLips(this, st, 1 - this.at[k]);
    for (const it of this.items) { if (it.quick) this.stand(it, st); if (it.off) it.hide = true; }
  }
  // Take it apart from the outside in, drop new parts in the same way, rock it on its mounts.
  stand(it, st) {
    const { S } = this, m = it.m, o = it.out, e = smooth(st.explode * 1.6 - 0.6 * Math.max(0, 1 - Math.hypot(o[0], o[1], o[2]))); m.set(it.home); m[12] += o[0] * e; m[13] += o[1] * e; m[14] += o[2] * e;
    if (st.open && it.apart) for (let k = 0; k < 3; k++) m[12 + k] += it.apart[k] * st.open;
    if (it.go) { m[12] += it.go[0]; m[13] += it.go[1]; m[14] += it.go[2]; }            // out of the way, in the walk: film.js
    if (it.fresh > 0) { const f = smooth(it.fresh) * 0.45, d = it.from; m[12] += d[0] * f; m[13] += d[1] * f; m[14] += d[2] * f; }
    if (st.rock) { const c = Math.cos(st.rock), q = Math.sin(st.rock) * (S[2] || S[0]), z = S[2] ? 2 : 0; for (let k = 0; k < 16; k += 4) { const a = m[k + 1], b = m[k + z]; m[k + 1] = a * c - b * q; m[k + z] = a * q + b * c; } }
  }
  // The middle of a part of the engine, where it is now. Of two, such as turbos, the one on your side counts.
  anchor(part) {
    const lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9], all = this.items.filter((it) => it.part === part && it.layer !== 'glow' && it.layer !== 'gas' && (it.bank ?? this.near) === this.near); if (!all.length) return null;
    for (const { m, mesh: { box: b } } of all) for (let k = 0; k < 8; k++) for (let r = 0; r < 3; r++) { const v = m[12 + r] + m[r] * b[k & 1 ? 3 : 0] + m[4 + r] * b[k & 2 ? 4 : 1] + m[8 + r] * b[k & 4 ? 5 : 2]; lo[r] = Math.min(lo[r], v); hi[r] = Math.max(hi[r], v); }
    return lo.map((v, r) => (v + hi[r]) / 2);
  }
  phase(deg, fire) { const a = (deg - fire) % this.cycle; return a < 0 ? a + this.cycle : a; }
  // Something that moves, such as a pulse in a pipe, is drawn as long as the way it has come and that much fainter, as an eye would see it.
  // by: how far it went; sharp: how short it is, as in exp(-q * q * sharp). Sets how short it looks (thin) and how bright (faint).
  smear(sharp, by) { this.thin = 1 / (1 / sharp + by * by / 6); this.faint = Math.sqrt(this.thin / sharp); }

  // What only shines, as it is on average over all of the picture: how brightly the cylinders burn, and the pulses in the pipes.
  // gain: how much brighter than the rest a flash is taken for, so that it still shows when it lasts only a small part of the picture.
  shine(st) {
    const s = this.spec, two = s.kind === 'two-stroke' && !s.uniflow, rotary = s.kind === 'rotary', each = rotary ? 3 : 1, turn = rotary ? 2 / 3 : 1, by = this.swept * turn, n = this.at.length, part = this.lift(each * 0.07) / n, load = 0.25 + 0.75 * st.load;
    const evc = two ? 360 - s.evo : s.evc, io = two ? 200 : s.ivo - 10, ic = two ? 330 : s.ivc + 30, { fresh } = this, blend = (w, v) => { for (let j = 0; j < 8; j++) w[j] = w[j] * (1 - fresh) + v[j] * fresh; };
    for (const p of rotary ? this.wankel : this.pistons) {
      const i = rotary ? p.r : p.c.i, fire = rotary ? p.phase : p.c.fire; HOT.fill(0); COOL.fill(0);
      for (let k = 0; k < n; k++) {
        const deg = st.deg - this.went * (1 - this.at[k]); ONE.fill(0); TWO.fill(0);
        for (let j = 0; j < each; j++) { const a = this.phase(deg, fire + j * 360) * turn; if (!st.pipe) this.shape(ONE, a, s.evo, evc, st, by); this.draws(TWO, (a - io) / (ic - io), by * 1.7 / (ic - io), load); }
        for (let j = 0; j < 8; j++) { HOT[j] += ONE[j] * part; COOL[j] += TWO[j] * part; }
      }
      if (st.pipe) for (let j = 0; j < 8; j++) HOT[j] = st.gas[S.header + i * 8 + j] * 2.6;          // in slow motion the simulation's own waves
      this.flash[i] = shineGas(this, st, i, each, st.deg - fire, HOT) * this.gain; if (!rotary) { const q = this.gas[i]; q.fire += (this.flash[i] - q.fire) * fresh; } blend(this.pulse[i], HOT); blend(this.suck[i], COOL);
    }
  }
  lift(busy) { return 1 + (this.gain - 1) * 0.40 * (1 - Math.min(1, busy)) ** 2; }     // the same for the pulses in a pipe. busy: what part of the time there is one

  movePistons(st, deg) {
    const { A, R, B } = this; let lead = 0;                                          // lead: how far a star's master rod leans
    for (const p of this.pistons) {
      const { c } = p, t = (c.pin + deg - c.a) * RAD; let pu = R * Math.cos(t), pw = R * Math.sin(t);
      if (p.hang) { pu += p.hang * Math.cos(lead); pw += p.hang * Math.sin(lead); }
      const x = c.off - pw, d = pu + Math.sqrt(p.long * p.long - x * x), up = (d - pu) / p.long, to = x / p.long, { u, w, axis: o } = c; if (!p.hang) lead = Math.atan2(to, up);
      let m = p.rod.home; m[4] = u[0] * up + w[0] * to; m[5] = u[1] * up + w[1] * to; m[6] = u[2] * up + w[2] * to; m[8] = w[0] * up - u[0] * to; m[9] = w[1] * up - u[1] * to; m[10] = w[2] * up - u[2] * to;
      m[12] = o[0] + u[0] * pu + w[0] * pw; m[13] = o[1] + u[1] * pu + w[1] * pw; m[14] = o[2] + u[2] * pu + w[2] * pw;
      const crown = d + B * 0.24, b = c.o; m = p.piston.home; m[12] = b[0] + u[0] * crown; m[13] = b[1] + u[1] * crown; m[14] = b[2] + u[2] * crown; moveGas(this, st, c, crown, deg);
    }
  }
  turnRotors(st, deg) {
    const k = this.rotScale, ecc = 0.10 * k;
    for (const w of this.wankel) {
      const a = (w.phase - 90 - deg) * RAD, spin = (90 - (deg - w.phase) / 3) * RAD, q = Math.cos(spin), n = Math.sin(spin), m = w.it.home; m[0] = 0; m[1] = q; m[2] = n; m[4] = 0; m[5] = n; m[6] = -q; m[8] = 1; m[9] = m[10] = 0; m[12] = w.x; m[13] = ecc * Math.cos(a); m[14] = ecc * Math.sin(a);
      moveChambers(this, st, w, m[13], m[14], spin + Math.PI, this.reach, this.thick, deg);
    }
  }
  // A pulse leaving the port and running down its header, timed from the exhaust valve.
  shape(w, a, o, c, st, by) {
    const u = (a - o) / (c - o) * 1.25; if (u < 0 || u > 1.5) return; this.smear(26, by * 1.5625 / (c - o));
    for (let k = 0; k < 8; k++) { const q = u * 1.25 - 0.1 - k / 8; w[k] = Math.max(w[k], Math.exp(-q * q * this.thin) * this.faint * (0.18 + 0.95 * st.load) * Math.max(st.fuel, 0.15) + (q > 0 && q < 0.8 ? st.late * 0.5 * this.flicker(k) : 0)); }
  }
  // Air on its way in, down the runner to its valve, k of the way through the time that is open.
  draws(w, k, by, load) { if (k <= 0 || k >= 1) return; this.smear(22, by); for (let j = 0; j < 8; j++) { const q = k * 1.7 - 1.3 + j / 8; w[j] = Math.max(w[j], Math.exp(-q * q * this.thin) * this.faint * load); } }
  flicker(k) { const x = Math.sin((Math.floor(this.time * 30) % 977 + k * 57) * 12.9898) * 43758.5453; return x - Math.floor(x); }     // 0..1, a new value thirty times a second
  pop(bank, size) { const n = this.tips.length; for (const t of this.tips) if (t.bank === bank || n === 1 || (n === 2 && Math.random() < 0.5)) { t.life = 1; t.size = Math.max(0.12, size) * 0.42; } }
}
// Which choice in Build a part of the exhaust or the intake was made for. Of the pipes, the first belongs to the catalyst, then come the middle and the tail.
const CHOICE = { cat: 'cat', resonator: 'mid', crossover: 'mid', muffler: 'muffler', can: 'muffler', chamberpipe: 'muffler', tip: 'exit', flame: 'exit', bag: 'exit', neck: 'exit', lip: 'exit', puff: 'exit', filter: 'intake', airbox: 'intake', hose: 'intake', scoop: 'intake' }, ALWAYS = new Set('turbine hotwheel shaft core backplate compressor wheel actuator gate diverter poppet throttle plate charge blowoff breath'.split(' '));
function madeFor(name, n, p) { return ALWAYS.has(name) ? '' : CHOICE[name] === 'intake' ? p.intake : `${p.metal} ${name === 'pipe' ? [p.cat, p.mid * 10 + p.exit, p.exit][n % 3] : p[CHOICE[name] || 'manifold']}`; }
// What the walk shows by itself and lets the rest go dim round it. Whatever isn't here belongs to its cylinder, or to the rest of the engine.
const GROUP = {}; for (const [part, names] of Object.entries({ Train: 'crank camshaft', Manifold: 'header flange log merge join ring stub', Down: 'pipe collector cat resonator crossover chamberpipe tip flame', Muffler: 'muffler can', Filter: 'hose filter airbox scoop', Air: 'charge throttle plate plenum duct trunk',
  Cover: 'compressor drum', Wheel: 'wheel impeller', Core: 'core backplate shaft', Hot: 'turbine', HotWheel: 'hotwheel', Gate: 'actuator gate', Valve: 'diverter poppet blowoff breath', Case: 'blower', Lobes: 'lobe', Gears: 'gear', Drive: 'snout belt', Bypass: 'bypass disc' })) for (const n of names.split(' ')) GROUP[n] = part;
const NOW = [1], ONE = new Float32Array(8), TWO = new Float32Array(8), HOT = new Float32Array(8), COOL = new Float32Array(8);
