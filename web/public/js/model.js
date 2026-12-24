// Builds a working drawing of any engine from the same numbers the simulation uses, and moves it.
// Lengths are metres times a scale that makes a motorcycle and a truck engine fill the same stage.
import { Geo, curve } from './gl.js';
import { RAD, add, sub, mul, mad, dot, cross, norm, mix, mix3, clamp, smooth, frame, len, heat } from './math.js';

const STEEL = [0.46, 0.49, 0.50], ALLOY = [0.62, 0.64, 0.63], DARK = [0.20, 0.22, 0.235], IRON = [0.30, 0.31, 0.32], BRASS = [0.66, 0.56, 0.38], COLD = [0.30, 0.37, 0.41], TITAN = [0.50, 0.49, 0.53], RUST = [0.40, 0.33, 0.29];
const PART = { Pipe: 0, Collector: 1, Turbo: 2, Cat: 3, Resonator: 4, Muffler: 5, Tip: 6, Chamber: 7 };
export { PART };
const X = [1, 0, 0], Y = [0, 1, 0], Z = [0, 0, 1];

// One unit cylinder along +y, used for everything round and straight.
const rod = (g, a, b, r, seg = 16) => { const d = sub(b, a), l = len(d), y = norm(d), x = norm(cross(Math.abs(y[1]) > 0.9 ? X : Y, y)), z = cross(x, y); const m = frame(a, mul(x, r), mul(y, l), mul(z, r)); return g.put(new Geo().lathe([[0, 0], [1, 0], [1, 0], [1, 1], [1, 1], [0, 1]], seg), m); };

export class EngineModel {
  constructor(renderer, spec) {
    this.r = renderer; this.spec = spec; this.items = []; this.meshes = []; this.anim = []; this.exhaustItems = []; this.tips = [];
    this.pulse = spec.cyl.map(() => new Float32Array(8)); this.suck = spec.cyl.map(() => new Float32Array(8)); this.flash = spec.cyl.map(() => 0);
    this.build();
  }
  free() { this.meshes.forEach((m) => m.free()); this.meshes = []; }
  mesh(g) { const m = this.r.mesh(g); this.meshes.push(m); return m; }
  // where: which way a part flies in the exploded view, and how far.
  add(mesh, m, o = {}) {
    const it = { mesh, home: m, m: new Float32Array(m), color: STEEL, layer: 'solid', out: [0, 0, 0], ...o }; this.items.push(it); return it;
  }

