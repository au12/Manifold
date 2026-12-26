// What the fart engine has at the end of its pipe: a whoopee cushion. The simulation says how full it is and how far its lips are open.
// It is built full and only ever shrinks from there, towards the pipe it hangs on, so it never needs more room than it was given.
import { S } from './audio.js';
import { Geo } from './gl.js';
import { clamp, cross, frame, mad, mul } from './math.js';
import { STEEL, X, Y, Z, blow, plume } from './pipes.js';

const RUBBER = [0.55, 0.40, 0.35], WIDE = 0.95;                             // WIDE: how far a lip opens, radians

// a: the end of the pipe. r: how wide that is, which is also how wide the cushion's neck is.
export function fitCushion(m, a, r, bank, out) {
  const { B } = m, k = clamp(r * 5.9, B, B * 1.8), R = k * 0.62, T = k * 0.30, o = { color: RUBBER, rough: 0.8, out, bank }, side = [];
  const put = (name, g, at, more) => { const it = m.add(name, m.mesh(g), at, { ...o, hot: [0, 0], ...more }); m.exhaustItems.push(it); return it; };
  for (let i = 1; i < 10; i++) { const t = (i / 20 - 0.5) * Math.PI, q = Math.sin(t); side.push([R * Math.pow(Math.cos(t), 0.8), T * q * (0.55 - 0.45 * q)]); }
  const g = new Geo().lathe([[0, -T], ...side, [R, -k * 0.035], [R * 1.07, -k * 0.02], [R * 1.07, k * 0.02], [R, k * 0.035], ...side.map(([p, y]) => [p, -y]).reverse(), [0, T]], 40);
  const end = R + k * 0.34, neck = new Geo().extrude([[R * 0.9, -k * 0.22], [R * 1.12, -k * 0.17], [end, -k * 0.21], [end, k * 0.21], [R * 1.12, k * 0.17], [R * 0.9, k * 0.22]], -k * 0.10, k * 0.10, true, [R * 1.1, 0]);
  const bag = put('bag', g, frame(mad(a, X, R * 0.96), X, Z, mul(Y, -1)), {}), hose = put('neck', neck, frame(mad(a, X, R * 0.96), X, Y, Z), {}), L = k * 0.36, w = k * 0.25, hinge = R * 1.96 + k * 0.352, edge = [];
  for (let i = 0; i <= 12; i++) edge.push([L * (0.82 + 0.18 * Math.sin(i / 12 * Math.PI)), w * (i / 12 * 2.3 - 1.15)]);
  const lips = [1, -1].map((s) => ({ s, it: put('lip', new Geo().extrude([[0, w * 0.88], [0, -w * 0.88], ...edge], k * 0.008, k * 0.075, true, [L / 2, 0]), frame(mad(a, X, hinge), X, mul(Y, s), mul(Z, s)), { color: STEEL, quick: true }) }));
  const far = mad(a, X, hinge + L), t = k * 0.16; m.cushion = { a, bag, neck: hose, lips, R, k, hinge, L, back: 0, puff: plume(m, 'puff', bag, far, X, [[[t * 0.7, 0], [t * 1.3, 0.25], [t * 2.2, 0.65], [t * 2.6, 1]], [[t * 0.4, 0], [t * 0.8, 0.25], [t * 1.3, 0.6], [t * 1.5, 0.85]]]) }; m.fires = [mad(a, X, hinge * 0.8)]; return { bag, far, t };        // zooming in goes to the neck, not to the fire
}
// Once for each picture: how full the bag is, and the gas that has just left.
export function moveCushion(m, st) {
  const q = m.cushion; if (!q) return; const s = st.gas, fill = s ? clamp(s[S.bag]) : 1, f = 0.5 + 0.5 * fill, thin = f * (0.5 + 0.5 * fill), c = mad(q.a, X, q.R * 0.96 * f);
  q.back = q.R * 1.96 * (1 - f); frame(c, [f, 0, 0], [0, 0, thin], [0, -f, 0], q.bag.home); frame(mad(q.a, X, q.R * 0.96 - q.back), X, Y, Z, q.neck.home); q.puff.p = m.tips[0].p = mad(q.a, X, q.hinge + q.L - q.back);
  let v = 0; if (s) for (let k = 0; k < 32; k++) v += s[S.lips + 1 + k] / 32; v = Math.sqrt(clamp(v * 2.5)); q.puff.it.hide = v < 0.1; if (q.puff.it.hide) return;
  blow(q.puff, q.k * (0.35 + 0.75 * v) * (0.85 + 0.3 * m.flicker(11)), 0.7 + 0.5 * v); for (let k = 0; k < 3; k++) q.puff.it.color[k] = RUBBER[k] * 0.55 * v;
}
// Once for each moment of a picture, back of it 0..1 before its end. The lips flap a hundred times a second and more, so every moment has its own place
// in the last sixty-fourth of a second. In slow motion they are where they are now.
export function flapLips(m, st, back) {
  const q = m.cushion; if (!q) return; const s = st.gas, a = !s ? 0 : WIDE * clamp(st.pipe ? s[S.lips] : s[S.lips + 32 - Math.min(31, Math.floor(back * 32))]), c = Math.cos(a), n = Math.sin(a);
  for (const { s: side, it } of q.lips) { const at = mad(q.a, X, q.hinge - q.back), x = [c, 0, side * n], y = mul(Y, side); frame(at, x, y, cross(x, y), it.home); }
}
