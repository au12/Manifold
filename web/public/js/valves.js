// The valves and what works them: camshafts over the head, or one in the block with pushrods and rockers, or under side valves.
// Every lobe is cut from the engine's own valve timing, and every valve rides on the lobe that is drawn.
import { S } from './audio.js';
import { Geo } from './gl.js';
import { RAD, add, cross, dot, frame, len, mad, mul, norm, sub } from './math.js';
import { BRASS, COLD, IRON, RUST, STEEL, X, Y, Z, rod } from './pipes.js';

const STEPS = 240;                                                       // places in two turns of the crank at which a lobe's lift is kept

// A cam: its outline as [angle from the first nose, radius], and how far it lifts a follower whose foot reaches w to either side.
// A valve is open for so many degrees of the cam. Noses are spread evenly; one pushes each valve every two turns of the crank.
function cam(base, lift, open, w, noses = 1) {
  const every = 360 / noses, half = open / 2 - Math.asin(w / base) / RAD, on = 20, off = noses > 1 ? 7 : 14, line = [], table = new Float32Array(STEPS + 1);
  for (let n = 0; n < noses; n++) { for (let j = 0; j <= on; j++) { const a = (j / on * 2 - 1) * half; line.push([n * every + a, base + lift * Math.cos(a / half * Math.PI / 2) ** 2]); } for (let j = 1; j < off; j++) line.push([n * every + half + (every - 2 * half) * j / off, base]); }
  for (let i = 0; i <= STEPS; i++) {
    const at = i / STEPS * every * RAD, p = line.map(([a, r]) => [Math.sin(a * RAD - at) * r, Math.cos(a * RAD - at) * r]); let top = 0;
    p.forEach(([x0, y0], k) => { const [x1, y1] = p[(k + 1) % p.length]; if (Math.min(x0, x1) > w || Math.max(x0, x1) < -w || y0 + y1 < 0) return; for (const x of [Math.max(-w, Math.min(w, x0)), Math.max(-w, Math.min(w, x1))]) top = Math.max(top, Math.abs(x1 - x0) < 1e-12 ? Math.max(y0, y1) : y0 + (y1 - y0) * (x - x0) / (x1 - x0)); });
    table[i] = Math.max(0, top - base);
  }
  return { line, table };
}

