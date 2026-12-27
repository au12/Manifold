// What the engine breathes through: an airbox or an open filter, a pipe, and a throttle whose plate turns with the pedal. With a turbo
// the pipe comes from its compressor, which has a filter of its own. The plenum and its runners are part of the engine, in model.js.
import { Geo } from './gl.js';
import { RAD, add, clamp, cross, frame, len, mad, mix3, mul, norm, sub } from './math.js';
import { spread } from './boosters.js';
import { ALLOY, BRASS, COLD, DARK, STEEL, X, Y, Z, across, blow, facing, plume, rod } from './pipes.js';

export function fitIntake(m, parts) {
  const { B, spec: s, mouth, cold } = m; m.plate = m.boost = null; m.breath = []; if (!mouth) return;
  const { p, d, turn } = mouth, front = cold.length > 0 && d[0] < 0, open = parts.intake === 1 || s.raised > 0, r = B * (open ? 0.180 : 0.155), long = s.diesel || s.hitMiss ? 0 : B * 0.36, P = mad(p, d, long), out = front ? [-0.55, 0, 0] : mad(mouth.out, d, 0.35);
  const put = (name, g, at, o) => { const it = m.add(name, m.mesh(g), at, { out, air: true, ...o }); it.apart ||= mouth.apart; m.exhaustItems.push(it); return it; }, here = frame([0, 0, 0], X, Y, Z), size = B * (m.place.length && m.place.length < 3 ? 0.8 : 1);
  const filter = (at, d, x, o) => put(open ? 'filter' : 'airbox', open ? cone(size, r) : box(size), facing(at, d, x), { color: open ? STEEL : DARK, rough: open ? 0.9 : 0.75, ...o });
  if (s.blown === 'roots' && open && d[1] === 1) return scoop(m, p, put);
  if (long) {                                                                  // a diesel has none: its fuel steers it. A hit-and-miss engine has none either
    const w = r + B * 0.05, e = B * 0.035; put('throttle', new Geo().lathe([[r, 0], [w, 0], [w, 0], [w, e], [w, e], [r * 1.08, e], [r * 1.08, long - e], [w, long - e], [w, long - e], [w, long], [w, long], [r, long]], 24), facing(p, d), { layer: 'shell' });
    plate(m, put, mad(p, d, long / 2), d, across(d), r, [0]);
  }
  if (!cold.length) {                                                          // straight to its filter, or round one bend
    const c = mad(P, d, turn ? mouth.reach || B * (long ? 0.34 : 0.62) : B * 0.10), e = turn ? mad(c, turn, B * 0.42) : c;
    put('hose', new Geo().pipe(turn ? [P, c, e] : [P, e], r * 1.06, B * 0.30, 16), here, { color: DARK, rough: 0.65 }); filter(e, turn || d, turn ? d : undefined); return;
  }
  const g = new Geo(); m.boost = new Float32Array(8);
  for (const c of cold) {                                                      // from each compressor, round the end of the engine, to the throttle
    const a = mad(c.out, c.d, B * 0.26), round = front && c !== m.fed, x = round ? Math.min(P[0] - B * 0.34, -(m.long + B * 0.30)) : c.out[0], meet = [x, P[1], P[2]], e = mad(c.mouth, c.axis, -B * 0.22);
    const way = round ? [c.out, a, [x, a[1], a[2]], meet, P] : len(sub(meet, P)) > B * 0.01 ? [c.out, a, meet, P] : [c.out, P]; g.pipe(way, B * 0.165, B * 0.30, 16); if (c.shown) m.ways.air = spread([...m.ways.air, ...way.slice(1), mad(P, d, -long - B * 0.4)], B * 0.12);
    if (c.valve) breath(m, c.valve); else if (s.tune.bov && c === m.fed) blowoff(m, put, mix3(c.out, P, 0.5), mul(m.S, -1), m.A);
    if (c.room) { const from = Math.abs(e[2]) > B * 0.5 ? [0, 0, Math.sign(e[2])] : Y; const o = { from, ...(c.fly && { out: c.fly }), bank: c.bank, apart: c.apart }; put('hose', new Geo().pipe([c.mouth, e], c.r, B, 20), here, { layer: 'shell', ...o }); filter(e, mul(c.axis, -1), m.S, o); }
  }
  put('charge', g, here, { color: COLD, rough: 0.4, wave: m.boost, cold: true });
}
// The valve that lets the pressure off when the throttle shuts. It sits on the pipe at at and points along d; the air rushes out along to.
function blowoff(m, put, at, d, to) {
  const { B } = m, a = B * 0.075, b = B * 0.15, y0 = B * 0.15, y1 = B * 0.22, y2 = B * 0.50, y3 = B * 0.54, h0 = B * 0.10, h1 = B * 0.27, h2 = B * 0.42, c = mad(at, d, B * 0.36), g = new Geo();
  g.put(new Geo().lathe([[a, y0], [a, y1], [a, y1], [b, y1], [b, y1], [b, y2], [b, y2], [a, y3], [a, y3], [0, y3]], 20), facing(at, d));
  g.put(new Geo().lathe([[a, h0], [a, h1], [b, h2], [b, h2], [b * 0.86, h2], [b * 0.86, h2], [a * 0.8, h1], [0, h1]], 20), facing(c, to)); const it = put('blowoff', g, frame([0, 0, 0], X, Y, Z), { color: ALLOY, rough: 0.25 });
  breath(m, { it, p: mad(c, to, B * 0.40), d: to });
}
function breath(m, { it, p, d }) { const b = m.B * 0.15; m.breath.push(plume(m, 'breath', it, p, d, [[[b * 0.7, 0], [b, 0.2], [b * 1.7, 0.6], [b * 2.3, 1]], [[b * 0.4, 0], [b * 0.6, 0.2], [b, 0.55], [b * 1.3, 0.8]]])); }
// A round plate for each bore, all on one shaft. at: the middle of the first bore's plate; d: along the bores; x: along the shaft.
function plate(m, put, at, d, x, r, bores) {
  const { B } = m, t = B * 0.012, g = new Geo(), end = Math.max(...bores) + r + B * 0.09;
  for (const b of bores) g.put(new Geo().lathe([[0, -t], [r * 0.95, -t], [r * 0.95, -t], [r * 0.95, t], [r * 0.95, t], [0, t]], 24), frame([b, 0, 0], X, Y, Z));
  rod(g, [-end, 0, 0], [end, 0, 0], B * 0.022, 10); m.plate = { it: put('plate', g, facing(at, d, x), { color: BRASS, rough: 0.3 }), at, d, x };
}
// A supercharger breathes openly through a scoop on top of it, with three bores side by side. A dragster's never does anything else.
function scoop(m, p, put) {
  const { B } = m, r = B * 0.17, w = B * 0.62, f = -B * 0.70, h = B * 0.46, long = B * 0.34, bores = [-B * 0.40, 0, B * 0.40], g = new Geo().box(0, B * 0.05, 0, B * 1.5, B * 0.10, B * 0.62);
  g.extrude([[f, B * 0.10], [B * 0.95, B * 0.10], [B, B * 0.24], [B * 0.25, B * 0.72], [f, B * 0.76]], -w, w);
  for (const z of bores) g.put(new Geo().lathe([[r, 0], [r, long], [r, long], [r * 1.16, long], [r * 1.16, long], [r * 1.16, 0]], 24), frame([f, h, z], Y, [-1, 0, 0], Z));
  put('scoop', g, frame(p, X, Y, Z), { color: ALLOY, rough: 0.25 }); plate(m, put, add(p, [f - long / 2, h, 0]), [-1, 0, 0], Z, r, bores);
}
// Pleats around a cone, a rubber ring at its wide end and a cap on the other. y runs along it, from the pipe.
function cone(B, r) {
  const g = new Geo(), n = 48, R = B * 0.37, q = B * 0.26, a = B * 0.10, b = B * 0.84, at = (j, y, w) => { const t = j / n * Math.PI * 2, k = w * (j % 2 ? 0.87 : 1); return [Math.cos(t) * k, y, Math.sin(t) * k]; };
  g.lathe([[r, 0], [R, 0], [R, 0], [R * 1.05, B * 0.02], [R * 1.05, a], [R * 1.05, a], [R * 0.85, a]]);
  for (let j = 0; j < n; j++) { const v = [at(j, a, R), at(j + 1, a, R), at(j + 1, b, q), at(j, b, q)], o = norm(cross(sub(v[3], v[0]), sub(v[1], v[0]))), c = g.count; for (const e of v) g.vert(e, o); g.i.push(c, c + 1, c + 2, c, c + 2, c + 3); }
  return g.lathe([[q * 0.8, b], [q * 1.05, b], [q * 1.05, b], [q * 1.05, b + B * 0.05], [q * 0.9, b + B * 0.08], [q * 0.9, b + B * 0.08], [0, b + B * 0.08]]);
}
// A box of two halves, with ribs.
function box(B) {
  const g = new Geo(), a = B * 0.42, b = B * 0.30, c = B * 0.10, l = B * 0.92, at = frame([0, 0, 0], X, mul(Z, -1), Y);
  const ring = (k, y0, y1) => { const x = a + k, y = b + k; g.put(new Geo().extrude([[x - c, -y], [x, c - y], [x, y - c], [x - c, y], [c - x, y], [-x, y - c], [-x, c - y], [c - x, -y]], l * y0, l * y1), at); };
  ring(0, 0, 1); ring(B * 0.035, 0.44, 0.52); for (const y of [0.64, 0.82]) ring(B * 0.035, y, y + 0.08); return g;
}

export function moveIntake(m, st) {
  if (m.plate) { const { it, at, d, x } = m.plate, a = (6 + 80 * clamp(st.throttle ?? st.load)) * RAD, y = add(mul(d, Math.cos(a)), mul(cross(x, d), Math.sin(a))); frame(at, x, y, cross(x, y), it.home); }
  if (m.disc) { const { it, at, d, x } = m.disc, a = 88 * clamp(st.flap || 0) * RAD, y = add(mul(d, Math.cos(a)), mul(cross(x, d), Math.sin(a))); frame(at, x, y, cross(x, y), it.home); }
  if (m.boost) m.boost.fill(clamp(st.blow || 0) * 0.55);                               // the wheel's speed says how hard it blows
  const v = Math.sqrt(st.vent || 0); for (const { it, by } of m.poppets) for (let k = 0; k < 3; k++) it.home[12 + k] = by[k] * clamp(v * 1.5);
  for (const t of m.breath) { t.it.hide = v < 0.14 || !st.vents; if (!t.it.hide) { blow(t, m.B * (0.5 + 1.3 * v) * (0.85 + 0.3 * m.flicker(7)), 0.7 + 0.5 * v); for (let k = 0; k < 3; k++) t.it.color[k] = COLD[k] * v; } }
}