  build() {
    const s = this.spec, n = s.cyl.length;
    if (s.kind === 'rotary') return this.rotary();
    const bore = s.bore, stroke = s.stroke, pitch = bore * (s.layout === 'v' && s.bankAngle < 30 ? 0.62 : 1.2), slots = Math.max(...s.cyl.map((c) => c.slot)) + 1;
    const L = s.rod, r0 = stroke / 2, deck = r0 + L + bore * 0.28, headH = bore * 0.62, tall = deck + headH;
    const two = s.kind === 'two-stroke', radial = s.layout === 'radial', vr = s.layout === 'v' && s.bankAngle < 30;
    const width = s.layout === 'flat' || radial ? tall * 2 : s.layout === 'v' ? tall * 1.5 : bore * 2.6;
    const high = radial ? tall * 1.72 : s.layout === 'flat' ? bore * 3 : tall * 1.05 + stroke;
    const k = this.k = Math.min(1.62 / Math.max(slots * pitch * 1.25, width * 0.86, bore * 2.2), 1.30 / high);
    const B = this.B = bore * k, P = pitch * k, R = r0 * k, LL = L * k, D = deck * k, H = headH * k; this.D = D; this.H = H;
    const span = this.span = slots * P, x0 = -span / 2 + P / 2;
    this.low = radial || s.layout === 'flat' ? -Math.max(D + H, 0) * (radial ? 1 : 0.35) : -R * 2.1;

    // ---- each cylinder's place ---------------------------------------------------
    const place = s.cyl.map((c, i) => {
      let a = 0;
      if (radial) a = (c.num - 1) * 360 / n; else if (s.layout === 'v') a = c.side ? s.bankAngle / 2 : -s.bankAngle / 2; else if (s.layout === 'flat') a = c.side ? 90 : -90;
      const sn = Math.sin(a * RAD), cs = Math.cos(a * RAD), u = [0, cs, sn], w = [0, -sn, cs];           // u: up the bore, w: across it
      const exSide = s.layout === 'inline' || c.side || radial ? 1 : -1;
      const x = x0 + c.slot * P + (s.layout === 'v' || s.layout === 'flat' ? (c.side ? 1 : -1) * B * (vr ? 0.25 : 0.10) : 0);
      return { i, x, a, u, w, ex: mul(w, vr ? 1 : exSide), o: [x, 0, 0], fire: c.fire, pin: a - c.fire, side: c.side };
    });
    this.place = place;

    // ---- crankshaft ---------------------------------------------------------------
    const crank = new Geo(), jr = B * 0.17, xEnd = span / 2 + P * 0.25;
    rod(crank, [-xEnd, 0, 0], [xEnd + P * 0.15, 0, 0], jr, 20);
    const done = new Set();
    for (const c of place) {
      const key = radial ? 0 : c.i; if (done.has(key)) continue; done.add(key);
      const t = c.pin * RAD, d = [0, Math.cos(t), Math.sin(t)], e = cross(X, d), half = (radial ? B * 0.34 : B * (s.layout === 'inline' ? 0.24 : 0.12));
      rod(crank, add(c.o, add(mul(d, R), [-half, 0, 0])), add(c.o, add(mul(d, R), [half, 0, 0])), jr * 0.86, 18);
      for (const q of [-1, 1]) {
        const web = new Geo(), th = B * 0.07, pts = [];
        for (let j = 0; j < 22; j++) { const g = j / 22 * Math.PI * 2, y = Math.cos(g), z = Math.sin(g); const heavy = y < -0.1; pts.push([z * (heavy ? R * 0.92 + jr * 0.9 : jr * 1.28), y > 0 ? y * (R + jr * 1.25) : y * (R * 0.75 + jr * 1.3)]); }
        web.extrude(pts, -th, th);
        crank.put(web, frame(add(c.o, [q * (half + th), 0, 0]), mul(e, 1), d, X));
      }
    }
    this.crank = this.add(this.mesh(crank), frame([0, 0, 0], X, Y, Z), { color: STEEL, rough: 0.25, out: [0, -0.55, 0] });

    // ---- pistons and rods ------------------------------------------------------------
    const pr = B * 0.485, ph = B * 0.42;
    const piston = this.mesh(new Geo().lathe([[0, 0], [pr * 0.8, 0], [pr, -B * 0.02], [pr, -B * 0.08], [pr * 0.965, -B * 0.08], [pr * 0.965, -B * 0.11], [pr, -B * 0.11], [pr, -B * 0.16], [pr * 0.965, -B * 0.16], [pr * 0.965, -B * 0.19], [pr, -B * 0.19], [pr, -ph], [pr * 0.86, -ph]], 30));
    const conrod = new Geo().box(0, LL * 0.5, 0, B * 0.12, LL * 0.8, B * 0.16);
    const eye = (y, r, w) => conrod.put(new Geo().lathe([[r * 0.55, -w], [r, -w], [r, -w], [r, w], [r, w], [r * 0.55, w]], 20), frame([0, y, 0], [0, 0, 1], X, Y));
    eye(0, jr * 1.4, B * 0.08); eye(LL, B * 0.15, B * 0.08);
    const rodMesh = this.mesh(conrod);
    this.pistons = place.map((c) => ({
      c, piston: this.add(piston, frame(c.o, X, c.u, c.w), { color: ALLOY, rough: 0.35, out: mul(c.u, 0.18), emit: [0, 0, 0] }),
      rod: this.add(rodMesh, frame(c.o, X, c.u, c.w), { color: IRON, out: mul(c.u, 0.02) }),
    }));
    this.geom = { R, LL, crown: 0 };

    // ---- casings, drawn as ghosts --------------------------------------------------------
    const liner = this.mesh(new Geo().lathe([[B * 0.52, R * 0.9 + LL - R - ph * 0.6], [B * 0.52, D]], 32));
    for (const c of place) this.add(liner, frame(c.o, X, c.u, c.w), { layer: 'shell', out: mul(c.u, 0.36) });
    const fins = s.id.includes('993') || s.id.includes('beetle') || radial || s.id === 'harley';
    if (fins) { const f = new Geo(), y0 = R * 0.4 + LL - R, y1 = D + H * 0.7; for (let j = 0; j < 11; j++) { const y = mix(y0 + B * 0.1, y1, j / 10); f.lathe([[B * 0.53, y], [B * 0.66, y], [B * 0.66, y], [B * 0.66, y + B * 0.018], [B * 0.66, y + B * 0.018], [B * 0.53, y + B * 0.018]], 30); } const fm = this.mesh(f); for (const c of place) this.add(fm, frame(c.o, X, c.u, c.w), { layer: 'shell', out: mul(c.u, 0.36) }); }
    const heads = [];
    if (radial) for (const c of place) heads.push({ c, l: B * 1.05, x: c.x }); else for (const side of new Set(place.map((c) => c.side))) { const c = place.find((q) => q.side === side); const xs = place.filter((q) => q.side === side).map((q) => q.x); heads.push({ c, l: Math.max(...xs) - Math.min(...xs) + P * 0.98, x: (Math.max(...xs) + Math.min(...xs)) / 2 }); }
    if (vr) heads.splice(1);
    for (const h of heads) {
      const f = vr ? { u: Y, w: Z } : h.c, wide = vr ? B * 2.0 : B * 1.12;
      this.add(this.mesh(new Geo().box(0, D + H * 0.42, 0, h.l, H * 0.84, wide)), frame([h.x, 0, 0], X, f.u, f.w), { layer: 'shell', out: mul(f.u, 0.62) });
      if (!two) this.add(this.mesh(new Geo().extrude([[-wide * 0.46, 0], [wide * 0.46, 0], [wide * 0.40, H * 0.42], [wide * 0.2, H * 0.52], [-wide * 0.2, H * 0.52], [-wide * 0.40, H * 0.42]], -h.l * 0.49, h.l * 0.49)), frame(add([h.x, 0, 0], mul(f.u, D + H * 0.86)), f.w, f.u, X), { layer: 'shell', out: mul(f.u, 1.05) });
      if (!radial && !fins) this.add(this.mesh(new Geo().box(0, (D + R * 0.6) / 2, 0, h.l, D - R * 0.6, wide * 1.02)), frame([h.x, 0, 0], X, f.u, f.w), { layer: 'shell', out: mul(f.u, 0.3) });
    }
    const cr = R + jr * 1.9;
    if (radial) this.add(this.mesh(new Geo().lathe([[0, -B * 0.6], [cr * 1.05, -B * 0.6], [cr * 1.15, 0], [cr * 1.05, B * 0.6], [0, B * 0.6]], 36)), frame([0, 0, 0], Y, X, Z), { layer: 'shell' });
    else this.add(this.mesh(new Geo().extrude([[-cr * 1.05, cr * 0.7], [-cr * 1.12, -cr * 0.1], [-cr * 0.86, -cr * 1.18], [cr * 0.86, -cr * 1.18], [cr * 1.12, -cr * 0.1], [cr * 1.05, cr * 0.7]].reverse(), -span * 0.5, span * 0.5, true)), frame([0, 0, 0], Z, Y, mul(X, -1)), { layer: 'shell', out: [0, -0.9, 0] });

    // ---- valves, cams, plugs ------------------------------------------------------------------
    if (!two) {
      const vl = H * 0.95, valve = this.mesh(new Geo().lathe([[0, 0], [B * 0.20, 0], [B * 0.20, 0], [B * 0.19, B * 0.03], [B * 0.035, B * 0.12], [B * 0.03, vl], [B * 0.03, vl], [B * 0.07, vl], [B * 0.07, vl + B * 0.04], [0, vl + B * 0.04]], 18));
      const spring = new Geo(); { const pts = []; for (let j = 0; j <= 36; j++) { const a = j / 36 * Math.PI * 2 * 4.5; pts.push([Math.cos(a) * B * 0.085, vl * (0.52 + 0.44 * j / 36), Math.sin(a) * B * 0.085]); } spring.tube(pts, B * 0.012, 5, 90); }
      const springMesh = n <= 8 ? this.mesh(spring) : null;
      const lobe = new Geo(), pts = [], cb = B * 0.10, cw = B * 0.075;
      for (let j = 0; j < 30; j++) { const a = j / 30 * Math.PI * 2, q = Math.cos(a), rr = cb + (q > 0 ? Math.pow(q, 5) * B * 0.10 : 0); pts.push([Math.sin(a) * rr, Math.cos(a) * rr]); }
      lobe.extrude(pts, -cw, cw); const lobeMesh = this.mesh(lobe);
      this.valves = [];
      for (const c of place) for (const e of [0, 1]) {                                         // 0 intake, 1 exhaust
        const across = mul(c.ex, e ? 1 : -1), tilt = 0.20, up = norm(mad(c.u, across, tilt)), z = norm(cross(X, up)), seat = add(c.o, add(mul(c.u, D), mul(across, B * 0.23)));
        const v = this.add(valve, frame(seat, X, up, z), { color: e ? RUST : COLD, rough: 0.3, out: mul(c.u, 0.75) });
        const sp = springMesh && this.add(springMesh, frame(seat, X, up, z), { color: STEEL, out: mul(c.u, 0.75) });
        const top = mad(seat, up, vl + B * 0.04 + cb);
        const cam = this.add(lobeMesh, frame(top, Y, Z, X), { color: BRASS, rough: 0.3, out: mul(c.u, 0.95) });
        this.valves.push({ c, e, v, sp, cam, seat, up, z, top });
      }
      const shafts = new Set();
      for (const v of this.valves) {
        const key = radial ? null : `${v.c.side}${v.e}`; if (!key || shafts.has(key)) continue; shafts.add(key);
        const same = this.valves.filter((q) => q.c.side === v.c.side && q.e === v.e).map((q) => q.top[0]), g = new Geo();
        const a = [Math.min(...same) - P * 0.4, v.top[1], v.top[2]], b = [Math.max(...same) + P * 0.4, v.top[1], v.top[2]]; rod(g, a, b, B * 0.05, 12);
        this.add(this.mesh(g), frame([0, 0, 0], X, Y, Z), { color: STEEL, rough: 0.3, out: mul(v.c.u, 0.95) });
      }
    }
    const plug = this.mesh(new Geo().lathe([[0, 0], [B * 0.05, 0], [B * 0.05, B * 0.12], [B * 0.10, B * 0.14], [B * 0.10, B * 0.30], [B * 0.07, B * 0.32], [B * 0.07, B * 0.56], [B * 0.12, B * 0.58], [B * 0.12, B * 0.70], [0, B * 0.70]], 14));
    const spark = this.mesh(new Geo().lathe([[0, -1], [0.55, -0.8], [0.95, -0.3], [1, 0], [0.95, 0.3], [0.55, 0.8], [0, 1]], 16));
    this.gas = place.map((c) => {
      const p = this.add(plug, frame(add(c.o, mul(c.u, D + H * (two ? 0.05 : 0.22))), X, c.u, c.w), { color: s.diesel ? STEEL : ALLOY, out: mul(c.u, 0.85), emit: [0, 0, 0] });
      const g = this.add(spark, frame(c.o, X, c.u, c.w), { layer: 'glow', color: [0, 0, 0], out: mul(c.u, 0.36), soft: 1 });
      return { c, plug: p, glow: g };
    });

    // ---- flywheel, pulley, propeller ----------------------------------------------------------------
    const fr = Math.max(R * 2.1, B * 0.9) * (radial || s.propeller ? 0.6 : 1), teeth = new Geo().lathe([[jr, 0], [fr * 0.96, 0], [fr * 0.96, 0], [fr, B * 0.03], [fr, B * 0.12], [fr * 0.96, B * 0.15], [fr * 0.96, B * 0.15], [jr, B * 0.15]], 48);
    for (let j = 0; j < 6; j++) { const a = j / 6 * Math.PI * 2; teeth.put(new Geo().lathe([[0, 0], [fr * 0.13, 0], [fr * 0.13, 0], [fr * 0.13, B * 0.03], [fr * 0.13, B * 0.03], [0, B * 0.03]], 14), frame([Math.cos(a) * fr * 0.62, B * 0.15, Math.sin(a) * fr * 0.62], X, Y, Z)); }
    this.fly = this.add(this.mesh(teeth), frame([xEnd, 0, 0], Y, X, Z), { color: IRON, rough: 0.35, out: [0.35, 0, 0] }); this.fly.at = [xEnd, 0, 0];
    if (s.propeller) {
      const pg = new Geo(), len0 = Math.min(1.9, (D + H) * 1.25), nb = s.blades;
      pg.lathe([[0, -B * 0.9], [B * 0.16, -B * 0.74], [B * 0.30, -B * 0.4], [B * 0.34, 0], [B * 0.34, 0], [0, 0]], 28);
      for (let j = 0; j < nb; j++) {
        const a = j / nb * Math.PI * 2, d = [Math.cos(a), 0, Math.sin(a)], t = cross(Y, d), g = new Geo(), N = 12;
        for (let q = 0; q <= N; q++) { const f = q / N, w = B * (0.12 + 0.30 * Math.sin(Math.PI * Math.min(1, f * 0.8 + 0.15))) * (f > 0.92 ? 0.6 : 1), tw = mix(0.95, 0.35, f), cx = mul(d, B * 0.25 + f * len0), e = add(mul(t, Math.cos(tw) * w), [0, Math.sin(tw) * w, 0]), nn = norm(cross(d, e)); g.vert(sub(cx, e), nn, f); g.vert(add(cx, e), nn, f); }
        for (let q = 0; q < N; q++) { const b = q * 2; g.i.push(b, b + 1, b + 2, b + 2, b + 1, b + 3); }
        pg.put(g, frame([0, 0, 0], X, Y, Z));
      }
      const at = [-xEnd - B * 0.35, 0, 0]; this.prop = this.add(this.mesh(pg), frame(at, Y, X, Z), { color: DARK, rough: 0.5, out: [-0.5, 0, 0] }); this.prop.at = at;
    } else {
      const q = B * 0.42; this.pulley = this.add(this.mesh(new Geo().lathe([[0, 0], [q, 0], [q, 0], [q * 0.85, B * 0.05], [q, B * 0.10], [q, B * 0.10], [0, B * 0.10]], 30).box(q * 0.5, -B * 0.012, 0, q * 0.7, B * 0.02, B * 0.05)), frame([-xEnd - B * 0.1, 0, 0], Y, X, Z), { color: IRON, out: [-0.3, 0, 0] }); this.pulley.at = [-xEnd - B * 0.12, 0, 0];
    }

    this.inlet(place, { B, D, H, P, span, vr, radial, two });
    if (s.blown === 'roots') this.blower(B, D, H, span);
    this.port = place.map((c) => ({ p: add(c.o, add(mul(c.u, D + H * (two ? -0.55 : 0.35)), mul(c.ex, B * 0.50))), d: norm(mad(c.ex, c.u, two ? -0.2 : 0.15)), c }));
  }

