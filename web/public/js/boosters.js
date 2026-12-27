// PROTOTYPE. A turbo and a Roots supercharger as they are built, part by part. Lengths are millimeters times k, so every part keeps its real size next to the bore.
// Turbo: measured from the middle of the turbine's scroll, x along the shaft toward the exhaust. Reference: BorgWarner K03, 51 mm compressor wheel. Supercharger: Eaton M45.
import { Geo } from './gl.js';
import { add, cross, dot, frame, len, mad, mix, mul, norm, sub } from './math.js';
const TAU = Math.PI * 2, X = [1, 0, 0], Y = [0, 1, 0], Z = [0, 0, 1];

// ---- blades -------------------------------------------------------------------------------------------------------------------
// One blade between two curves, hub and tip, each t => [radius, height], t from 0 where the gas comes in to 1 where it leaves. turn: t => how far round the
// axle the blade has come there. Both faces, and the edge round them. The normals come from the surface, so that few triangles read as one curved sheet.
export function blade(g, hub, tip, turn, at, thick, M = 9, K = 2, from = 0) {
  const spot = (t, s) => { const a = hub(t), b = tip(t), r = mix(a[0], b[0], s), y = mix(a[1], b[1], s), f = at + turn(t); return [r * Math.cos(f), y, r * Math.sin(f)]; };
  const e = 1e-3, side = (t, s) => { const u = sub(spot(Math.min(1, t + e), s), spot(Math.max(0, t - e), s)), v = sub(spot(t, 1), spot(t, 0)); return norm(cross(u, v)); }, P = [], N = [];
  for (let i = 0; i <= M; i++) for (let j = 0; j <= K; j++) { const t = mix(from, 1, i / M), s = j / K; P.push(spot(t, s)); N.push(side(t, s)); }
  const w = (i, j) => thick * (1 - 0.45 * j / K) * (i === 0 || i === M ? 0.45 : 1) / 2, id = (i, j) => i * (K + 1) + j, p = (i, j, q) => mad(P[id(i, j)], N[id(i, j)], q * w(i, j));
  for (const q of [1, -1]) { const b = g.count; for (let i = 0; i <= M; i++) for (let j = 0; j <= K; j++) g.vert(p(i, j, q), mul(N[id(i, j)], q)); for (let i = 0; i < M; i++) for (let j = 0; j < K; j++) { const a = b + id(i, j), c = b + id(i + 1, j); g.i.push(a, a + 1, c, c, a + 1, c + 1); } }
  const rim = [...Array.from({ length: K + 1 }, (_, j) => [0, j]), ...Array.from({ length: M }, (_, i) => [i + 1, K]), ...Array.from({ length: K }, (_, j) => [M, K - 1 - j]), ...Array.from({ length: M - 1 }, (_, i) => [M - 1 - i, 0])];
  rim.forEach(([i, j], k) => { const [i2, j2] = rim[(k + 1) % rim.length], a = p(i, j, 1), b = p(i, j, -1), c = p(i2, j2, 1), d = p(i2, j2, -1), n = norm(cross(sub(c, a), sub(b, a))), q = g.count; for (const v of [a, b, c, d]) g.vert(v, n); g.i.push(q, q + 1, q + 2, q + 2, q + 1, q + 3); });
}
// From the axle's direction to straight out, or part of the way: a quarter of an ellipse from [r0, y0] to [r1, y1]. p > 2 makes it squarer.
const quarter = ([r0, y0], [r1, y1], p = 2) => (t) => { const a = t * Math.PI / 2; return [r1 - (r1 - r0) * Math.cos(a) ** (2 / p), y0 + (y1 - y0) * Math.sin(a) ** (2 / p)]; };