export function fitValves(m) {
  const { B, A, S, D, place, radial, vr, vee, flat, spec: s } = m, turn = m.cycle === 360 ? 360 : 720, four = s.valves !== 2, rods = s.train === 1, side = s.train === 2;
  const end = rods && (radial || (vee && m.across)), row = side || (!end && (rods || !four)), to = flat ? 1 : -1;        // end: pushrods stand in front of the cylinder. row: intake and exhaust one behind the other. to: the side of the exhaust the pushrods are on
  const gap = B * (four ? 0.21 : 0.235), xs = four ? [-B * (row ? 0.21 : 0.19), B * (row ? 0.21 : 0.19)] : [0], vl = B * 0.59, foot = B * 0.028, bridge = four && rods ? B * 0.05 : 0, tip = vl + B * 0.04 + bridge, lift = B * 0.12, long = vl * 0.40;
  const pair = (g) => { const o = new Geo(); for (const x of xs) o.put(g, frame(row ? [0, 0, x] : [x, 0, 0], X, Y, Z)); return o; };
  const valve = [0, 1].map((e) => { const r = B * (four ? (e ? 0.145 : 0.165) : (e ? 0.185 : 0.21)), g = pair(new Geo().lathe([[0, 0], [r, 0], [r, 0], [r * 0.95, B * 0.03], [B * 0.035, B * 0.12], [foot, vl - B * 0.055], [foot, vl - B * 0.055], [B * 0.07, vl - B * 0.055], [B * 0.07, vl - B * 0.02], [foot, vl - B * 0.02], [foot, vl + B * 0.04], [0, vl + B * 0.04]], 14)); if (bridge) g.box(0, tip - bridge / 2, 0, row ? B * 0.09 : B * 0.48, bridge, row ? B * 0.52 : B * 0.09); return m.mesh(g); });
  const coil = []; for (let j = 0; j <= 45; j++) { const a = j / 45 * Math.PI * 2 * 4.5; coil.push([Math.cos(a) * B * 0.075, j / 45, Math.sin(a) * B * 0.075]); } const spring = place.length <= 8 ? m.mesh(pair(new Geo().tube(coil, B * 0.011, 4, 54))) : null;

  // where each valve stands. A two-stroke that breathes in through its wall has exhaust valves only.
  m.coil = long; m.row = row; m.to = to; m.valves = place.flatMap((c) => [-1, 1].map((q) => {                                      // e: 0 intake, 1 exhaust
    const e = q > 0 || s.uniflow ? 1 : 0, x = row ? q * gap : 0, up = side ? mul(c.u, -1) : norm(mad(c.u, c.ex, row ? (rods ? to * 0.15 : 0) : q * 0.20)), seat = side ? m.by(c, D - B * 0.03, B * 0.80, x) : m.by(c, D + B * 0.08, row ? 0 : q * gap, x), z = cross(A, up), look = { cyl: c.i, e, out: mul(c.u, side ? 0.36 : 0.75) };
    const it = m.add('valve', valve[e], frame(seat, A, up, z), { ...look, color: e ? RUST : COLD, rough: 0.3, quick: true }), sp = spring && m.add('spring', spring, frame(mad(seat, up, vl * 0.50), A, mul(up, long), z), { ...look, quick: true });
    return { c, e, it, sp, seat, up, x, top: mad(seat, up, tip), mid: c.fire + ((e ? s.evo + s.evc : s.ivo + s.ivc)) / 2, k: 1 };
  }));

  // ---- camshafts. A lobe's nose points at its valve when that valve should be furthest open.
  const wide = B * (end ? 0.034 : four && !rods ? 0.055 : 0.07), noses = radial ? 4 : 1, rate = radial ? -1 / 8 : 360 / turn, base = B * (radial ? 0.95 : 0.10), k = side || end || !rods ? 1 : 1.5;        // k: how much further the rocker moves the valve
  const open = [s.ivc - s.ivo, s.evc - s.evo], cams = open.map((o) => cam(base, lift / k, o * Math.abs(rate), foot, noses)), flatOf = (p) => mad(p, A, -dot(p, A));
  const shaft = (list, at, way, o) => {
    const g = new Geo(), x = list.map((v) => v.camX), lo = Math.min(...x), hi = Math.max(...x), more = B * (end ? 0.06 : vr ? 0.2 : 0.28), gear = B * (rods || side ? 0.21 : 0.17);
    if (radial) g.put(new Geo().lathe([[base * 0.78, lo - B * 0.05], [base * 0.9, lo - B * 0.05], [base * 0.9, hi + B * 0.05], [base * 0.78, hi + B * 0.05], [base * 0.78, lo - B * 0.05]], 40), frame([0, 0, 0], Y, X, Z));
    else { rod(g, [lo - more, 0, 0], [hi + more, 0, 0], B * 0.055, 12); if (!end) g.put(new Geo().lathe([[0, 0], [gear, 0], [gear, 0], [gear, B * 0.05], [gear, B * 0.05], [0, B * 0.05]], 22), frame([lo - more, 0, 0], Y, X, Z)); }
    for (const [i, v] of list.entries()) {
      const d = way(v), nose = Math.atan2(dot(d, S), d[1]) - v.mid * rate * RAD; v.lift = cams[v.e].table; if (radial && i > 1) continue;                // a star's nine valves share one ring of lobes
      const line = cams[v.e].line.map(([a, r]) => { const t = nose + a * RAD; return [Math.sin(t) * r, Math.cos(t) * r]; }), each = !row && four && !rods ? xs : [0];
      for (const q of each) { if (radial) { const inner = line.map(([a, b]) => { const l = Math.hypot(a, b) / base / 0.8; return [a / l, b / l]; }); g.put(new Geo().band(line, inner, -wide, wide), frame([v.camX, 0, 0], Z, Y, X)); } else g.put(new Geo().extrude(line, -wide, wide, true, [0, 0]), frame([v.camX + q, 0, 0], Z, Y, X)); }
    }
    m.turns(m.add('camshaft', m.mesh(g), m.still(), { color: BRASS, rough: 0.3, ...o }), rate, at);
  };
  if (!rods && !side) {
    for (const lane of new Set(place.map((c) => c.lane))) for (const e of row ? [-1] : [0, 1]) {
      const list = m.valves.filter((v) => v.c.lane === lane && (e < 0 || v.e === e)); for (const v of list) v.camX = v.c.x + v.x; shaft(list, flatOf(mad(list[0].top, list[0].up, base)), (v) => mul(v.up, -1), { out: mul(list[0].c.u, 0.95), sign: list[0].c.sign, e });
    }
    return;
  }
  // one camshaft in the block
  const C = m.cam, rocker = {}, push = {}, thick = B * (end ? 0.048 : 0.065);
  m.valves.forEach((v, i) => {
    const { c, e, top } = v, out = { cyl: c.i, e }; let P = top;
    if (end) { const x = radial ? -B * (e ? 0.70 : 0.80) : m.long + B * (0.08 + 0.10 * (e * 2 + (i >> 1))); v.camX = x; P = mad(mad(top, A, x - dot(top, A)), c.u, -B * 0.02); } else { v.camX = c.x + v.x; if (!side) P = mad(mad(top, c.ex, to * B * (flat || s.uniflow ? 0.46 : 0.33)), c.u, -B * 0.02); }
    const d = norm(sub(flatOf(P), C)), from = add(mad(C, d, base), mul(A, v.camX)), l = len(sub(P, from)); v.way = d;
    push[l.toFixed(4)] ||= m.mesh(new Geo().lathe([[0, 0], [foot, 0], [thick, B * 0.035], [thick, B * 0.24], [thick, B * 0.24], [B * 0.034, B * 0.25], [B * 0.03, l - B * 0.05], [B * 0.045, l - B * 0.04], [B * 0.03, l - B * 0.005], [0, l]], 12));
    v.push = { it: m.add('pushrod', push[l.toFixed(4)], frame(from, A, d, cross(A, d)), { ...out, color: STEEL, rough: 0.25, out: side ? mul(c.u, 0.18) : end ? add(mul(c.u, 0.5), mul(A, radial ? -0.15 : 0.25)) : mul(c.u, 0.5), quick: true }), at: from, d };
    if (side) return;
    // the rocker: up at one end, down at the other
    const g = norm(mad(sub(P, top), c.u, -dot(sub(P, top), c.u))), arm = dot(sub(P, top), g), a = arm * k / (k + 1), n = cross(c.u, g), Q = mad(mad(top, g, a), c.u, B * 0.045), t = [-a, -B * 0.045], p = [arm - a, dot(sub(P, Q), c.u)], key = `${a.toFixed(4)}`, w = B * 0.034; v.k = k;
    rocker[key] ||= m.mesh((() => { const o = new Geo(), h = B * 0.05; o.put(new Geo().extrude([[t[0] - B * 0.03, t[1]], [t[0] + B * 0.03, t[1]], [0, -B * 0.03], [p[0] - B * 0.03, p[1]], [p[0] + B * 0.03, p[1]], [p[0] + B * 0.03, p[1] + h], [0, B * 0.06], [t[0] - B * 0.03, t[1] + h]], -w, w, true, [0, 0]), frame([0, 0, 0], Z, Y, mul(X, -1))); return rod(o, [-B * 0.09, 0, 0], [B * 0.09, 0, 0], B * 0.038, 12); })());
    v.rock = { it: m.add('rocker', rocker[key], frame(Q, n, c.u, g), { ...out, color: IRON, rough: 0.3, out: mul(c.u, 0.95), quick: true }), u: c.u, g, arm: a };
  });
  shaft(m.valves, C, (v) => v.way, { out: radial ? [-0.45, 0, 0] : end ? mul(A, 0.4) : flat ? [0, -0.8, 0] : vee ? [0, 0.12, 0] : mul(S, side ? 0.5 : -0.5) });
}