  // ---- intake: a plenum and a runner to each port, on the cool side --------------------------------
  inlet(place, { B, D, H, P, span, vr, radial, two }) {
    if (radial || this.spec.flap) return;
    const groups = new Map(); const flat = this.spec.layout === 'flat';
    for (const c of place) { const key = this.spec.layout === 'v' && !vr ? 0 : c.side; if (!groups.has(key)) groups.set(key, []); groups.get(key).push(c); }
    this.runners = [];
    for (const list of (flat ? [place] : groups.values())) {
      const c = list[0], v = this.spec.layout === 'v' && !vr, port = (q) => add(q.o, add(mul(q.u, D + H * (two ? -0.75 : 0.35)), mul(q.ex, -B * 0.50)));
      const centre = v ? [0, (D + H) * 0.92, 0] : flat ? [0, D * 0.62 + B * 0.45, 0] : add(mul(c.u, D * 0.95 + H * 0.3), mul(c.ex, -B * 1.55));
      const g = new Geo(), l = Math.max(span * 0.94, B * 1.1), rr = B * (list.length === 1 ? 0.26 : 0.34);
      g.lathe([[0, -l / 2], [rr * 0.75, -l / 2], [rr, -l / 2 + rr * 0.4], [rr, l / 2 - rr * 0.4], [rr * 0.75, l / 2], [0, l / 2]], 24);
      if (this.spec.blown !== 'roots') this.add(this.mesh(g), frame(centre, Y, X, Z), { color: DARK, rough: 0.7, out: v || flat ? [0, 0.9, 0] : mul(c.ex, -0.6) });
      for (const q of list) {
        const a = port(q), out = mad(a, norm(mad(mul(q.ex, -1), q.u, v || flat ? 0.9 : 0.25)), B * 0.4), e = [q.x, centre[1], centre[2]], dd = norm(sub(e, out)), end = mad(e, dd, -rr * 0.6);
        const it = this.add(this.mesh(new Geo().tube([end, mix3(end, out, 0.55), out, a], B * 0.13, 12, 22)), frame([0, 0, 0], X, Y, Z), { color: COLD, rough: 0.5, wave: this.suck[q.i], cold: true, out: v || flat ? [0, 0.8, 0] : mul(q.ex, -0.45) });
        this.runners.push(it);
      }
    }
  }

