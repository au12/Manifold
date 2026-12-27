// A turbo and a supercharger, built part by part as they are, in millimeters. pipes.js and model.js put them on an engine at the size they have there.
import { Geo, Way } from './gl.js';
import { cross, frame, mad, mix, mul, norm, sub } from './math.js';
import { ALLOY, BRASS, DARK, IRON, RUST, STEEL } from './pipes.js';
export const BRIGHT = [0.72, 0.74, 0.73];
const TAU = Math.PI * 2, X = [1, 0, 0], Y = [0, 1, 0], Z = [0, 0, 1];
const turned = (g, prof, seg, at = frame([0, 0, 0], Y, X, Z)) => g.put(new Geo().lathe(prof, seg), at);                // on a lathe about x: [radius, place]
// A disc or a pipe along d from p: [radius, how far].
const stud = (g, p, d, prof, seg = 14) => { const x = norm(cross(Math.abs(d[1]) > 0.9 ? X : Y, d)); return g.put(new Geo().lathe(prof, seg), frame(p, x, d, cross(x, d))); };
// n points, evenly spread along a way with round corners.
export function spread(points, bend, n = 24) { const w = new Way(points, bend); return Array.from({ length: n }, (_, j) => w.at(w.length * j / (n - 1)).p); }

// ---- wheels: the nose along y, the back of the disc at 0. They turn from x to z. ------------------------------------------------------------
// A blade between two curves, along the hub and along the tips, t => [radius, height], from 0 where the gas comes in to 1 where it leaves. turn: how far round
// the axle it has come there. Two faces and the edge round them; the normals are the surface's own, so that few triangles look like one bent sheet.
function blade(g, hub, tip, turn, at, thick, M, from = 0) {
  const K = 2, P = [], N = [], id = (i, j) => i * (K + 1) + j, spot = (t, s) => { const a = hub(t), b = tip(t), r = mix(a[0], b[0], s), f = at + turn(t); return [r * Math.cos(f), mix(a[1], b[1], s), r * Math.sin(f)]; };
  for (let i = 0; i <= M; i++) for (let j = 0; j <= K; j++) { const t = mix(from, 1, i / M); P.push(spot(t, j / K)); N.push(norm(cross(sub(spot(Math.min(1, t + 1e-3), j / K), spot(Math.max(0, t - 1e-3), j / K)), sub(spot(t, 1), spot(t, 0))))); }
  const p = (i, j, q) => mad(P[id(i, j)], N[id(i, j)], q * thick * (1 - 0.45 * j / K) * (i % M ? 0.5 : 0.225));
  for (const q of [1, -1]) { const b = g.count; for (let i = 0; i <= M; i++) for (let j = 0; j <= K; j++) g.vert(p(i, j, q), mul(N[id(i, j)], q)); for (let i = 0; i < M; i++) for (let j = 0; j < K; j++) { const a = b + id(i, j), c = b + id(i + 1, j); g.i.push(a, a + 1, c, c, a + 1, c + 1); } }
  const rim = []; for (let j = 0; j < K; j++) rim.push([0, j]); for (let i = 0; i < M; i++) rim.push([i, K]); for (let j = K; j > 0; j--) rim.push([M, j]); for (let i = M; i > 0; i--) rim.push([i, 0]);
  rim.forEach(([i, j], k) => { const [e, f] = rim[(k + 1) % rim.length], v = [p(i, j, 1), p(i, j, -1), p(e, f, 1), p(e, f, -1)], n = norm(cross(sub(v[2], v[0]), sub(v[1], v[0]))), q = g.count; for (const c of v) g.vert(c, n); g.i.push(q, q + 1, q + 2, q + 2, q + 1, q + 3); });
}
// From along the axle to straight out: a quarter of an ellipse, squarer the larger p is.
const quarter = (r0, y0, r1, y1, p) => (t) => { const a = t * Math.PI / 2; return [r1 - (r1 - r0) * Math.cos(a) ** (2 / p), y0 + (y1 - y0) * Math.sin(a) ** (2 / p)]; };
// The compressor's: 51 mm across, six blades and six short ones. They meet the air 60 degrees against the turn and let go of it swept back by 38.
export function coldWheel() {
  const g = new Geo(), hub = quarter(6.2, 19.5, 25.5, 1.3, 2), tip = quarter(19.2, 18.5, 25.5, 5.6, 2.3), turn = (t) => 0.55 * ((1 - t) ** 4 - 1) - 0.4 * t * t;
  g.lathe([[0, 27], [4, 26], [4.6, 20.5], [6.2, 19.5]], 6).lathe([...Array.from({ length: 10 }, (_, j) => hub(j / 9)), [25.5, 0], [25.5, 0], [0, 0]], 36);
  for (let j = 0; j < 12; j++) blade(g, hub, tip, turn, j * TAU / 12, 1.1, j % 2 ? 7 : 9, j % 2 ? 0.32 : 0); return g;
}
// The turbine's: 45 mm, eleven thick blades, straight where the gas comes in at the rim and bent back where it leaves. The disc is cut away between them.
export function hotWheel() {
  const g = new Geo(), hub = quarter(6.5, 20, 21.8, 1.6, 2.1), tip = quarter(19.6, 19, 22.5, 8.4, 2.4), line = []; for (let j = 7; j >= 0; j--) line.push(hub(j / 9));
  g.lathe([[0, 0], [15.7, 0], ...line, [5.2, 21.5]], 33).lathe([[5.2, 21.5], [5.2, 25], [5.2, 25], [0, 25]], 6);
  for (let j = 0; j < 11; j++) blade(g, (t) => hub(1 - t), (t) => tip(1 - t), (t) => -0.78 * t ** 2.6, j * TAU / 11, 1.9, 8); return g;
}