export function moveValves(m, deg) {
  const propped = m.spec.hitMiss && m.st.gas && m.st.gas[S.propped] > 0;             // its governor holds the exhaust valve open, and with no vacuum the other one stays shut
  for (const v of m.valves) {
    const f = (deg - v.mid) / (m.cycle === 360 ? 360 : 720), q = (f - Math.floor(f)) * STEPS, i = Math.min(STEPS - 1, Math.floor(q)), h = propped ? v.e * v.lift[0] : v.lift[i] + (v.lift[i + 1] - v.lift[i]) * (q - i), open = h * v.k, { seat, up } = v; let o = v.it.home;
    o[12] = seat[0] - up[0] * open; o[13] = seat[1] - up[1] * open; o[14] = seat[2] - up[2] * open;
    if (v.sp) { const l = m.coil - open; o = v.sp.home; o[4] = up[0] * l; o[5] = up[1] * l; o[6] = up[2] * l; }
    if (v.push) { const { at, d } = v.push; o = v.push.it.home; o[12] = at[0] + d[0] * h; o[13] = at[1] + d[1] * h; o[14] = at[2] + d[2] * h; }
    if (v.rock) { const { u, g, arm } = v.rock, t = -open / arm, c = Math.sqrt(1 - t * t); o = v.rock.it.home; for (let r = 0; r < 3; r++) { o[4 + r] = u[r] * c + g[r] * t; o[8 + r] = g[r] * c - u[r] * t; } }
  }
}
