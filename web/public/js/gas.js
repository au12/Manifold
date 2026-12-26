// The gas in the cylinders: cool air that streams in and fades as it is squeezed and warms, a spark, the flame that spreads from it, and
// what is left leaving through the exhaust valve. How dense it is, how hot, how much of it has burned and how fast it flows are the
// simulation's own numbers. Here they become the few that the shader needs (GAS in gl.js). Nothing moves by the clock, only with the crank.
import { S } from './audio.js';
import { Geo, Way } from './gl.js';
import { RAD, add, clamp, cross, dot, frame, mad, mix, mul, smooth, sub } from './math.js';
import { X, Y, Z } from './pipes.js';

const GASES = 6, BURNED = 3, PLACES = 90;                                            // the numbers for each place in a cycle, which of them says how much has burned, and how many places the simulation notes them down for
const SPACE = 0, PORT = 1, CHAMBER = 2, SPARK = 3, ROOF = 0.10;                     // what the shader is to draw; how far the roof of a cylinder is above its deck, in bores
// flip: whether it stands in a mirrored frame, which turns its front and back around.
const item = (m, mesh, h, kind, o) => { const it = m.add('gas', mesh, h, { layer: 'gas', g: new Float32Array(32), hide: true, quick: true, flip: dot(cross(h.slice(0, 3), h.slice(4, 7)), h.slice(8, 11)) < 0, ...o }); it.g[24] = kind; return it; };
// A can that stands a little outside the round space it holds.
export const can = () => { const k = 1 / Math.cos(Math.PI / 24); return new Geo().lathe([[0, 0], [k, 0], [k, 0], [k, 1], [k, 1], [0, 1]], 24); };

// The charge has momentum. What streams in past the valve, pulled along by the piston, sets all of it rolling over like a wave. It rolls on while the
// piston stands still at the bottom, and faster the flatter it is squeezed, until friction has used that up; and then the fire stirs it. For every degree
// from the top where it fires, up to the end of the next cycle: how far it has rolled, how far it has streamed in, and how far out.
// An old engine squeezes its charge less flat than the drawing does (slack). A blower drives the air in harder than a crankcase.
const FLOW = 1200;
function momentum(m, depth, open, close, evo, evc) {
  const by = 720 / m.cycle, roll = new Float32Array(FLOW), into = new Float32Array(FLOW), out = new Float32Array(FLOW), fall = (a) => (depth((a + 1) / by) - depth((a - 1) / by)) * by / 2; let v = 0, spin = 0, mass = 0.12, r = 0, s = 0;
  for (let a = Math.ceil(open); a < FLOW; a++) {
    const H = depth(a / by), on = a < close; v += ((!on ? 0 : m.cycle === 360 ? (m.spec.uniflow ? 0.13 : 0.085) * Math.sin(Math.PI * (a - open) / (close - open)) : 6 * Math.max(0, fall(a))) - v) / (on ? 18 : 5) / by; if (on) { mass += v / by; spin += 0.16 * v * v / by; }
    const w = 3 * spin / (mass * H); spin -= spin * w * 0.10 / (H * H) / by; into[a] = s += v * 0.27 / by; roll[a] = r += (w + (a > 700 ? 0.012 * Math.exp(-Math.max(0, a - 720) / 300) : 0)) / by;
  }
  v = s = 0; for (let a = Math.ceil(evo); a < 720; a++) { const on = a < evc; v += ((on ? 6 * Math.max(0, -fall(a)) + 0.12 * Math.exp((evo - a) / 25) : 0) - v) / (on ? 12 : 5) / by; out[a] = s += v * 0.27 / by; }
  return { roll, into, out };
}
const flown = (t, a) => { const k = Math.min(FLOW - 2, Math.floor(a)); return mix(t[k], t[k + 1], a - k); };