// ---- turbo: x along its shaft toward the exhaust, from the middle of the turbine's scroll, y to where the exhaust comes from, z away from the engine. -----------------
// It turns from z to y, and all of it is the same for the other side of an engine, only mirrored. After BorgWarner's K03, with a wheel of 51 mm.
const round = (a, r, x) => [x, Math.sin(a) * r, Math.cos(a) * r];
// A scroll about x: its section grows with the way round it, and lies against the circle r0 all along. Its neck stands at the angle a0; s: 1 or -1, which way it winds.
function scroll(g, x, a0, s, r0, big, neck, wide) {
  const pts = [], rad = [], n = 33; for (let j = 0; j <= 30; j++) { const a = mix(0.42, TAU, j / 30), q = big * Math.sqrt(a / TAU); pts.push(round(a0 + s * a, r0 + q * 0.94, x)); rad.push(q); }
  const d = round(a0 + s * TAU / 4, 1, 0); for (let f = 1; f < 4; f++) { pts.push(mad(pts[30], d, neck * f / 3)); rad.push(mix(big, wide, f / 3)); }
  g.tube(pts, (t) => { const i = Math.min(n - 1, Math.floor(t * n)); return mix(rad[i], rad[i + 1], t * n - i); }, 16, 60);
  stud(g, mad(pts[n], d, -5), d, [[wide, 0], [wide + 4, 0], [wide + 4, 0], [wide + 4, 5], [wide + 4, 5], [0, 5]], 18); return { pts, out: pts[n], d };
}
const swirl = (a, r0, r1, x0, x1) => Array.from({ length: 5 }, (_, j) => round(a + j * 0.5, mix(r0, r1, j / 4), mix(x0, x1, j / 4)));
// The compressor's half: its cover with the scroll, whose neck stands at a0, and the plate behind the wheel. way: how the air goes, from in front of its mouth.
export function coldSide(a0) {
  const g = new Geo(), s = scroll(g, -60, a0, 1, 35, 15.5, 34, 17.5);
  turned(g, [[49, -49.2], [51, -49.2], [51, -49.2], [51, -54], [51, -54], [40, -55]], 36); turned(g, [[36, -55.6], [27, -55.6], [21.5, -58], [19.9, -64], [19.9, -70], [22, -96], [22, -96], [25.5, -96], [25.5, -96], [27, -94], [25.5, -91], [24.5, -78], [27, -73], [36, -70]], 32);
  return { ...s, g, way: [[-125, 0, 0], [-90, 0, 0], ...swirl(a0 - 2, 10, 30, -72, -52), ...s.pts], plate: turned(new Geo(), [[7, -45.5], [46, -45.5], [46, -45.5], [46, -49], [46, -49], [27, -49], [7, -48.4]], 32) };
}
// All of it. a0: where the compressor's neck stands, can and valve: where the wastegate's can and the diverter valve do, as angles from z to y.
// parts: name, shape, color, how rough, and where it goes when the turbo is taken apart.
export function turbo(a0, can, valve) {
  const cold = coldSide(a0), hot = new Geo(), core = new Geo(), act = new Geo(), gate = new Geo(), div = new Geo(), pop = new Geo(), ad = round(can, 1, 0), dv = round(valve, 1, 0), at = (x, d, r) => [x, d[1] * r, d[2] * r], ap = at(-62, ad, 74), rod = at(20, ad, 50), dp = at(-68, dv, 46);
  const s = scroll(hot, 0, Math.PI, -1, 25, 15.5, 24, 16.7); turned(hot, [[24, -9], [40, -9], [40, -9], [40, -5], [40, -5], [31, -4], [31, -4], [31, 8], [27, 16], [26, 27], [35, 28], [35, 28], [35, 34], [35, 34], [24, 34], [24, 34], [20.4, 16], [20.4, 9.5], [23.4, 4.5], [27, 4.5]], 32);
  turned(core, [[7.5, -10], [32, -10], [32, -10], [32, -14], [32, -14], [23, -15], [21, -19], [21, -31], [25, -38], [36, -40], [36, -40], [36, -45], [36, -45], [7.5, -45]], 32);
  for (const [a, r] of [[0.4, 7], [-Math.PI / 2, 8.5], [-0.5, 6.5]]) stud(core, [-26, 0, 0], round(a, 1, 0), [[0, 0], [r, 0], [r, 27], [r, 27], [r + 2.5, 27], [r + 2.5, 27], [r + 2.5, 31], [r + 2.5, 31], [0, 31]], 12);      // oil in at the side and out below, and water
  stud(act, ap, X, [[0, -18], [13, -18], [18, -14], [18, -3], [20.5, -2], [20.5, 1.5], [18, 3], [15, 9], [5, 12], [5, 18], [0, 18]], 24).pipe([mad(ap, X, 16), mad(ap, X, 40), rod], 2.6, 12, 8);
  stud(gate, at(20, ad, 29), ad, [[0, 0], [3.6, 0], [3.6, 0], [3.6, 16], [3.6, 16], [0, 16]], 10).pipe([at(20, ad, 44), at(20, ad, 49)], 3.2, 5, 8);
  stud(div, dp, mul(X, -1), [[0, 0], [17, 0], [17, 0], [17, 5], [17, 5], [13.5, 6], [13.5, 30], [11, 33], [11, 33], [0, 33]], 20); stud(div, mad(dp, X, -20), dv, [[6, 10], [6, 21], [8, 21], [8, 21], [8, 23], [8, 23], [5, 23], [5, 23], [5, 14], [0, 14]]);
  stud(pop, dp, mul(X, -1), [[0, 7], [3, 7], [3, 7], [3, 13], [3, 13], [0, 13]]); stud(pop, dp, mul(X, -1), [[0, 2.5], [12.4, 2.5], [12.4, 2.5], [12.4, 7.5], [12.4, 7.5], [0, 7.5]], 20);      // what lifts off its seat in there when the valve opens
  const parts = [['turbine', hot, RUST, 0.7, [58, 0, 0]], ['shaft', turned(new Geo(), [[0, -52], [3, -52], [3, -46], [5.5, -46], [5.5, -9], [7, -9], [7, -4.5], [0, -4.5]], 14), STEEL, 0.4, [0, 0, 0]], ['core', core, RUST, 0.7, [0, 0, 0]], ['backplate', cold.plate, ALLOY, 0.3, [-22, 0, 0]], ['compressor', cold.g, ALLOY, 0.3, [-114, 0, 0]], ['actuator', act, STEEL, 0.4, at(-40, ad, 45)], ['gate', gate, STEEL, 0.4, [58, 0, 0]], ['diverter', div, DARK, 0.6, [-132, 0, 0]], ['poppet', pop, BRASS, 0.3, [-132, 0, 0]]];
  return { parts, cold, inlet: s.out, puff: at(-88, dv, 72), dv, loop: [at(-88, dv, 66), at(-88, dv, 96), at(-124, dv, 92), at(-138, dv, 34), [-128, 0, 0], [-84, 0, 0]], gas: [...s.pts].reverse().concat(swirl(Math.PI, 22, 12, 0, 16), [[34, 0, 0], [60, 0, 0]]) };
}