  blower(B, D, H, span) {
    const l = span * 0.86, r = B * 0.36, y = (D + H) * 0.94, lob = (w) => { const p = []; for (let j = 0; j < 48; j++) { const a = j / 48 * Math.PI * 2, q = r * (0.72 + 0.28 * Math.cos(3 * a)); p.push([Math.cos(a) * q, Math.sin(a) * q]); } return p; };
    const g = new Geo(); for (let j = 0; j < 8; j++) { const a = j * 0.13, t = new Geo().extrude(lob(), -l / 2 + j * l / 8, -l / 2 + (j + 1) * l / 8, j === 0 || j === 7); g.put(t, frame([0, 0, 0], [Math.cos(a), Math.sin(a), 0], [-Math.sin(a), Math.cos(a), 0], Z)); }
    const m = this.mesh(g); this.rotors = [-1, 1].map((q) => { const it = this.add(m, frame([0, y, q * r * 0.82], Z, Y, X), { color: ALLOY, rough: 0.25, out: [0, 0.9, 0] }); it.at = [0, y, q * r * 0.82]; it.dir = q; return it; });
    const pts = []; for (let j = 0; j < 40; j++) { const a = j / 40 * Math.PI * 2; pts.push([Math.cos(a) * r * 2.0, Math.sin(a) * r * 1.22]); }
    this.add(this.mesh(new Geo().extrude(pts, -l / 2, l / 2)), frame([0, y, 0], Z, Y, mul(X, -1)), { layer: 'shell', out: [0, 1.0, 0] });
  }

  // ---- rotary: housings, rotors, eccentric shaft ----------------------------------------------------------
  rotary() {
    const s = this.spec, n = s.cyl.length / 3, e = 0.10, Rr = e * 7.0, wide = Rr * 0.62, gap = wide * 1.32, k = this.k = 9, span = this.span = n * gap;
    this.B = Rr * 0.62; this.D = Rr; this.H = 0; this.low = -Rr * 1.25; const x0 = -span / 2 + gap / 2;
    const scale = Math.min(0.80, 1.9 / span), S = (v) => v * scale; this.rotScale = scale;
    const house = []; for (let j = 0; j < 72; j++) { const t = j / 72 * Math.PI * 2; house.push([S(Rr * 1.03 * Math.sin(t) + e * Math.sin(3 * t)), S(Rr * 1.03 * Math.cos(t) + e * Math.cos(3 * t))]); }
    const outer = house.map(([a, b]) => [a * 1.13, b * 1.10]);
    const tri = []; for (let f = 0; f < 3; f++) for (let j = 0; j < 24; j++) { const a0 = f * 120 * RAD, u = j / 24, p = [Math.cos(a0), Math.sin(a0)], q = [Math.cos(a0 + 120 * RAD), Math.sin(a0 + 120 * RAD)], m = mix(p[0], q[0], u), o = mix(p[1], q[1], u), bulge = Math.sin(u * Math.PI) * 0.235 - 0.05 * Math.exp(-(((u - 0.5) / 0.17) ** 4)), d = [Math.cos(a0 + 60 * RAD), Math.sin(a0 + 60 * RAD)]; tri.push([S(Rr * 0.985 * (m + d[0] * bulge)), S(Rr * 0.985 * (o + d[1] * bulge))]); }
    const hm = this.mesh(new Geo().extrude(house, S(-wide / 2), S(wide / 2), false)), om = this.mesh(new Geo().extrude(outer, S(-wide / 2), S(wide / 2), true));
    const rg = new Geo().extrude(tri, S(-wide * 0.46), S(wide * 0.46)); rg.lathe([], 3);
    const ring = new Geo().lathe([[S(Rr * 0.30), -1], [S(Rr * 0.36), -1], [S(Rr * 0.36), 1], [S(Rr * 0.30), 1]], 40);
    rg.put(ring, frame([0, 0, 0], X, mul(Z, S(wide * 0.50)), Y)); const rm = this.mesh(rg);
    const spark = this.mesh(new Geo().lathe([[0, -1], [0.55, -0.8], [0.95, -0.3], [1, 0], [0.95, 0.3], [0.55, 0.8], [0, 1]], 16));
    const shaft = new Geo(); rod(shaft, [S(-span / 2 - gap * 0.2), 0, 0], [S(span / 2 + gap * 0.25), 0, 0], S(Rr * 0.13), 20);
    this.wankel = []; this.gas = []; this.port = []; this.pistons = []; this.place = [];
    for (let r = 0; r < n; r++) {
      const x = S(x0 + r * gap), phase = s.cyl.find((c) => c.num === r + 1).fire % 360, out = [(r - (n - 1) / 2) * 0.45, 0, 0];
      this.add(hm, frame([x, 0, 0], Z, Y, X), { layer: 'shell', out }); this.add(om, frame([x, 0, 0], Z, Y, X), { layer: 'shell', out });
      const it = this.add(rm, frame([x, 0, 0], Z, Y, X), { color: STEEL, rough: 0.3, out: [out[0] * 1.0, 0, 0], emit: [0, 0, 0] });
      const al = (270 - phase) * RAD; const c = [x, S(e) * Math.cos(al), S(e) * Math.sin(al)]; rod(shaft, add(c, [S(-wide * 0.42), 0, 0]), add(c, [S(wide * 0.42), 0, 0]), S(Rr * 0.26), 26);
      const glow = this.add(spark, frame([x, 0, S(-Rr * 0.72)], X, Y, Z), { layer: 'glow', color: [0, 0, 0], out, soft: 1 });
      this.wankel.push({ x, phase, it, glow, r });
      for (let f = 0; f < 1; f++) this.port.push({ p: [x, S(-Rr * 0.52), S(Rr * 0.80)], d: norm([0, -0.25, 1]), c: { i: r, ex: [0, 0, 1], u: Y, o: [x, 0, 0], side: 0 } });
      const a = [x, S(Rr * 0.52), S(Rr * 0.80)];
      this.add(this.mesh(new Geo().tube([[x, S(Rr * 1.28), S(Rr * 1.45)], [x, S(Rr * 0.95), S(Rr * 1.32)], a], S(Rr * 0.11), 12, 20)), frame([0, 0, 0], X, Y, Z), { color: COLD, wave: this.suck[r], cold: true, out: [0, 0.5, 0.2] });
    }
    this.add(this.mesh(new Geo().lathe([[0, S(-span * 0.45)], [S(Rr * 0.22), S(-span * 0.45)], [S(Rr * 0.22), S(span * 0.45)], [0, S(span * 0.45)]], 24)), frame([0, S(Rr * 1.40), S(Rr * 1.58)], Y, X, Z), { color: DARK, out: [0, 0.6, 0.2] });
    this.crank = this.add(this.mesh(shaft), frame([0, 0, 0], X, Y, Z), { color: STEEL, rough: 0.2, out: [0, 0, 0] });
    const fr = S(Rr * 0.95); const at = [S(span / 2 + gap * 0.18), 0, 0];
    this.fly = this.add(this.mesh(new Geo().lathe([[0, 0], [fr, 0], [fr, 0], [fr, S(0.10)], [fr, S(0.10)], [0, S(0.10)]], 44)), frame(at, Y, X, Z), { color: IRON, out: [0.35, 0, 0] }); this.fly.at = at;
    this.B *= scale; this.D *= scale; this.low *= scale; this.span *= scale;
  }