export function fitGas(m) {
  const { B, A, D, R, LL, tight, place, spec: s } = m, two = m.cycle === 360, r = m.gasR = B * 0.485, side = s.train === 2, four = s.valves !== 2, mesh = m.mesh(can()), ball = m.ball();
  const depth = (a) => (R + LL - R * Math.cos(a * RAD) - Math.sqrt(LL * LL - (R * Math.sin(a * RAD)) ** 2) + B * (ROOF + 0.04)) / r, wall = (a) => -(depth(a) + depth(180)) / 2, slack = Math.max(0, 2 * R / (s.compression - 1) - B * (ROOF + 0.04)) / r; m.opens = two ? s.ivo * 2 : Math.min(s.ivo, 352); m.shuts = s.uniflow ? s.ivc * 2 : two ? 720 - m.opens : s.ivc; m.swirls = s.uniflow || !two && (s.diesel || !four); m.flow = momentum(m, (a) => depth(a) + slack, m.opens, m.shuts, two ? s.evo * 2 : s.evo, s.uniflow ? s.evc * 2 : two ? 720 - s.evo * 2 : s.evc);
  for (const c of place) {
    const at = (p) => { const d = sub(p, c.o); return [dot(d, A) / r, (dot(d, c.u) - D - B * ROOF) / r, dot(d, c.ex) / r]; }, q = m.gas[c.i], out = mul(c.u, 0.36), g = (q.space = item(m, mesh, frame(c.o, A, c.u, c.ex), SPACE, { cyl: c.i, out })).g, list = m.valves.filter((v) => v.c === c);
    q.now = new Float32Array(GASES); q.lamp = q.plug.lamp = new Float32Array(12); q.under = new Float32Array(12); for (const v of list) v.it.lamp = q.lamp; for (const p of m.pistons) if (p.c === c) p.piston.lamp = q.under; q.seed = c.i * 0.83; q.fire = 0; q.ports = []; g.set(at(q.tip), 20);
    if (!s.diesel) { const l = B * 0.46; q.sparks = [item(m, ball, frame(mad(q.tip, c.u, -B * 0.034), mul(A, l), mul(c.u, l), mul(c.w, l)), SPARK, { cyl: c.i, out: mul(c.u, 0.85) })]; }
    // where it comes in and goes out: ports in the wall, or a valve or a pair of them overhead or beside the bore, each with a port through the head to its pipe
    // beside the bore there is a pocket over the valves
    if (side) { const p = q.pocket = item(m, mesh, frame(m.by(c, D - B * 0.02, B * 0.72), mul(A, B * 0.46), mul(c.u, B * 0.12), mul(c.ex, B * 0.36)), SPACE, { cyl: c.i, out }); p.g.set([-0.5, -0.3, 0.2, 0, 0.5, -0.3, 0.2, 0, 0, 0, -0.9, 0], 12); }
    if (two) { g.set([0, wall(s.ivo), -0.4, 1.25], 12); g.set([0, wall(s.evo), 1.3, 0], 16); }
    list.forEach((v, n) => {
      const { e, up } = v, [x, , z] = at(v.seat), w = cross(A, up), way = [m.port[c.i].p, tight ? m.head(c, D + B * 0.217, -m.face) : m.by(c, D + B * (side ? -0.26 : 0.217), side ? m.face : -m.face, side ? -B * 0.235 : 0)][1 - e], geo = new Geo(); let long = 0;
      g.set(side ? [x, -0.1, 1.75, 0] : [x, 0.42, z, four ? B * (m.row ? -0.21 : 0.19) / r : 0], 12 + e * 4);
      for (const k of four ? [-1, 1] : [0]) { const from = m.row ? mad(v.seat, w, k * B * 0.21) : mad(v.seat, A, k * B * 0.19), l = new Way([mad(from, up, B * 0.01), mad(from, up, B * 0.13), way], B * 0.25); long = l.length; geo.along(l, 0, long, [[B * (four ? 0.115 : 0.145), 0], [B * 0.105, 1]], 14); }
      const it = q.ports[n] = item(m, m.mesh(geo), frame([0, 0, 0], X, Y, Z), PORT, { cyl: c.i, out: mul(c.u, side ? 0.36 : 0.62) }); it.e = e; it.g[27] = long / B * 3.2;
    });
  }
}
// The three chambers of a rotor, between its faces and the housing. size: from the middle of the housing to where it reaches furthest, wide: how thick it is.
export function fitChambers(m, mesh, ball, x, r, size, wide, out) {
  const { spec: s } = m, f = 1 / size, list = [0, 1, 2].map((k) => { const it = item(m, mesh, frame([x - wide / 2, 0, 0], mul(Y, size), mul(X, wide), mul(Z, size)), CHAMBER, { cyl: r, out }), g = it.g; g.set([m.bulge[1] * f, 0, m.bulge[0] * f, 0, -m.bulge[1] * f, 0, m.bulge[0] * f, 0, 0, 0, -0.76, 0], 12); return m.gas[r * 3 + k] = { space: it, now: new Float32Array(GASES), seed: r * 1.9 + k * 0.83, fire: 0, ports: [] }; });
  list[0].sparks = [-1, 1].map((k) => item(m, ball, frame([x, k * size * 0.145, -size * 0.735], mul(X, size * 0.14), mul(Z, -size * 0.14), mul(Y, size * 0.14)), SPARK, { cyl: r, out })); for (const q of list) q.sparks = list[0].sparks;
}