// The nose along y, the back of the disc at 0. way: 1 or -1, which way round it turns, seen as the way from x to z. 6 full blades and 6 short ones.
export function compressorWheel(k, way) {
  const R = 25.5 * k, g = new Geo(), hub = quarter([6.2 * k, 19.5 * k], [R, 1.3 * k]), tip = quarter([19.2 * k, 18.5 * k], [R, 5.6 * k], 2.3), nose = [];
  for (let j = 0; j <= 9; j++) nose.push(hub(j / 9)); g.lathe([[0, 28 * k], [2.4 * k, 28 * k], [2.4 * k, 28 * k], [2.4 * k, 25 * k], [4.6 * k, 25 * k], [4.6 * k, 25 * k], [4.6 * k, 20.5 * k], [6.2 * k, 19.5 * k]], 6).lathe([...nose, [R, 1.3 * k], [R, 0], [R, 0], [0, 0]], 36);
  const turn = (t) => -way * (0.55 * (1 - (1 - t) ** 4) + 0.40 * t * t);                   // 60 degrees against the shaft where it bites the air, swept back 38 where it lets go
  for (let j = 0; j < 6; j++) { blade(g, hub, tip, turn, j * TAU / 6, 1.15 * k); blade(g, hub, tip, turn, (j + 0.5) * TAU / 6, 1.0 * k, 7, 2, 0.32); }
  return g;
}
// The turbine's: 11 thick blades, straight where the gas comes in at the rim, bent back where it leaves along the axle. The disc is cut away between them.
export function turbineWheel(k, way) {
  const R = 22.5 * k, g = new Geo(), hub = (t) => quarter([6.5 * k, 20 * k], [R * 0.97, 1.6 * k], 2.1)(1 - t), tip = (t) => { const [r, y] = quarter([19.6 * k, 19 * k], [R, 8.4 * k], 2.4)(1 - t); return [r, y]; }, line = [];
  for (let j = 0; j <= 8; j++) { const q = hub(j / 8); if (q[0] < R * 0.80) line.push(q); }
  g.lathe([[0, 0], [R * 0.70, 0], [R * 0.80, 1 * k], ...line, [6.5 * k, 20 * k], [5.2 * k, 21.5 * k]], 33).lathe([[5.2 * k, 21.5 * k], [5.2 * k, 21.5 * k], [5.2 * k, 25 * k], [5.2 * k, 25 * k], [0, 25 * k]], 6);
  const turn = (t) => -way * 0.78 * t ** 2.6; for (let j = 0; j < 11; j++) blade(g, hub, tip, turn, j * TAU / 11, 1.9 * k, 8, 2);
  return g;
}

// ---- a scroll: its section grows evenly with the way round, and lies against the same circle r0 all the way. e1, e2: across the axle; its neck stands at e1 and leaves along e2.
export function scroll(g, c, e1, e2, r0, big, neck, wide = 1.12, seg = 16, steps = 60) {
  const pts = [], rad = [], n = 30, a0 = 24 * Math.PI / 180, at = (r, a) => add(c, add(mul(e1, Math.cos(a) * r), mul(e2, Math.sin(a) * r)));
  for (let j = 0; j <= n; j++) { const a = mix(a0, TAU, j / n), q = big * Math.sqrt(a / TAU); pts.push(at(r0 + q * 0.94, a)); rad.push(q); }
  const end = pts.at(-1); for (const f of [0.35, 0.7, 1]) { pts.push(mad(end, e2, neck * f)); rad.push(big * mix(1, wide, f)); }
  g.tube(pts, (t) => { const f = Math.min(pts.length - 1.001, t * (pts.length - 1)), i = Math.floor(f); return mix(rad[i], rad[i + 1], f - i); }, seg, steps); return { end: pts.at(-1), r: rad.at(-1), pts };
}