  // ---- the exhaust, rebuilt every time a part changes ---------------------------------------------------------
  exhaust(sections, parts) {
    for (const it of this.exhaustItems) { it.mesh.free(); this.meshes.splice(this.meshes.indexOf(it.mesh), 1); }
    this.items = this.items.filter((i) => !this.exhaustItems.includes(i)); this.exhaustItems = []; this.tips = []; this.wheels = []; this.line = [];
    const s = this.spec, B = this.B, first = this.items.length, metal = [ALLOY, TITAN, RUST][parts.metal] || ALLOY;
    const put = (g, o) => { const it = this.add(this.mesh(g), frame([0, 0, 0], X, Y, Z), o); this.exhaustItems.push(it); return it; };
    const radial = s.layout === 'radial', stacks = new Set(s.cyl.map((c) => c.bank)).size > 2;
    const span = this.span;
    if (stacks) {                                                                   // a stub for every cylinder
      for (const q of this.port) { const a = q.p, b = mad(a, q.d, B * 0.35), e = add(b, [B * 0.42, B * 0.02, q.d[2] * B * 0.12]); const it = put(new Geo().tube([a, b, e], (t) => B * mix(0.15, 0.13, t), 12, 18), { color: metal, wave: this.pulse[q.c.i], hot: [0, 0], out: mul(q.c.ex, 0.4) }); it.header = q.c.i; this.tips.push(this.flame(e, [0.9, 0.05, q.d[2] * 0.35], B * 0.13, q.c.i)); }
      return;
    }
    const dualSides = [...new Set(this.port.map((q) => (s.kind === 'rotary' ? 0 : s.cyl[q.c.i].bank)))];
    const drop = radial ? 0 : s.layout === 'flat' ? this.low - B * 0.15 : Math.max(this.low + B * 0.15, -B * 1.3);
    const maxSide = Math.max(...this.port.map((q) => Math.abs(q.p[2])));
    for (const bank of dualSides) {
      const mine = this.port.filter((q) => (s.kind === 'rotary' ? 0 : s.cyl[q.c.i].bank) === bank), many = dualSides.length > 1, sgn = many ? (mine[0].c.side ? 1 : -1) : 1;
      const reach = parts.manifold === 2 ? 1.35 : parts.manifold === 1 ? 1.12 : 1;
      const xs = mine.map((q) => q.p[0]), xm = Math.max(...xs), zc = radial ? 0 : sgn * (maxSide + B * (many ? 0.55 : 0.85)) * (s.layout === 'flat' ? 0.55 : 1);
      const cx = Math.min(radial ? span * 0.5 + B * 0.9 : xm + B * (mine.length === 1 ? 0.9 : 0.55) * reach, span / 2 + B * 1.1 * reach);
      const P0 = radial ? [cx, -(this.D + this.H) * 0.72, 0] : [cx, drop, zc];
      mine.forEach((q, j) => {
        const a = q.p, d = q.d, fan = (j - (mine.length - 1) / 2) * B * 0.17, h = s.cyl[q.c.i]?.header ?? 0.4;
        let pts;
        if (radial) { const w = q.c.u, ring = add(mul(w, (this.D + this.H * 0.4)), [B * 0.85, 0, 0]); pts = [a, mad(a, [1, 0, 0], B * 0.4), ring]; }
        else {
          const out = mad(a, d, B * 0.42), loop = parts.manifold === 1 ? (1 - j / Math.max(1, mine.length - 1)) * 0 + (j / Math.max(1, mine.length - 1)) * B * 0.55 : Math.max(0, h - 0.7) * B * 0.7;
          const down = [mix(a[0], cx, 0.30), mix(a[1], drop, 0.42) - loop * 0.2, mix(out[2], zc, 0.7) + sgn * (B * 0.10 + loop)];
          const near = [cx - B * 0.55 * reach, drop + B * 0.16 + Math.abs(fan) * 0.4, zc + fan * 0.8];
          pts = [a, out, down, near, [cx, drop + (j % 2 ? 1 : -1) * B * 0.05, zc + Math.sign(fan) * B * 0.05]];
        }
        const it = put(new Geo().tube(pts, () => B * (parts.manifold ? 0.145 : 0.135), 14, 44), { color: metal, rough: parts.manifold ? 0.25 : 0.55, wave: this.pulse[q.c.i], hot: [0, 0], out: mul(q.c.ex, 0.42) }); it.header = q.c.i;
        put(new Geo().put(new Geo().lathe([[0, 0], [B * 0.20, 0], [B * 0.20, 0], [B * 0.20, B * 0.06], [B * 0.20, B * 0.06], [0, B * 0.06]], 18), (() => { const x = norm(cross(Math.abs(d[1]) > 0.9 ? X : Y, d)); return frame(mad(a, d, -B * 0.03), x, d, cross(x, d)); })()), { color: STEEL, out: mul(q.c.ex, 0.36) });
      });
      if (radial) { const pts = []; const rr = this.D + this.H * 0.4; for (let j = 0; j <= 24; j++) { const a = (180 + 12 + j / 24 * 336) * RAD; pts.push([B * 0.85, Math.cos(a) * rr, Math.sin(a) * rr]); } put(new Geo().tube(pts, B * 0.16, 12, 80), { color: metal, hot: [0, 0] }); }
      this.run(put, sections, P0, zc, sgn, bank === dualSides[0] ? 0 : 1, metal, parts);
    }
    // X- or H-pipe between the two sides
    const n = this.line.length / 2;
    if (dualSides.length === 2 && this.crossAt >= 0 && this.line[this.crossAt]) {
      const a = this.line[this.crossAt].b, b = this.line[this.crossAt + n]?.b; if (b) put(new Geo().tube([a, [a[0] + B * 0.12, a[1], a[2] * 0.4], [b[0] + B * 0.12, b[1], b[2] * 0.4], b], B * 0.12, 12, 30), { color: metal, out: [0.3, -0.1, 0] });
    }
    for (const it of this.items.slice(first)) it.fresh = 1;
  }