// ---- what the simulation says ----------------------------------------------------------------------------------------------
const seen = { cold: 0, lit: 0, hot: 0, in: 0, out: 0 }, raw = new Float32Array(GASES), here = new Float32Array(GASES);      // the answer; one place in the cycle
const wrap = (a) => (a % 720 + 720) % 720;
// How it looks. Air is the bluer the denser it is, and the blue fades from 90 to 300 degrees C, to a haze in slow motion. What has burned shines by its heat, and while the flame spreads it is far hotter than the cylinder as a whole.
function look(v, by, haze) {
  const rho = v[0], T = v[1], fresh = v[2], xb = v[3], into = v[4], out = v[5], lit = xb > 0 ? (1 - Math.exp(-2.4 * rho * (1 - fresh))) * by : 0; seen.cold += clamp(rho * fresh, 0, 1.6) ** 0.32 * (1 - (1 - haze) * smooth((T - 360) / 220)) * by; seen.lit += lit;
  seen.hot += clamp((T + (1 - xb) * 1400 - 450) / 2150) ** 0.6 * lit; seen.in += Math.sqrt(clamp(into, 0, 1.6)) * by; seen.out += Math.sqrt(clamp(out, 0, 1.6)) * by;
}
// Once for every picture. whole: how many of the 720 degrees of a cycle it shows. In slow motion, when it is in step with the simulation, the gas is each cylinder's own (own),
// which comes some thirty times a second, and in between it glides. Only how much has burned never glides down: a new charge has not burned at all, and halfway there it would light up for a moment.
export function readGas(m, st, dt) {
  const snap = st.gas, cyc = m.cycle; m.whole = Math.min(720, Math.abs(m.went) * 720 / cyc); m.awake = snap ? clamp(snap[S.rpm] / 150) * (1 - 0.6 * st.explode) : 0;
  m.own = !!snap && m.whole < 10 && Math.abs(((snap[S.crank] - st.deg) % cyc + cyc * 1.5) % cyc - cyc / 2) < 15; if (!m.own) return;
  const k = 1 - Math.exp(-dt * 40); m.gas.forEach((q, i) => { for (let j = 0; j < GASES; j++) { const v = snap[S.gas + i * 7 + j]; if (j === BURNED && v < q.now[j]) q.now[j] = v; else q.now[j] += (v - q.now[j]) * k; } });
}
// The gas of cylinder i at a, 0 to 720 degrees after the top where it fires: its own, or at speed what the last few had that passed this place, on average over the way it came (swept). now: as it is at a.
function ask(m, snap, i, now, a, swept) {
  seen.cold = seen.lit = seen.hot = seen.in = seen.out = 0;
  const haze = 0.14 * (1 - smooth((swept - 6) / 14)); if (m.own) look(m.gas[i].now, 1, haze);
  else for (let n = Math.max(1, Math.ceil(swept / 8)), j = 0; j < n; j++) {
    const f = wrap(a - swept * (j + 0.5) / n) / 720 * PLACES, p = Math.floor(f) % PLACES, o = S.notes + p * GASES, l = S.notes + (p + 1) % PLACES * GASES; for (let q = 0; q < GASES; q++) raw[q] = q === BURNED && snap[l + q] < snap[o + q] ? snap[l + q] : mix(snap[o + q], snap[l + q], f - p); if (!j) now.set(raw); look(raw, 1 / n, haze);
  }
  if (seen.lit > 0) seen.hot /= seen.lit;
}
// In a calm picture nothing flickers at speed: every picture shows all of the cycle.
const span = (m, st, by) => (st.calm && m.whole > 25 ? 720 : Math.min(m.whole, by));