// ---- the whole turbo --------------------------------------------------------------------------------------------------------------
// up: where the exhaust comes from, out: away from the engine; the exhaust comes down on the side toward the engine unless near is false.
// The air leaves along blow. Wheel and scrolls have to turn the same way, so its neck stands on the side that this gives.
export function buildTurbo(k, c, up, out, { blow = up, can = 0.55 } = {}) {
  const v = (x) => x * k, along = (g, prof, seg, sweep) => g.put(new Geo().lathe(prof.map(([r, x]) => [v(r), v(x)]), seg, sweep), frame(c, up, X, out)), sense = Math.sign(dot(cross(out, up), X)), away = mul(cross(blow, X), sense);      // sense: which way about +x everything turns
  const parts = {}, at = (x) => mad(c, X, v(x));
  // turbine housing: scroll, the throat round the wheel, the flange with the outlet
  const hot = new Geo(), hs = scroll(hot, c, mul(out, -1), up, v(25), v(15.5), v(24), 1.08);
  along(hot, [[24, -9], [40, -9], [40, -9], [40, -5], [40, -5], [31, -4], [31, -4], [31, 8], [27, 16], [26, 27], [35, 28], [35, 28], [35, 34], [35, 34], [24, 34], [24, 34], [23, 22], [20.4, 16], [20.4, 9.5], [23.4, 4.5], [27, 4.5]], 32);
  for (let j = 0; j < 4; j++) { const a = (j + 0.5) * TAU / 4, d = add(mul(up, Math.cos(a)), mul(out, Math.sin(a))); hot.put(new Geo().lathe([[0, 0], [v(4), 0], [v(4), 0], [v(4), v(4)], [v(4), v(4)], [0, v(4)]], 6), frame(mad(at(24), d, v(30.5)), up, X, out)); }
  parts.turbine = { g: hot, mat: 'iron', dx: 58 };
  parts.turbineWheel = { g: turbineWheel(k, -sense), at: at(-4.5), nose: X, mat: 'super', dx: 26, sense };
  // the wastegate: a flap over a hole beside the wheel, its lever, and the can that pulls it
  const ga = add(mul(up, -0.55), mul(out, 0.835)), gate = new Geo(), hole = mad(at(20), ga, v(29));
  // center housing: hot flange, waist with an oil and a water port, cold flange
  const core = new Geo(); along(core, [[7.5, -10], [32, -10], [32, -10], [32, -14], [32, -14], [23, -15], [21, -19], [21, -31], [25, -38], [36, -40], [36, -40], [36, -45], [36, -45], [7.5, -45]], 32);
  for (const [d, x, r] of [[norm(add(mul(up, 0.45), out)), -26, 7], [mul(up, -1), -26, 8.5], [norm(add(mul(up, -0.6), out)), -26, 6.5]]) core.put(new Geo().lathe([[0, 0], [v(r), 0], [v(r), v(27)], [v(r), v(27)], [v(r * 1.35), v(27)], [v(r * 1.35), v(27)], [v(r * 1.35), v(31)], [v(r * 1.35), v(31)], [0, v(31)]], 12), frame(at(x), X, d, cross(X, d)));
  parts.core = { g: core, mat: 'iron', dx: 0 };
  parts.shaft = { g: new Geo().put(new Geo().lathe([[0, v(-52)], [v(3), v(-52)], [v(3), v(-46)], [v(5.5), v(-46)], [v(5.5), v(-9)], [v(7), v(-9)], [v(7), v(-4.5)], [0, v(-4.5)]], 14), frame(c, up, X, out)), mat: 'steel', dx: 0 };
  // compressor: a plate behind the wheel, and the cover with its scroll
  parts.backplate = { g: along(new Geo(), [[7, -45.5], [46, -45.5], [46, -45.5], [46, -49], [46, -49], [27, -49], [27, -48.4], [7, -48.4]], 32), mat: 'alloy', dx: -22 };
  parts.wheel = { g: compressorWheel(k, sense), at: at(-49.4), nose: mul(X, -1), mat: 'bright', dx: -46, sense };
  const cold = new Geo(), cc = at(-60), cs = scroll(cold, cc, away, blow, v(35), v(15.5), v(34), 1.15);
  along(cold, [[49, -49.2], [51, -49.2], [51, -49.2], [51, -54], [51, -54], [40, -55]], 36); along(cold, [[36, -55.6], [27, -55.6], [21.5, -58], [19.9, -64], [19.9, -70], [22, -96], [22, -96], [25.5, -96], [25.5, -96], [27, -94], [25.5, -91], [24.5, -78], [27, -73], [36, -70]], 32);
  parts.compressor = { g: cold, mat: 'alloy', dx: -84 };
  // the diverter valve stands on the cover, between the scroll and the inlet
  const dv = norm(add(mul(away, -0.62), mul(blow, -0.78))), dp = mad(at(-68), dv, v(46)); const div = new Geo().put(new Geo().lathe([[0, 0], [v(17), 0], [v(17), 0], [v(17), v(5)], [v(17), v(5)], [v(13.5), v(6)], [v(13.5), v(30)], [v(11), v(33)], [v(11), v(33)], [0, v(33)]], 20), frame(dp, up, mul(X, -1), out));
  for (const q of [-1, 1]) div.put(new Geo().lathe([[0, 0], [v(4), 0], [v(4), 0], [v(4), v(8)], [v(4), v(8)], [0, v(8)]], 8), frame(mad(dp, cross(dv, X), v(18) * q), up, mul(X, -1), out)); parts.diverter = { g: div, mat: 'dark', dx: -112 };
  // actuator can beside the compressor, rod along the shaft to the lever
  const ad = norm(add(mul(out, 0.80), mul(blow, can))), rr = v(72), ap = mad(at(-62), ad, rr + v(6)), rodEnd = mad(at(20), ad, rr - v(20)), act = new Geo().put(new Geo().lathe([[0, v(-18)], [v(13), v(-18)], [v(18), v(-14)], [v(18), v(-3)], [v(20.5), v(-2)], [v(20.5), v(1.5)], [v(18), v(3)], [v(15), v(9)], [v(5), v(12)], [v(5), v(18)], [0, v(18)]], 24), frame(ap, up, X, out));
  act.pipe([mad(ap, X, v(18)), mad(ap, X, v(40)), rodEnd], v(2.6), v(12), 8); parts.actuator = { g: act, mat: 'steel', dx: -40, side: ad };
  const pivot = mad(at(20), ad, v(29)); gate.put(new Geo().lathe([[0, 0], [v(3.6), 0], [v(3.6), 0], [v(3.6), v(16)], [v(3.6), v(16)], [0, v(16)]], 10), frame(pivot, X, ad, cross(X, ad))); gate.pipe([mad(pivot, ad, v(15)), mad(rodEnd, ad, v(-1))], v(3.2), v(5), 8); parts.gate = { g: gate, mat: 'steel', dx: 58 };
  const helix = (turns, r0, r1, x0, x1, a1, e1, e2, n = 24) => Array.from({ length: n + 1 }, (_, j) => { const f = j / n, a = a1 + turns * TAU * f, r = mix(r0, r1, f); return add(at(mix(x0, x1, f)), add(mul(e1, Math.cos(a) * v(r)), mul(e2, Math.sin(a) * v(r)))); });
  return { parts, inlet: hs.end, inletR: hs.r, outlet: at(34), mouth: at(-96), out: cs.end, outR: cs.r, sense, away, flow: { air: [at(-120), at(-80), at(-70), ...helix(0.35, 13, 33, -66, -52, 0, away, blow, 8), ...cs.pts], gas: [...[...hs.pts].reverse(), ...helix(0.5, 23, 13, 0, 14, 0, mul(out, -1), mul(up, -1), 10), at(30), at(70)] } };
}