// ---- rotors that mesh -------------------------------------------------------------------------------------------------------------------
// The outlines of a pair whose axles are c apart: n lobes and m. Each lobe ends in a part of a circle, and cuts its hollow into the rotor it rolls on. A screw's
// first rotor has all the lobes and the other all the hollows; the two of a Roots blower are the same and have both. R: how far the lobes reach.
export function rotors(c, n, m, screw) {
  const a = c * n / (n + m), b = c - a, half = Math.PI / n * (screw ? 0.9 : 0.5), R = a * (1 + 1.93 * Math.sin(half / 2)), e = (R * R - a * a) / (2 * (R - a * Math.cos(half))), end = Math.atan2(a * Math.sin(half), a * Math.cos(half) - e), S = 6, lobe = [], hollow = [];
  for (let j = 0; j <= S; j++) {                                                // where the line from a point to the middle of its circle meets the pitch circle, the two rotors touch there
    const f = end * j / S, x = Math.cos(f), y = Math.sin(f), h = e * x, w = Math.sqrt(Math.max(0, h * h - e * e + a * a)), s = f > Math.PI / 2 && Math.abs(w + h + R - e) < Math.abs(w - h - R + e) ? -h - w : w - h, t = Math.atan2(y * s, e + x * s), px = e + x * (R - e), py = y * (R - e);
    const u = c - px * Math.cos(t) - py * Math.sin(t), v = py * Math.cos(t) - px * Math.sin(t), k = t * a / b; lobe.push([px, py]); hollow.push([u * Math.cos(k) - v * Math.sin(k), u * Math.sin(k) + v * Math.cos(k)]);
  }
  const all = (list, k) => { const o = []; for (let j = 0; j < k; j++) list.forEach((l, q) => { const t = (j + q / 2) * TAU / k, C = Math.cos(t), D = Math.sin(t); for (let i = S * (l ? 1 : 0); i > -S; i--) { const [x, y] = l[Math.abs(i)], z = i > 0 ? -y : y, r = 1 - 0.25 / Math.hypot(x, z); o.push([(x * C - z * D) * r, (x * D + z * C) * r]); } if (screw) { const [x, y] = l[S], r = 1 - 0.25 / Math.hypot(x, y); o.push([(x * C - y * D) * r, (x * D + y * C) * r]); } }); return o; };
  return { a, b, R, lines: screw ? [all([lobe], n), all([hollow], m)] : [all([lobe, hollow], n), all([lobe, hollow], m)] };
}
// An outline pushed along z that turns by twist on its way.
function twisted(g, pts, l, twist, slices) {
  const n = pts.length, m = pts.map((_, k) => { const a = pts[(k + n - 1) % n], b = pts[(k + 1) % n]; return norm([b[1] - a[1], a[0] - b[0], 0]); }), b = g.count, at = (j) => { const t = twist * (j / slices - 0.5), c = Math.cos(t), s = Math.sin(t); return ([x, y], z) => [x * c - y * s, x * s + y * c, z]; };
  for (let j = 0; j <= slices; j++) { const t = at(j); for (let k = 0; k <= n; k++) { const p = pts[k % n], q = m[k % n]; g.vert(t(p, l * (j / slices - 0.5)), norm(t(q, twist / l * (p[1] * q[0] - p[0] * q[1])))); } }
  for (let j = 0; j < slices; j++) for (let k = 0; k < n; k++) { const q = b + j * (n + 1) + k; g.i.push(q, q + 1, q + n + 1, q + n + 1, q + 1, q + n + 2); }
  for (const e of [0, 1]) { const t = at(e * slices), z = l * (e - 0.5), d = [0, 0, e * 2 - 1], q = g.vert([0, 0, z], d); for (const p of pts) g.vert(t(p, z), d); for (let k = 0; k < n; k++) g.i.push(q, q + 1 + k, q + 1 + (k + 1) % n); }
  return g;
}