  run(put, sections, p, zc, sgn, bankNo, metal, parts) {
    const B = this.B, unit = this.k * 0.5 * (this.spec.kind === 'rotary' ? 0.52 : 1) * 0.92;
    const weigh = (q) => (q.part === PART.Turbo ? 0.42 : 0.10 + 0.72 * Math.pow(q.len, 0.62)), sum = sections.reduce((t, q) => t + weigh(q), 0), total = clamp(sum * 0.52, 0.35, Math.max(0.6, Math.min(1.62, 2.12 - p[0])));
    let at = p; const chamber = sections.some((q) => q.part === PART.Chamber);
    const main = sections.find((q) => q.part === PART.Pipe || q.part === PART.Collector) || sections[0];
    // A truck's pipe and a scooter's are drawn at sizes that suit the picture; sections keep their proportions.
    const base = clamp(main.dia * unit, B * 0.15, B * 0.24) / main.dia, rad = (q) => clamp(q.dia * base, B * 0.07, B * 0.72);
    sections.forEach((q, j) => {
      const l = weigh(q) / sum * total, dir = [1, 0, 0], b = mad(at, dir, l), r = rad(q), prev = j ? rad(sections[j - 1]) : r, next = j + 1 < sections.length ? rad(sections[j + 1]) : r;
      const M = frame(at, Y, X, Z), wave = new Float32Array(8), o = { color: metal, wave, hot: [0, 0], out: [0.12 + j * 0.10, -0.05, sgn * 0.30], rough: 0.35 };
      let g = new Geo(), it;
      if (q.part === PART.Turbo) {
        this.turbo(put, at, l, B, sgn, j, metal);
      } else if (q.part === PART.Tip) {
        g.lathe([[prev * 0.95, 0], [r, l * 0.25], [r * 1.02, l], [r * 1.02, l], [r * 0.86, l], [r * 0.86, l], [r * 0.80, l * 0.3], [r * 0.80, l * 0.3], [0, l * 0.3]], 28);
        it = put(new Geo().put(g, M), { ...o, rough: 0.15, wave: null }); this.tips.push(this.flame(b, [1, 0, 0], r, bankNo));
      } else if (q.part === PART.Muffler || q.part === PART.Resonator || q.part === PART.Cat) {
        const e = Math.min(l * 0.22, r * 0.8), mr = q.part === PART.Muffler && r < prev ? r : r;
        g.lathe(mr <= prev * 1.05 ? [[mr, 0], [mr, l]] : [[Math.min(prev, r), 0], [r * 0.92, e * 0.7], [r, e], [r, e], [r, l - e], [r, l - e], [r * 0.92, l - e * 0.7], [Math.min(next, r), l]], 30);
        if (q.part === PART.Cat) for (let c = 0; c < 3; c++) g.put(new Geo().lathe([[r * 1.0, 0], [r * 1.05, 0], [r * 1.05, l * 0.05], [r * 1.0, l * 0.05]], 28), frame([0, l * (0.3 + c * 0.18), 0], X, Y, Z));
        it = put(new Geo().put(g, M), { ...o, color: q.part === PART.Cat ? RUST : q.part === PART.Muffler ? mix3(metal, [0.75, 0.76, 0.75], 0.3) : metal, rough: q.part === PART.Muffler ? 0.2 : 0.45 }); it.kind = q.part;
      } else if (chamber && q.part === PART.Chamber) {
        const mid = (a, c) => (a + c) / 2, nr = j + 1 < sections.length ? next : r; g.lathe([[j ? mid(prev, r) : r, 0], [r, l * 0.5], [mid(r, nr), l]], 30); it = put(new Geo().put(g, M), o);
      } else { g.lathe([[r, 0], [r, l]], 22); it = put(new Geo().put(g, M), o); }
      this.line.push({ q, a: at, b, r, it, wave, bank: bankNo, j }); at = b;
    });
  }