// What a fire of heat t (0 to 1) looks like, as in the shader: four colors, and between which heats each of them takes over.
const FLAME = [0.34, 0.07, 0.03, 0, 0.30, 0.86, 0.30, 0.11, 0.24, 0.54, 1, 0.62, 0.24, 0.50, 0.80, 1, 0.90, 0.64, 0.76, 1];
function flame(t, c) { c.fill(0); for (let i = 0; i < 20; i += 5) { const k = smooth((t - FLAME[i + 3]) / (FLAME[i + 4] - FLAME[i + 3])); for (let j = 0; j < 3; j++) c[j] = mix(c[j], FLAME[i + j], k); } }

// ---- motion ----------------------------------------------------------------------------------------------------------------
const hide = (q) => { q.space.hide = true; q.lamp?.fill(0); q.under?.fill(0); for (const p of q.ports) p.hide = true; if (q.pocket) q.pocket.hide = true; };
// Sets what is the same in every kind of engine. i: which cylinder, turn: how many degrees the crank is past the top where it fires, by: what makes those 720 to a cycle,
// H: how deep the space is, far: how far it reaches from the plug.
function set(m, st, q, i, turn, by, H, far) {
  const snap = st.gas, { awake } = m; if (awake < 0.01) { hide(q); return; }
  const { spec: s } = m, two = m.cycle === 360, g = q.space.g, now = q.now, a = q.a = wrap(turn * by), swept = q.swept = span(m, st, m.swept * by); ask(m, snap, i, now, a, swept);
  const piston = !!m.flow, open = piston ? m.opens : Math.min(s.ivo, 352), evo = two ? s.evo * 2 : s.evo, start = q.start = snap[S.spark] * (two ? 2 : 1), ph = a > 400 ? a - 720 : a, late = Math.max(0, a - 540), old = a >= open ? a : a + 720, slow = swept < 25, sharp = 1 - smooth((swept - 8) / 45), leaving = a < open + 60 ? smooth((a - evo) / 60) : 0;
  const { cold, lit, hot } = seen, T = now[1], fresh = now[2], xb = now[3], y = clamp(xb * (T + (1 - xb) * 1400) / T), fire = s.kind === 'rotary' ? lit * hot ** 3 * awake * m.gain : q.fire;
  // the air: how blue, unless fire outshines it (in a rotary only the chamber's own, because each part of the cycle has its place), how far it has come from its valve, how far it has streamed, how far it has rolled over
  g[0] = cold * 0.95 * awake / (1 + 25 * fire * fire); g[1] = a >= open && a < 600 && slow ? far * 1.25 * Math.sqrt(clamp(fresh * Math.min(1, 345 / T))) + 3 * smooth(late / 50) : 9; g[2] = piston ? flown(m.flow.into, old) : 0.011 * (old - open); g[3] = piston ? flown(m.flow.roll, old) : 0;
  // the fire: how bright, how hot, how far it has turned, and its thin blue front (or a diesel's jets); how far that front has come from the plug, and the bright part behind it; what is on its way out, and how far
  g[4] = lit * awake; g[5] = hot; g[6] = piston ? flown(m.flow.roll, ph + 720) : 0.4 * (1.9 * (1 - Math.exp(-Math.max(0, ph - start) / 70)) + Math.max(0, ph + 40) * 0.006); g[7] = s.diesel ? -7 : xb > 0 && xb < 0.999 ? (1 - smooth((xb - 0.3) / 0.5)) * awake * sharp : 0;
  g[8] = far * y ** 0.42; g[9] = slow ? far * clamp((y - 0.20) / 0.80) ** 0.55 + 2.2 * smooth((xb - (s.diesel ? 0.55 : 0.8)) / 0.2) : 9; g[10] = leaving; g[11] = piston ? flown(m.flow.out, a) : 0.013 * Math.max(0, a - evo);
  const age = (k) => q.seed + ((Math.floor((turn * by - k) / 720) % 6) + 6) % 6 * 1.7; g[23] = age(piston ? 420 : open); if (piston) { g[28] = age(open); g[29] = m.swirls ? 1 : 0; g[30] = a >= open ? smooth((m.shuts - a) / 50) : 0; } g[25] = m.whole < 3 ? 14 : swept < 15 ? 6 : swept < 40 ? 3 : 2; g[26] = sharp; g[27] = H; q.space.hide = g[0] < 0.004 && g[4] * hot < 0.004 && g[7] < 0.004;
}
// The spark: a thousandth of a second or two in slow motion, from when the simulation has it, even if the picture is a few degrees behind; and at speed in the moment it falls into. The three chambers of a rotor share their plugs. Says how bright this one's is.
function spark(m, st, q, i, by, deg, more) {
  if (!q.sparks) return 0; let f = 0; if (m.awake > 0.01) { const ms = st.gas[S.gas + i * 7 + 6], since = wrap(q.a - q.start), late = since > 705 ? 0 : since; f = m.whole < 10 ? (ms >= 0 && ms < 2 && late < 24 ? 1 - 0.6 * Math.max(ms / 2, late / 24) : 0) : since < q.swept ? 0.8 * Math.min(1, m.swept * by / q.swept) : 0; f *= m.awake; }
  for (const it of q.sparks) { if (more && !(f > it.g[0])) continue; it.g[0] = f; it.g[23] = m.whole < 10 ? deg * 0.7 % 97 : Math.floor(q.space.g[23] * 7); it.hide = f < 0.01; }
  return f;
}
// Behind the valve it runs on down the header: each bit is pushed along by what follows it, and cools on the way. How far a bit has come is told by how much has left since.
// Lights a pipe, long meters, at eight places (wave) by how hot the gas there looks. a: where its cylinder is in its cycle, swept: how far it came since the last picture. The three chambers of a rotor (share) push into one pipe.
const puff = new Float32Array(8);
function runDown(m, snap, long, a, swept, share, wave) {
  const s = m.spec, full = s.liters * share / (s.cyl.length * 1000) / (Math.PI / 4 * s.headerDia ** 2 * long) / 294, ms = m.cycle / PLACES / Math.max(1, snap[S.rpm] * 0.006), n = clamp(Math.ceil(swept / 24), 1, 8); puff.fill(0);      // full: how much of the pipe a cylinder full of outside air takes up, for each degree K
  for (let j = 0; j < n; j++) {
    const f = wrap(a - swept * (j + 0.5) / n) / 720 * PLACES; let p = Math.floor(f) % PLACES, part = f - p, come = 0, k = 0, cool = 1;
    for (let q = 0; q < 2 * PLACES && k < 8; q++) {
      let out = 0, on = 0, warm = 0; for (let u = 0; u < share; u++) { const o = S.notes + (p + u * PLACES / share) % PLACES * GASES, v = snap[o + 5]; out += v; if (v > 0) { on += v; warm += v * (snap[o + 1] - 420); } }
      const T = 420 + (on > 0 ? warm / on * cool : 0); come += out * part * 8 / 180 * T * full; for (; k < 8 && come > (k + 0.5) / 8; k++) puff[k] += 1.25 * clamp((T - 450) / 2150) ** 0.6 / n;
      cool *= Math.exp(-ms * part / 50); part = 1; p = (p + PLACES - 1) % PLACES;
    }
  }
  for (let k = 0; k < 8; k++) wave[k] = Math.max(wave[k], puff[k]);
}
// The light of all of the picture. How brightly cylinder h burns, or the brightest of the chambers of rotor h, turn degrees past the top where it fires; and its header, wave, lit by what has left.
export function shineGas(m, st, h, share, turn, wave) {
  if (m.awake < 0.01) return 0; const snap = st.gas, by = share > 1 ? 2 / 3 : 720 / m.cycle, swept = span(m, st, 720); let bright = 0;
  for (let k = 0; k < share; k++) { ask(m, snap, h * share + k, here, wrap((turn - k * 360) * by), swept); bright = Math.max(bright, seen.lit * seen.hot ** 3 * m.awake); }
  runDown(m, snap, m.spec.cyl[h * share].header, wrap(turn * by), swept, share, wave); return bright;
}
// The piston of cylinder c stands at crown, and the crank at deg.
export function moveGas(m, st, c, crown, deg) {
  const { A, B, D } = m, { u, ex, o } = c, q = m.gas[c.i], it = q.space, h = it.home, r = m.gasR, tall = D + B * ROOF - crown, H = tall / r, by = 720 / m.cycle; set(m, st, q, c.i, deg - c.fire, by, H, Math.hypot(1.1, H) + Math.hypot(it.g[20], it.g[22]));
  for (let j = 0; j < 3; j++) { h[j] = A[j] * r; h[4 + j] = u[j] * tall; h[8 + j] = ex[j] * r; h[12 + j] = o[j] + u[j] * crown; }
  if (m.awake > 0.01) q.ports.forEach((p) => { const { e } = p, w = p.g, f = (e ? seen.out * seen.lit * 1.3 : seen.in * 0.95) * m.awake; w[e ? 4 : 0] = f; w[5] = seen.hot; w[2] = e ? -it.g[11] * 2 : it.g[2] * 2; w[23] = it.g[23]; w[26] = it.g[26]; p.hide = f * (e ? seen.hot : 1) < 0.004; });
  if (q.pocket) { const p = q.pocket, w = p.g; for (let j = 0; j < 12; j++) w[j] = it.g[j]; w[8] *= 1.2; w[9] *= 1.2; w[1] = 9; w[23] = it.g[23]; w[25] = it.g[25]; w[26] = it.g[26]; w[27] = 0.3; for (let j = 28; j < 31; j++) w[j] = it.g[j]; p.hide = it.hide; }
  const s = spark(m, st, q, c.i, by, deg); if (m.awake > 0.01) shineOn(q, s, q.lamp, q.under, mad(o, u, D + B * ROOF - Math.min(tall * 0.5, B * 0.3)), 0.4 * B);
}
// The light of a space on the parts around it (l), from at, half as strong a reach away; and on what its fire burns against (u). There the fire itself shows, so that part gets
// less of its light, and daylight hardly gets there at all.
const COLOR = new Float32Array(3);
function shineOn(q, s, l, u, at, reach) {
  const g = q.space.g, b = Math.max(0, g[7]) * Math.min(1, g[8]) * 0.8, f = Math.min(1, g[4]) * Math.min(1, g[9]) * g[5]; flame(g[5], COLOR);
  l[0] = 0.75 * s + 0.16 * b + COLOR[0] * f; l[1] = 0.62 * s + 0.44 * b + COLOR[1] * f; l[2] = 1.10 * s + b + COLOR[2] * f; l.set(at, 4); l[7] = Math.min(1, (s + b) * 0.12 + g[4] * g[5] ** 4 * 0.6);
  u.set(l); for (let k = 0; k < 3; k++) u[k] -= COLOR[k] * f * 0.8; u[3] = reach ** -2; l[3] = Math.max(l[0], l[1], l[2]) > 0.004 ? u[3] : 0; u[8] = Math.min(0.88, f * 1.4 + g[0] * 0.6); return s + f;
}
// The chambers of rotor w, whose middle is at up and out, its face for the first chamber looking along at, and the crank at deg.
const SIDE = new Float32Array(12), FACE = new Float32Array(12);
export function moveChambers(m, st, w, up, out, at, size, wide, deg) {
  let best = 0; w.it.lamp.fill(0);
  for (let k = 0; k < 3; k++) {
    const i = w.r * 3 + k, q = m.gas[i], g = q.space.g, turn = deg - w.phase - k * 360, b = at + k * 120 * RAD; set(m, st, q, i, turn, 2 / 3, wide / size, 1.1);
    g[0] *= 1.8; g[4] *= 1.8; g[28] = up / size; g[29] = out / size; g[30] = Math.cos(b); g[31] = Math.sin(b); const s = spark(m, st, q, i, 2 / 3, deg, k);
    if (m.awake > 0.01) { const f = shineOn(q, s, SIDE, FACE, [w.x, up + g[30] * size * 0.62, out + g[31] * size * 0.62], 0.5 * size); if (f > best) { best = f; w.it.lamp.set(FACE); } }                     // the rotor is lit by the brightest of its three
  }
}