// ---- supercharger: z along its rotors, the pulley at -z, the driven rotor's axle at +x, the air leaves at +y. After Eaton's M45. -----------------------------------------
// D, L: how wide and how long the rotors are. n and m: the lobes of the driven one and of the other; a screw's differ. snout: how long.
// top: it breathes through its top and not at the end. over: the side the bypass is on.
export function supercharger({ D, L, n, m, twist, snout, pulley, top, over = 1 }) {
  const screw = n !== m, c = D / 2 / rotors(1, m, n, screw).R, pair = rotors(c, m, n, screw), [other, driven] = pair.lines, xa = c / 2, r = [screw ? pair.b : pair.R, pair.R], h = L / 2, tail = -h - 28 - snout, parts = [], gone = -L - 16, tau = twist * Math.PI / 180; let loop = null;
  const about = (g, x, prof, seg = 24) => g.put(new Geo().lathe(prof, seg), frame([x, 0, 0], X, Z, [0, -1, 0])), ring = (e) => { const o = []; for (let j = 0; j < 34; j++) { const q = j < 17 ? 0 : 1, t = (j - q - 8) / 16 * Math.PI; o.push([(q ? -xa : xa) + Math.cos(t) * (r[q] + e), Math.sin(t) * (r[q] + e)]); } return o; }, slab = (g, e, z0, z1) => g.extrude(ring(e), z0, z1), add = (name, g, color, rough, apart, x = null, rate = 0) => parts.push({ name, g, color, rough, apart, x, rate });
  // the rotors: a hollow of each looks at a lobe of the other
  const roll = (pts, t) => pts.map(([x, y]) => [x * Math.cos(t) - y * Math.sin(t), x * Math.sin(t) + y * Math.cos(t)]), bar = [[0, h], [8, h], [8, h + 12], [8, h + 12], [0, h + 12]];
  add('lobe', about(twisted(new Geo(), roll(driven, Math.PI), L, tau, 12), 0, bar, 14), BRIGHT, 0.2, [12, 0, gone], xa, 1); add('lobe', about(twisted(new Geo(), screw ? other : roll(other, Math.PI / m), L, -tau * n / m, 12), 0, bar, 14), BRIGHT, 0.2, [-12, 0, gone], -xa, -n / m);
  // the case with its ribs, and the outlet: a triangle that is wide at the pulley's end and follows the twist to a point
  const box = new Geo().band(ring(5), ring(0.7), -h - 1, h + 1), y1 = Math.max(...r) + 14, tri = (e) => [[-L / 4 - e, h - 4 + e], [-4 - e * 0.6, 16 - h - e], [4 + e * 0.6, 16 - h - e], [L / 4 + e, h - 4 + e]]; for (let j = 0; j < 5; j++) box.band(ring(9), ring(4.5), (j / 2 - 1) * h - 2, (j / 2 - 1) * h + 2);
  add('blower', box.put(new Geo().band(tri(8), tri(0), y1 - 20, y1), frame([0, 0, 0], X, mul(Z, -1), Y)), ALLOY, 0.35, [0, 0, 0]);
  // two gears keep the rotors apart. Their cover carries the snout with the belt's pulley, and a plate or the elbow for the air shuts the other end
  const cog = (z, q, turn) => { const o = [], s = 2 * q / z; for (let j = 0; j < z; j++) for (const [e, f] of [[-0.32, -1.15], [-0.14, 0.92], [0.14, 0.92], [0.32, -1.15]]) { const t = (j + e + turn) * TAU / z; o.push([Math.cos(t) * (q + f * s), Math.sin(t) * (q + f * s)]); } return about(new Geo().extrude(o, -h - 20, -h - 8), 0, [[0, -h - 24], [11, -h - 24], [11, -h - 24], [11, -h], [11, -h], [0, -h]], 16); }, z1 = screw ? 40 : 32, q1 = c * n / (n + m);
  add('gear', cog(z1, q1, 0), BRASS, 0.3, [0, 0, gone - 40], xa, 1); add('gear', cog(z1 * m / n, c - q1, 0.5), STEEL, 0.3, [0, 0, gone - 40], -xa, -n / m);
  add('blower', about(slab(slab(new Geo(), 5, -h - 7, -h - 2), 4, -h - 28, -h - 7), xa, [[30, -h - 28], [24, -h - 28 - snout * 0.15], [19, tail + snout * 0.18], [19, tail], [19, tail], [0, tail]]), ALLOY, 0.35, [0, 0, gone - 85]);
  const face = [[0, tail - 4], [8, tail - 4], [8, tail - 26], [pulley - 7, tail - 26], [pulley - 7, tail - 26], [pulley - 7, tail - 29], [pulley, tail - 29]]; for (let j = 0; j < 6; j++) face.push([pulley, tail - 27 + j * 3.56], [pulley - 2.6, tail - 25.2 + j * 3.56]); face.push([pulley, tail - 5], [pulley, tail - 3], [pulley, tail - 3], [0, tail - 3]);
  add('snout', about(pulley ? about(new Geo(), 0, face, 32) : new Geo(), 0, [[6.5, tail - (pulley ? 4 : 20)], [6.5, -h - 24]], 12), IRON, 0.45, [0, 0, gone - 135], xa, 1);
  const back = slab(new Geo(), 5, h + 2, h + 8); if (!top) { about(slab(back, -6, h + 8, h + 34), 0, [[30, h + 34], [30, h + 40], [30, h + 40], [38, h + 40], [38, h + 40], [38, h + 45], [38, h + 45], [27, h + 45], [27, h + 45], [27, h + 34]], 28); }
  add('blower', back, ALLOY, 0.35, [0, 0, 60]);
  // from behind the throttle a pipe goes round the rotors, open while nobody asks for boost: vacuum in a can works its valve
  if (!top) { const x = xa * 0.6, y = r[0] + 27, g = new Geo(), at = (y, z) => [x, y * over, z]; g.pipe([at(r[0] - 8, h + 21), at(y, h + 21), at(y, -6), at(r[0] + 9, -6)], 13, 17, 14); add('bypass', stud(g, at(y, h * 0.35), X, [[3, 10], [3, 30], [20, 31], [20, 38], [23, 39], [23, 41], [20, 42], [16, 52], [0, 53]], 20), ALLOY, 0.35, [0, 65 * over, 20]); loop = { at: at(y, h * 0.35), way: [at(r[0] - 8, -6), at(y, -6), at(y, h + 21), at(r[0] - 8, h + 21)] }; }
  return { loop, parts, xa, y1, pulley, plane: tail - 15, mouth: h + 45, outlet: [0, y1, 22 - h], r, c };
}