// ---- rotors that mesh ---------------------------------------------------------------------------------------------------------------
// A tip that is part of a circle, and the hollow it cuts into the rotor it rolls on. n lobes on a pitch circle a, tips at R; the other has m on b.
// half: how much of its pitch circle a lobe takes, as an angle to each side. Gives [the lobe, the hollow it cuts], each from middle to edge.
function cutBy(a, R, half, b, steps) {
  const e = Math.min(a * 0.999, (R * R - a * a) / (2 * (R - a * Math.cos(half)))), q = R - e, end = Math.atan2(a * Math.sin(half), a * Math.cos(half) - e), lobe = [], hollow = [];
  for (let j = 0; j <= steps; j++) {
    const f = end * j / steps, d = [Math.cos(f), Math.sin(f)], p = [e + d[0] * q, d[1] * q], h = e * d[0], w = Math.sqrt(Math.max(0, h * h - e * e + a * a)), s = Math.abs(-h + w - q) < Math.abs(-h - w - q) || f < Math.PI / 2 ? -h + w : -h - w, on = [e + d[0] * s, d[1] * s], psi = Math.atan2(on[1], on[0]);
    const c = Math.cos(-psi), z = Math.sin(-psi), x = p[0] * c - p[1] * z - (a + b), y = p[0] * z + p[1] * c, t = -psi * a / b, u = Math.cos(t), o = Math.sin(t), X_ = -x, Y_ = y; lobe.push(p); hollow.push([X_ * u + Y_ * o, -X_ * o + Y_ * u]);
  }
  return [lobe, hollow];
}
// The outline of a rotor with lobes of its own and hollows cut by its twin. slack: the gap between them, halved.
export function rootsRotor(n, a, R, slack, steps = 6) {
  const step = Math.PI / n, [lobe, hollow] = cutBy(a, R, step / 2, a, steps), out = [], put = (p, turn, flip) => { const y = flip ? -p[1] : p[1], c = Math.cos(turn), s = Math.sin(turn), r = Math.hypot(p[0], y), m = (r - slack) / r; out.push([(p[0] * c - y * s) * m, (p[0] * s + y * c) * m]); };
  for (let k = 0; k < n; k++) { const t = k * step * 2; for (let j = steps; j > 0; j--) put(lobe[j], t, true); for (let j = 0; j < steps; j++) put(lobe[j], t, false); for (let j = steps; j > 0; j--) put(hollow[j], t + step, true); for (let j = 0; j < steps; j++) put(hollow[j], t + step, false); }
  return out;
}
// A screw's pair: n round lobes on the male, m hollows on the female, whose tips lie on its pitch circle.
export function screwPair(n, m, middle, R, slack, steps = 7) {
  const a = middle * n / (n + m), b = middle * m / (n + m), half = Math.PI / n * 0.90, [lobe, hollow] = cutBy(a, R, half, b, steps), turn = (p, t, flip) => { const y = flip ? -p[1] : p[1], c = Math.cos(t), s = Math.sin(t), r = Math.hypot(p[0], y), q = (r - slack) / r; return [(p[0] * c - y * s) * q, (p[0] * s + y * c) * q]; }, all = (l, k) => { const o = []; for (let j = 0; j < k; j++) { const t = j * TAU / k; for (let i = steps; i > 0; i--) o.push(turn(l[i], t, true)); for (let i = 0; i <= steps; i++) o.push(turn(l[i], t, false)); } return o; };
  return [all(lobe, n), all(hollow, m)];
}
// An outline pushed along z that turns by twist on the way, with normals that round its corners off. A hole of radius r stays clear for its axle.
export function twisted(g, pts, z0, z1, twist, slices = 12) {
  const n = pts.length, m = pts.map((_, k) => { const a = pts[(k + n - 1) % n], b = pts[(k + 1) % n]; return norm([b[1] - a[1], a[0] - b[0], 0]); }), b = g.count, rate = twist / (z1 - z0);
  for (let j = 0; j <= slices; j++) { const f = j / slices, z = mix(z0, z1, f), t = twist * f, c = Math.cos(t), s = Math.sin(t); for (let k = 0; k <= n; k++) { const p = pts[k % n], q = m[k % n]; g.vert([p[0] * c - p[1] * s, p[0] * s + p[1] * c, z], norm([q[0] * c - q[1] * s, q[0] * s + q[1] * c, -rate * (p[0] * q[1] - p[1] * q[0])]), f); } }
  for (let j = 0; j < slices; j++) for (let k = 0; k < n; k++) { const q = b + j * (n + 1) + k; g.i.push(q, q + 1, q + n + 1, q + n + 1, q + 1, q + n + 2); }
  for (const [z, d, t] of [[z0, -1, 0], [z1, 1, twist]]) { const c = Math.cos(t), s = Math.sin(t), q = g.vert([0, 0, z], [0, 0, d]); for (const p of pts) g.vert([p[0] * c - p[1] * s, p[0] * s + p[1] * c, z], [0, 0, d]); for (let k = 0; k < n; k++) g.i.push(q, q + 1 + k, q + 1 + (k + 1) % n); }
  return g;
}