  turbo(put, at, l, B, sgn, j, metal) {
    const r = B * 0.62, c = add(at, [l * 0.5, r * 0.45, 0]), scroll = (sx) => { const g = new Geo(), pts = []; for (let i = 0; i <= 26; i++) { const a = -Math.PI / 2 + i / 26 * Math.PI * 1.9; pts.push([Math.cos(a) * r * 0.80, Math.sin(a) * r * 0.80, 0]); } g.tube(pts, (t) => r * mix(0.13, 0.30, t), 14, 60); g.tube([pts[26], add(pts[26], [-Math.sin(Math.PI * 1.4) * r * 0.5, Math.cos(Math.PI * 1.4) * r * 0.5, 0]), add(pts[26], [-Math.sin(Math.PI * 1.4) * r * 1.0, Math.cos(Math.PI * 1.4) * r * 0.9, 0])], r * 0.28, 14, 12); return g; };
    const hot = put(new Geo().put(scroll(), frame(add(c, [0, 0, -sgn * B * 0.30]), X, Y, Z)), { color: RUST, rough: 0.7, hot: [0, 0], out: [0.1, 0, sgn * 0.35] }); hot.turbine = true;
    put(new Geo().put(scroll(), frame(add(c, [0, 0, sgn * B * 0.34]), mul(X, -1), Y, mul(Z, -1))), { color: ALLOY, rough: 0.25, out: [0.1, 0, sgn * 0.75] });
    const g = new Geo().lathe([[0, -B * 0.28], [r * 0.12, -B * 0.26], [r * 0.16, 0], [r * 0.5, B * 0.16], [r * 0.5, B * 0.18], [0, B * 0.18]], 24);
    for (let i = 0; i < 9; i++) { const a = i / 9 * Math.PI * 2, d = [Math.cos(a), 0, Math.sin(a)], t = cross(Y, d); g.put(new Geo().box(r * 0.32, -B * 0.02, 0, r * 0.36, B * 0.30, B * 0.018), frame([0, 0, 0], norm(add(d, mul(t, 0.25))), Y, norm(sub(t, mul(d, 0.25))))); }
    const w = put(g, { color: STEEL, rough: 0.2, out: [0.1, 0, sgn * 0.95] }); w.at = add(c, [0, 0, sgn * B * 0.44]); w.sgn = sgn; this.wheels.push(w);
    put(rod(new Geo(), add(c, [0, 0, -sgn * B * 0.3]), add(c, [0, 0, sgn * B * 0.4]), B * 0.10, 14), { color: IRON, out: [0.1, 0, sgn * 0.5] });
  }

  flame(p, d, r, bank) {
    d = norm(d); const y = d, x = norm(cross(Math.abs(y[1]) > 0.9 ? X : Y, y)), z = cross(x, y), g = new Geo();
    for (let j = 0; j <= 1; j++) g.lathe([[r * (0.8 - j * 0.3), 0], [r * (1.15 - j * 0.45), 0.25], [r * (0.75 - j * 0.35), 0.62], [0.001, 1 - j * 0.3]], 14);
    const it = this.add(this.mesh(g), frame(p, x, y, z), { layer: 'glow', color: [0, 0, 0], soft: 2, hide: true }); this.exhaustItems.push(it);
    return { it, p, x, y, z, r, bank, life: 0, size: 0 };
  }