// ---- the whole supercharger -----------------------------------------------------------------------------------------------------------
// Local: z along the rotors, its pulley at -z; the two axles at x = a (driven) and x = -a; the air comes in at +z and goes out at +y. All in mm times k.
export const roundTwo = (a, r, n = 20) => { const o = []; for (const q of [1, -1]) for (let j = 0; j <= n / 2; j++) { const t = -Math.PI / 2 * q + j / (n / 2) * Math.PI + (q < 0 ? 0 : 0); o.push([q * a + Math.cos(t + (q < 0 ? 0 : 0)) * r * 1, Math.sin(t) * r]); } return o; };
export function buildRoots(k, { D = 82, L = 121, pulley = 65.5, snout = 78, lobes = 3 } = {}) {
  const v = (x) => x * k, R = D / 2, a = R / 1.5, parts = {}, h = L / 2, wall = 5, tw = Math.PI / lobes, mate = Math.PI * (1 + 1 / lobes);          // the hollow that faces the other rotor's lobe
  const ring = (r, n = 17) => { const o = []; for (let j = 0; j < n * 2; j++) { const t = (j < n ? j : j - 1) / (n - 1) * Math.PI - Math.PI / 2; o.push([v((j < n ? a : -a) + Math.cos(t) * r), v(Math.sin(t) * r)]); } return o; }, slab = (g, r, z0, z1, caps = true) => g.extrude(ring(r), v(z0), v(z1), caps);
  const line = rootsRotor(lobes, v(a), v(R), v(0.25)), bar = (g, x, prof, seg = 24) => g.put(new Geo().lathe(prof.map(([r, z]) => [v(r), v(z)]), seg), frame([v(x), 0, 0], X, Z, [0, -1, 0]));
  for (const q of [-1, 1]) parts[q < 0 ? 'lobe' : 'lobe2'] = { g: bar(twisted(new Geo(), line.map(([x, y]) => (q < 0 ? [x, y] : [x * Math.cos(mate) - y * Math.sin(mate), x * Math.sin(mate) + y * Math.cos(mate)])), v(-h), v(h), q * tw), 0, [[0, h], [8.5, h], [8.5, h + 12], [8.5, h + 12], [0, h + 12]], 14), x: v(q * a), turn: q, mat: 'bright', dz: 0, dx: q * 0.45 };
  // the case: a wall, ribs round it, and the outlet, a triangle that is wide at the pulley's end and follows the twist to a point
  const box = new Geo().band(ring(R + wall), ring(R + 0.7), v(-h - 1), v(h + 1)); for (let j = 0; j < 5; j++) box.band(ring(R + wall + 4), ring(R + wall - 0.5), v(mix(-h, h, j / 4) - 2), v(mix(-h, h, j / 4) + 2));
  const tri = (e) => [[-31 - e, -h + 4 - e], [31 + e, -h + 4 - e], [4 + e * 0.6, h - 16 + e], [-4 - e * 0.6, h - 16 + e]].map(([x, z]) => [v(x), v(-z)]).reverse(); box.put(new Geo().band(tri(8), tri(0), v(R - 6), v(R + wall + 9)), frame([0, 0, 0], X, mul(Z, -1), Y)); parts.blower = { g: box, mat: 'alloy', shell: true, dz: 0, dy: -1 };
  // the two gears that keep the rotors apart, in their own oil, under a cover that carries the snout
  const teeth = 30, cog = (x, turn) => { const o = []; for (let j = 0; j < teeth; j++) for (const [e, r] of [[-0.32, -1.15], [-0.14, 0.92], [0.14, 0.92], [0.32, -1.15]]) { const t = (j + e + turn) * TAU / teeth, q = v(a + r * 2 * a / teeth); o.push([Math.cos(t) * q, Math.sin(t) * q]); } return bar(new Geo().extrude(o, v(-h - 20), v(-h - 8)), 0, [[0, -h - 24], [11, -h - 24], [11, -h - 24], [11, -h], [11, -h], [0, -h]], 16); };
  parts.gearA = { g: cog(0, 0), x: v(-a), turn: -1, mat: 'steel', dz: -45 }; parts.gearB = { g: cog(0, 0.5), x: v(a), turn: 1, mat: 'brass', dz: -45 };
  const nose = slab(slab(new Geo(), R + wall, -h - 7, -h - 2), R + 2, -h - 28, -h - 7), tail = -h - 28 - snout; bar(nose, a, [[30, -h - 28], [24, -h - 40], [19, tail + 14], [19, tail], [19, tail], [0, tail]], 24); parts.gearcase = { g: nose, mat: 'alloy', shell: true, dz: -80 };
  const pr = pulley / 2, wheel = [[0, tail - 4], [8, tail - 4], [8, tail - 26], [pr - 7, tail - 26], [pr - 7, tail - 26], [pr - 7, tail - 29], [pr, tail - 29]]; for (let j = 0; j < 6; j++) wheel.push([pr, tail - 27 + j * 3.56], [pr - 2.6, tail - 25.2 + j * 3.56]); wheel.push([pr, tail - 5], [pr, tail - 3], [pr, tail - 3], [0, tail - 3]); parts.snout = { g: bar(bar(new Geo(), 0, wheel, 32), 0, [[6.5, tail - 4], [6.5, -h - 24]], 12), x: v(a), turn: 1, mat: 'iron', dz: -125 };
  // behind: the plate with the bearings, the elbow the air comes through, and the bypass with its can
  const back = slab(new Geo(), R + wall, h + 2, h + 8); slab(back, R - 6, h + 8, h + 34); bar(back, 0, [[30, h + 34], [30, h + 40], [30, h + 40], [38, h + 40], [38, h + 40], [38, h + 45], [38, h + 45], [27, h + 45], [27, h + 45], [27, h + 34]], 28); parts.inlet = { g: back, mat: 'alloy', shell: true, dz: 60 };
  const by = new Geo().pipe([[v(a * 0.6), v(R - 8), v(h + 21)], [v(a * 0.6), v(R + 27), v(h + 21)], [v(a * 0.6), v(R + 27), v(-6)], [v(a * 0.6), v(R + 9), v(-6)]], v(13), v(17), 14); by.put(new Geo().lathe([[0, v(20)], [v(3), v(20)], [v(3), v(20)], [v(3), v(30)], [v(20), v(31)], [v(20), v(38)], [v(23), v(39)], [v(23), v(41)], [v(20), v(42)], [v(16), v(52)], [0, v(53)]], 20), frame([v(a * 0.6), v(R + 27), v(h * 0.35)], Z, X, Y)); parts.bypass = { g: by, mat: 'alloy', dz: 20, dy: 1.1 };
  return { parts, a: v(a), R: v(R), mouth: [0, 0, v(h + 45)], outlet: [0, v(R + wall + 9), v(-h + 22)], pulley: [v(a), 0, v(tail - 15)], pulleyR: v(pr), flow: Object.fromEntries([['left', -1], ['right', 1]].map(([n, q]) => [n, [[0, 0, h + 90], [0, 0, h + 30], [q * a, -R * 0.55, h - 5], [q * (a + R * 0.45), -R * 0.66, h * 0.55], [q * (a + R * 0.8), 0, h * 0.1], [q * (a + R * 0.45), R * 0.66, -h * 0.35], [q * 8, R + 4, -h + 26], [0, R + 45, -h + 22]].map((p) => p.map(v))])) };
}