  // ---- motion ----------------------------------------------------------------------------------------------------
  // st: deg (crank), heat 0..1 of the headers, load 0..1, fuel 0..1, late 0..1, spool angle, explode, rock, pops[]
  update(st, dt) {
    const s = this.spec, cyc = s.kind === 'two-stroke' ? 360 : s.kind === 'rotary' ? 1080 : 720, e = st.explode, deg = st.deg;
    const flashOf = (ph) => (ph > -8 && ph < 75 ? Math.pow(Math.sin(clamp((ph + 8) / 83) * Math.PI), 0.7) * (ph < 20 ? 1 : 1 - (ph - 20) / 75) : 0);
    const turn = (it, a, at) => { const c = Math.cos(a), q = Math.sin(a); frame(at || it.at, [0, c, q], X, [0, -q, c], it.home); };
    const th = deg * RAD;
    for (const it of [this.fly, this.pulley]) if (it) turn(it, th);
    if (this.prop) turn(this.prop, th * s.propGear);
    if (this.crank) { const c = Math.cos(th), q = Math.sin(th); frame([0, 0, 0], X, [0, c, q], [0, -q, c], this.crank.home); }
    if (this.rotors) for (const it of this.rotors) { const a = th * 2.15 * it.dir, c = Math.cos(a), q = Math.sin(a); frame(it.at, [0, q, c], [0, c, -q], X, it.home); }
    const phase = (fire) => { let a = (deg - fire) % cyc; if (a < 0) a += cyc; return a; };

    if (s.kind === 'rotary') {
      const S = this.rotScale, ecc = 0.10 * S;
      for (const w of this.wankel) {
        const a = (270 + deg - w.phase) * RAD, spin = (90 + (deg - w.phase) / 3) * RAD, c = [w.x, ecc * Math.cos(a), ecc * Math.sin(a)], q = Math.cos(spin), n = Math.sin(spin);
        frame(c, [0, q, n], [0, -n, q], X, w.it.home); frame(c, [0, q, n], [0, n, -q].map((v) => -v), [1, 0, 0], w.it.home);
        let f = 0, ex = 0; for (let k = 0; k < 3; k++) { const p = phase(w.phase + k * 360) * 2 / 3, ph = p > 360 ? p - 720 : p; f = Math.max(f, flashOf(ph)); if (p > s.evo && p < s.evc) ex = Math.max(ex, 1); this.shape(this.pulse[w.r], p, s.evo, s.evc, st, k > 0); }
        f *= st.fuel * (0.35 + 0.65 * st.load); this.flash[w.r] = f; const r = 0.27 * S; frame([w.x, 0, -0.60 * S], mul(X, 0.18 * S), mul(Y, r * (1.0 + f * 0.4)), mul(Z, 0.09 * S * (1 + f)), w.glow.home); w.glow.color = mul(heat(0.55 + 0.45 * f), f * 1.1);
      }
    } else {
      const { R, LL } = this.geom, B = this.B;
      for (const p of this.pistons) {
        const c = p.c, a = phase(c.fire), t = a * RAD, d = R * Math.cos(t) + Math.sqrt(LL * LL - R * R * Math.sin(t) ** 2), pinA = (c.pin + deg) * RAD, pin = add(c.o, [0, R * Math.cos(pinA), R * Math.sin(pinA)]), wrist = mad(c.o, c.u, d);
        const y = norm(sub(wrist, pin)); frame(pin, X, y, cross(X, y), p.rod.home); frame(mad(wrist, c.u, B * 0.24), X, c.u, c.w, p.piston.home);
        const ph = cyc === 360 ? (a > 180 ? a - 360 : a) : a > 360 ? a - 720 : a, live = st.glow ? st.glow[c.i] : null;
        const f = (live !== null ? live : flashOf(ph) * st.fuel) * (0.30 + 0.70 * st.load); this.flash[c.i] = f;
        const g = this.gas[c.i], crown = d + B * 0.24, roof = this.D, h = Math.max(B * 0.05, roof - crown);
        frame(mad(c.o, c.u, crown + h / 2), mul(X, B * 0.44), mul(c.u, h * 0.62 + B * 0.02), mul(c.w, B * 0.44), g.glow.home); g.glow.color = mul(heat(0.50 + 0.48 * f), f * 0.95); g.glow.hide = f < 0.01;
        p.piston.emit = mul(heat(0.45 + 0.4 * f), f * 0.55); g.plug.emit = !s.diesel && ph > -14 && ph < 26 && st.fuel > 0.05 ? [0.55, 0.66, 0.85] : [0, 0, 0];
        this.shape(this.pulse[c.i], a, cyc === 360 ? s.evo : s.evo, cyc === 360 ? 360 - s.evo : s.evc, st);
        const sp = this.suck[c.i], io = cyc === 360 ? 200 : s.ivo - 10, ic = cyc === 360 ? 330 : s.ivc + 30, u = (a - io) / (ic - io); for (let k = 0; k < 8; k++) { const q = u * 1.7 - 0.3 - k / 8; sp[k] = u > 0 && u < 1 ? Math.exp(-q * q * 22) * (0.25 + 0.75 * st.load) : 0; }
      }
      if (this.valves) for (const v of this.valves) {
        const a = phase(v.c.fire), o = v.e ? s.evo : s.ivo, c = v.e ? s.evc : s.ivc, u = (a - o) / (c - o), lift = u > 0 && u < 1 ? Math.sin(Math.PI * u) ** 2 * this.B * 0.16 : 0;
        frame(mad(v.seat, v.up, -lift), X, v.up, v.z, v.v.home); if (v.sp) frame(mad(v.seat, v.up, -lift * 0.5), X, mul(v.up, 1), v.z, v.sp.home);
        const mid = (o + c) / 2, q = (a - mid) / 2 * RAD, dir = mul(v.up, -1), cs = Math.cos(q), sn = Math.sin(q), y = add(mul(dir, cs), mul(v.z, sn)), x = cross(y, X); frame(v.top, x, y, X, v.cam.home);
      }
    }
    for (const w of this.wheels || []) { const c = Math.cos(st.spool), q = Math.sin(st.spool); frame(w.at, [c, q, 0], [0, 0, -w.sgn], [-q, c, 0], w.home); }

    // heat and pressure in the pipes
    const H = st.heat;
    for (const it of this.exhaustItems) {
      if (it.header !== undefined) it.hot = [H * 0.78, H * 0.62]; else if (it.turbine) it.hot = [H * 0.70, H * 0.70]; else if (it.hot && !it.line) it.hot = [H * 0.35, H * 0.35];
      if (it.fresh > 0) it.fresh = Math.max(0, it.fresh - dt * 2.2);
    }
    this.line?.forEach((l, i) => {
      const f = l.j / Math.max(1, this.line.length / (l.bank || this.line.at(-1).bank ? 2 : 1)); if (l.it) { const base = l.q.part === PART.Cat ? 0.66 : 0.55 - f * 0.55; l.it.hot = [H * Math.max(0, base), H * Math.max(0, base - 0.06)]; }
      if (st.pipe) { const o = (l.bank * 12 + l.j) * 4; for (let k = 0; k < 8; k++) l.wave[k] = st.pipe[o + (k >> 1)] * 3.4; }
      else for (let k = 0; k < 8; k++) l.wave[k] = this.follow(l, k, st);
    });
    for (const t of this.tips) {
      t.life = Math.max(0, t.life - dt * 9); const p = t.life; t.it.hide = p <= 0; if (p > 0) { const l = t.size * (0.45 + 0.55 * p) * (0.85 + 0.3 * Math.random()), w = 0.7 + 0.5 * p; frame(t.p, mul(t.x, w), mul(t.y, l), mul(t.z, w), t.it.home); t.it.color = mul(heat(0.45 + 0.5 * p), 0.9 * p); }
    }
    // take it apart, rock it on its mounts, drop new parts in
    const cr = Math.cos(st.rock), sr = Math.sin(st.rock);
    for (const it of this.items) {
      const h = it.home, m = it.m; m.set(h); const f = it.fresh ? smooth(it.fresh) : 0;
      m[12] += it.out[0] * e + f * 0.25; m[13] += it.out[1] * e - f * 0.30; m[14] += it.out[2] * e + f * (it.out[2] > 0 ? 0.4 : 0.1);
      if (st.rock) for (let c = 0; c < 4; c++) { const y = m[c * 4 + 1], z = m[c * 4 + 2]; m[c * 4 + 1] = y * cr - z * sr; m[c * 4 + 2] = y * sr + z * cr; }
    }
  }
  // A pulse leaving the port and running down its header, timed from the exhaust valve.
  shape(w, a, o, c, st, more) {
    const u = (a - o) / (c - o) * 1.25; if (!more) w.fill(0); if (u < 0 || u > 1.5) return;
    for (let k = 0; k < 8; k++) { const q = u * 1.25 - 0.1 - k / 8; w[k] = Math.max(w[k], Math.exp(-q * q * 26) * (0.18 + 0.95 * st.load) * Math.max(st.fuel, 0.15) + (q > 0 && q < 0.8 ? st.late * 0.5 * Math.random() : 0)); }
  }
  // Further down, the pulses of one bank follow one another.
  follow(l, k, st) {
    let y = 0; const s = this.spec, cyc = s.kind === 'two-stroke' ? 360 : s.kind === 'rotary' ? 1080 : 720, f = (l.j + (k + 0.5) / 8) * 0.55 / Math.max(3, this.line.length);
    for (const c of s.cyl) { if (s.kind !== 'rotary' && this.line.at(-1).bank && (c.side ? 1 : 0) !== l.bank && !l.q.joined) continue; let a = ((st.deg - c.fire) % cyc + cyc) % cyc / cyc - s.evo / 720 - 0.20 - f; a -= Math.floor(a); if (a > 0.5) a -= 1; y += Math.exp(-a * a * 900); }
    return y * (0.10 + 0.60 * st.load) * Math.max(st.fuel, 0.1) * (1 - l.j * 0.06);
  }
  pop(bank, size) { for (const t of this.tips) if (t.bank === bank || this.tips.length === 1 || (this.tips.length === 2 && Math.random() < 0.5)) { t.life = 1; t.size = Math.max(0.12, size) * 0.42; } }
}
