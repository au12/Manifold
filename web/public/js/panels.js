// The instruments: firing order, cylinder pressure, spectrum, the exhaust from end to end, and a sound's fingerprint.
// The phone apps draw the same ones from apps/phone/sheet.hpp. Change both together.
import { S } from './audio.js';
import { PART } from './model.js';
import { Board, el } from './ui.js';
import { clamp, css, heat, heatCss, mix, mix3 } from './math.js';

const NOTES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];
export const noteOf = (hz) => { if (hz < 16) return ''; const n = Math.round(12 * Math.log2(hz / 440) + 69); return NOTES[((n % 12) + 12) % 12] + (Math.floor(n / 12) - 1); };
export const perTurn = (e) => (e.kind === 'two-stroke' ? 1 : e.kind === 'rotary' ? e.cyl.length / 3 : e.cyl.length / 2);
export const cycleOf = (e) => (e.kind === 'two-stroke' ? 360 : e.kind === 'rotary' ? 1080 : 720);
const INK = '#eeebe2', QUIET = '#8b9ba0', LINE = 'rgba(120,140,146,.28)', FONT = '500 12px Barlow, sans-serif', HEATS = [], hot = (t) => HEATS[Math.round(clamp(t) * 48)] ||= heatCss(Math.round(clamp(t) * 48) / 48, 1);

// How long an eye still sees what was there, in seconds. What moves too fast to follow is drawn as the trace it leaves for that long.
const EYE = 0.020;

// ---- the firing order -------------------------------------------------------------------------------------------------
// The cylinders seen from above, where they stand in the engine. Each lights up as it burns, and for as long as it has its turn a spark
// runs from it to the one that fires next. The angle is that of the engine in the picture, so both show the same thing at the same
// moment. What the simulation reports decides how a cylinder burned: well, late, or not at all.
const EDGE = '#47565c', BORE = '#1e2629', PALE = [1, 0.824, 0.478], late = (t, a) => css(mix3(heat(t), PALE, 0.6), a), warm = (t, a) => heatCss(clamp(t), a);
export class Order {
  constructor(c) { this.b = new Board(c); this.clear(); }
  clear() { this.n = undefined; this.last = []; this.e = null; }
  // The newest events. Each comes as "so many seconds ago, this cylinder, this kind": 0 fired, 1 fired late, 2 no spark, 3 a pop in the exhaust. Says how many there were of each.
  take(snap) {
    const n = snap[S.events], fresh = this.n === undefined ? 0 : Math.min(32, (n - this.n + 0x100000) & 0xFFFFF), kinds = [0, 0, 0, 0]; this.n = n; this.now = snap[S.seconds];
    for (let i = fresh - 1; i >= 0; i--) { const o = S.event + i * 3, k = snap[o + 2]; kinds[k]++; if (k === 3) this.bank = snap[o + 1]; else this.last[snap[o + 1]] = { at: this.now - snap[o], kind: k }; } return kinds;
  }
  // Where every cylinder stands, and the way from each to the one that fires after it, round the others. Two banks are two rows and a star is a ring, unless there is too little height for it.
  plan(e, w, h) {
    this.e = e; this.w = w; this.h = h; const T = this.turn = e.kind === 'four-stroke' ? 720 : 360, seen = new Map(); this.burn = e.kind === 'rotary' ? 230 : T === 360 ? e.evo : 180;
    e.cyl.forEach((c, i) => { const f = c.fire % T, q = seen.get(c.num); if (q) { q.fire = Math.min(q.fire, f); q.from.push(i); } else seen.set(c.num, { num: c.num, fire: f, slot: c.slot, side: c.side, from: [i] }); });
    const R = this.R = [...seen.values()].sort((a, b) => a.fire - b.fire), n = R.length, star = e.layout === 'radial' && h >= 70, two = n > 2 && (e.layout === 'v' || e.layout === 'flat'), low = clamp((84 - h) / 30); let r;
    if (star) { r = Math.min(14, h * 0.115); const q = h / 2 - r - 2; for (const c of R) { const a = (c.num - 1) / n * Math.PI * 2 - Math.PI / 2; c.x = w / 2 + Math.cos(a) * q; c.y = h / 2 + Math.sin(a) * q; } }
    else {
      const slots = two ? Math.max(...R.map((c) => c.slot)) + 1 : n, off = two ? mix(0.36, 0.5, low) : 0, step = Math.min((w - 10) / (slots + off), h * (two ? mix(0.47, 0.72, low) : 0.66)), x0 = w / 2 - step * (slots - 1 + off) / 2; r = Math.min(step * 0.405, h * (two ? mix(0.185, 0.20, low) : 0.24));
      for (const c of R) { const k = two ? c.slot : e.layout === 'radial' ? c.num - 1 : c.slot + c.side; c.x = x0 + step * (k + (two && c.side ? off : 0)); c.y = !two ? h / 2 : c.side ? h - r - 3 : r + 3; }
    }
    this.r = r; const g = r + 3.5;                                                     // the way keeps clear of the two it joins
    R.forEach((c, i) => {
      const d = R[(i + 1) % n], { x: ax, y: ay } = c, { x: bx, y: by } = d, dx = bx - ax, dy = by - ay, l = Math.hypot(dx, dy) || 1, on = Math.sign(dx); c.gap = (d.fire - c.fire + T) % T || T; c.way = null; if (n < 2) return; let p;
      if (star) { const mx = mix((ax + bx) / 2, w / 2, 0.45), my = mix((ay + by) / 2, h / 2, 0.45), la = Math.hypot(mx - ax, my - ay), lb = Math.hypot(mx - bx, my - by); p = [ax + (mx - ax) / la * g, ay + (my - ay) / la * g, mx, my, mx, my, bx + (mx - bx) / lb * g, by + (my - by) / lb * g]; }
      else if (!two) { const up = dx > 0 ? -1 : 1, y0 = g * Math.cos(0.62), far = Math.min(h / 2 - 6, r + 9 + Math.abs(dx) * 0.10), over = ay + up * (far - y0 / 4) / 0.75, s = on * g * Math.sin(0.62); p = [ax + s, ay + up * y0, ax + dx * 0.30, over, bx - dx * 0.30, over, bx - s, ay + up * y0]; }        // over the others on the way out, under them on the way back
      else if (c.side !== d.side && Math.abs(dx) < r * 2.6) { const ux = dx / l * g, uy = dy / l * g, x0 = ax + ux, y0 = ay + uy, x1 = bx - ux, y1 = by - uy; p = [x0, y0, mix(x0, x1, 1 / 3), mix(y0, y1, 1 / 3), mix(x0, x1, 2 / 3), mix(y0, y1, 2 / 3), x1, y1]; }
      else { const a = c.side ? -1 : 1, b = d.side ? -1 : 1, y0 = ay + a * g, y1 = by + b * g, dip = a === b ? h / 2 + a * 2 : h / 2; p = [ax, y0, ax + dx * 0.12, mix(y0, dip, 1.35), bx - dx * 0.12, mix(y1, dip, 1.35), bx, y1]; }                                    // between the two rows
      const N = 26, X = [], Y = [], L = [0]; for (let k = 0; k <= N; k++) { const t = k / N, u = 1 - t, A = u * u * u, B = 3 * u * u * t, C = 3 * u * t * t, D = t * t * t; X.push(A * p[0] + B * p[2] + C * p[4] + D * p[6]); Y.push(A * p[1] + B * p[3] + C * p[5] + D * p[7]); if (k) L.push(L[k - 1] + Math.hypot(X[k] - X[k - 1], Y[k] - Y[k - 1])); } c.way = { X, Y, L, l: L[N] };
    });
  }
  // How a cylinder burned when it last had the chance; 4 if it has not been given fuel since.
  burned(c, snap) { let q = null; for (const i of c.from) { const l = this.last[i]; if (l && (!q || l.at > q.at)) q = l; } return q && (this.now - q.at + 1000) % 1000 <= Math.max(0.12, snap[S.cycle] / 6 / Math.max(snap[S.rpm], 60) * 2.4) ? q.kind : 4; }
  // turned: the angle of the crank in the picture; speed: how fast it turns there, in degrees a second.
  draw(e, snap, turned, speed, load) {
    const b = this.b, x = b.open(); if (!x) return; if (this.e !== e || this.w !== b.w || this.h !== b.h) this.plan(e, b.w, b.h); const { R, turn: T, burn, r } = this, k = clamp(r / 19, 0.6, 1.5), v = Math.max(speed, 1), even = clamp(2 - T / v / 0.02);      // even: at high revs an eye only sees the mean
    for (const c of R) {
      c.kind = this.burned(c, snap); const a = ((turned - c.fire) % T + T) % T, glow = T / v / 0.075; c.at = a; c.light = c.kind === 4 ? 0 : mix(Math.max(a < burn ? 1 - 0.5 * a / burn : 0.5 * Math.exp(-(a - burn) / 70), Math.exp(-a / v / 0.075)), (1 - Math.exp(-glow)) / glow, even) * (0.62 + 0.38 * load);
      if (!c.way || c.kind > 1) continue; const { X, Y, L, l } = c.way, tail = Math.max(speed * EYE, c.gap * 0.30), faint = Math.min(1, Math.pow(c.gap * 1.4 / tail, 1.4)), mean = tail / T * (1 - Math.exp(-T / tail)), hot = c.kind ? late : warm;
      const to = a / c.gap * l, near = a < c.gap ? clamp(1.6 - speed / 60 / c.gap) : 0; let j = 1; while (j < X.length - 1 && L[j] < to) j++; const t = clamp((to - L[j - 1]) / (L[j] - L[j - 1])), px = mix(X[j - 1], X[j], t), py = mix(Y[j - 1], Y[j], t);     // near: whether you could follow the spark itself
      x.lineCap = 'butt'; for (let q = 1; q < X.length; q++) { const here = q === j && near > 0.02, age = here ? 0 : a - L[q] / l * c.gap, f = mix(Math.exp(-(age < 0 ? age + T : age) / tail), mean, even) * faint; if (f < 0.03) continue; x.strokeStyle = hot(0.38 + 0.6 * f, f); x.lineWidth = (1.2 + 2.2 * f) * k; x.beginPath(); x.moveTo(X[q - 1], Y[q - 1]); x.lineTo(here ? px : X[q], here ? py : Y[q]); x.stroke(); }
      if (near > 0.02) { this.shine(x, px, py, 9 * k, [0, warm(1, 0.9 * near)], [0.3, warm(0.8, 0.5 * near)], [1, warm(0.4, 0)]); this.disc(x, px, py, 2.6 * k, `rgba(255,248,234,${near})`); }
    }
    for (const c of R) this.bore(x, c, r);
  }
  // One bore: iron while it rests, lit from the middle while it burns, blue at the edge when there was no spark.
  bore(x, { x: X, y: Y, num, kind, light }, r) {
    const l = kind < 2 ? light : 0, hot = kind === 1 ? late : warm; if (l > 0.04) this.shine(x, X, Y, r * 1.6, [0.44, hot(0.35 + 0.45 * l, 0.40 * l)], [1, hot(0.2, 0)]); this.disc(x, X, Y, r, BORE);
    if (l > 0.02) this.shine(x, X, Y, r, [0, hot(0.42 + 0.56 * l, Math.min(1, l * 1.5))], [0.55, hot(0.30 + 0.50 * l, Math.min(1, l * 1.4))], [1, hot(0.12 + 0.42 * l, Math.min(1, l * 1.2))]);
    x.beginPath(); x.arc(X, Y, r, 0, 7); x.lineWidth = kind === 2 ? 1.25 + light : 1.25; x.strokeStyle = kind === 2 ? `rgba(143,204,230,${0.3 + 0.7 * light})` : l > 0.05 ? hot(0.35 + 0.35 * l, 0.35 + 0.65 * l) : EDGE; x.stroke();
    const size = r * 1.05; x.font = `600 ${size}px "Barlow Condensed", sans-serif`; x.textAlign = 'center'; x.textBaseline = 'alphabetic'; x.fillStyle = l > 0.5 ? '#1d0f07' : INK; x.fillText(String(num), X, Y + size * 0.35);
  }
  disc(x, X, Y, r, c) { x.beginPath(); x.arc(X, Y, r, 0, 7); x.fillStyle = c; x.fill(); }
  // Light round a point, through some colours to the edge.
  shine(x, X, Y, r, ...stops) { const g = x.createRadialGradient(X, Y, 0, X, Y, r); for (const [t, c] of stops) g.addColorStop(t, c); this.disc(x, X, Y, r, g); }
}

// ---- pressure against volume in cylinder 1, one whole cycle. A dot runs round it with the piston in the picture, and leaves its trace -------
export class Pressure {
  constructor(c) { this.b = new Board(c); this.max = 20; this.X = new Float32Array(181); this.Y = new Float32Array(181); }
  draw(e, snap, turned, speed) {
    const b = this.b, x = b.open(); if (!x) return 0; const { w, h } = b, N = 180, cyc = e.kind === 'two-stroke' ? 360 : 720, { X, Y } = this; let top = 0; for (let i = 0; i < N; i++) if (snap[S.pv + i] > top) top = snap[S.pv + i];
    this.max = Math.max(top * 1.03, this.max + (Math.max(top * 1.08, 8) - this.max) * 0.05); const M = this.max, rl = e.rod / e.stroke * 2, vc = 1 / (e.compression - 1), at = (p) => h - 4 - Math.pow(clamp(p / M), 0.62) * (h - 10);
    if (this.e !== e || this.w !== w) { this.e = e; this.w = w; for (let i = 0; i <= N; i++) { const a = (i % N) / N * cyc * Math.PI / 180, s = e.kind === 'rotary' ? (1 - Math.cos(a)) / 2 : (1 + rl - Math.cos(a) - Math.sqrt(rl * rl - Math.sin(a) ** 2)) / 2; X[i] = 4 + (s + vc) / (1 + vc) * (w - 8); } }
    x.fillStyle = LINE; x.fillRect(4, at(1.013), w - 8, 1); x.lineWidth = 2; x.lineCap = x.lineJoin = 'round'; let was = -1;
    for (let i = 0; i <= N; i++) { const p = snap[S.pv + i % N], c = Math.round((0.40 + 0.6 * Math.sqrt(clamp(p / M))) * 24); Y[i] = at(p); if (!i) { x.beginPath(); x.moveTo(X[0], Y[0]); was = c; continue; } x.lineTo(X[i], Y[i]); if (c !== was) { x.strokeStyle = hot(was / 24); x.stroke(); x.beginPath(); x.moveTo(X[i], Y[i]); was = c; } } x.strokeStyle = hot(was / 24); x.stroke();     // one line for each run of a colour
    const f = (((turned - e.cyl[0].fire) % cyc) + cyc) % cyc / cyc * N, i = Math.floor(f), t = f - i, px = mix(X[i], X[i + 1], t), py = mix(Y[i], Y[i + 1], t), near = clamp(1.6 - speed / 60 / 180);
    const tail = Math.max(speed * EYE / cyc * N, 0.01), faint = Math.min(1, 45 / tail), level = (age) => Math.round(Math.exp(-age / tail) * faint * 12); let c = level(t); x.lineWidth = 3.2; x.lineCap = 'butt'; x.beginPath(); x.moveTo(px, py);
    for (let k = 0; k < N && c; k++) { const j = (i - k + N) % N, q = level(t + k + 1); x.lineTo(X[j], Y[j]); if (q === c && k < N - 1) continue; x.strokeStyle = `rgba(238,235,226,${c / 15})`; x.stroke(); x.beginPath(); x.moveTo(X[j], Y[j]); c = q; }        // its trace, a line for each step in brightness
    if (near > 0.02) { x.fillStyle = `rgba(238,235,226,${near})`; x.beginPath(); x.arc(px, py, 4, 0, 7); x.fill(); } return top;
  }
}

// ---- what you hear, low notes left. The orange lines are the firing note and its multiples ------------------------------------
export class Spectrum {
  constructor(c) { this.b = new Board(c); this.pk = []; }
  draw(sound, e, rpm, dt) {
    const b = this.b, x = b.open(), an = sound.scope, hz = rpm / 60 * perTurn(e); if (!x || !an) return hz; const { w } = b, h = b.h - 19, U = (f) => Math.log(f / 30) / Math.log(300);
    const d = this.d ||= new Float32Array(an.frequencyBinCount); an.getFloatFrequencyData(d); const bin = an.context.sampleRate / an.fftSize, n = Math.floor(w / 2);
    x.font = FONT; x.textBaseline = 'middle'; x.textAlign = 'center'; for (const f of [100, 1000]) { const X = U(f) * w; x.fillStyle = LINE; x.fillRect(X, 0, 1, h); x.fillStyle = QUIET; x.fillText(f === 1000 ? '1 kHz' : '100 Hz', X, b.h - 6); }
    if (hz > 30) for (let k = 1; k <= 6; k++) { const X = U(hz * k) * w; if (X < w) { x.fillStyle = `rgba(240,105,42,${0.75 / k})`; x.fillRect(X - 0.75, 0, 1.5, h); } }
    if (this.w !== w) { this.w = w; this.f = Float32Array.from({ length: n + 2 }, (_, i) => 30 * Math.pow(300, i / n) / bin); this.pk = new Float32Array(n + 1); }
    x.beginPath(); x.moveTo(0, h);
    for (let i = 0; i <= n; i++) { const a = this.f[i], z = Math.max(a + 1, this.f[i + 1]), q = Math.floor(a); let m = -200; if (z - a <= 1.01) m = mix(d[q] ?? -200, d[q + 1] ?? -200, a - q); else for (let k = q; k < z; k++) if (d[k] > m) m = d[k]; const y = clamp((m + 96) / 82); this.pk[i] = Math.max(y, this.pk[i] - dt * 0.6); x.lineTo(i / n * w, h - y * h); }
    x.lineTo(w, h); x.fillStyle = 'rgba(238,235,226,.16)'; x.fill(); x.beginPath(); for (let i = 0; i <= n; i++) { const y = h - this.pk[i] * h; if (i) x.lineTo(i / n * w, y); else x.moveTo(0, y); } x.strokeStyle = INK; x.lineWidth = 1.5; x.lineJoin = 'round'; x.stroke(); return hz;
  }
}

// ---- the exhaust from port to tip, with the pressure in it, and a flash towards its end at every pop. Buttons over the parts open the garage --------------------------------
export class Strip {
  constructor(c, box, onPart) { this.b = new Board(c); this.box = box; this.onPart = onPart; this.sec = []; }
  set(sections, groups) { this.sec = sections; this.groups = groups; this.w = 0; }
  layout(w, h) {
    const y = this.y = this.box ? (h - 16) / 2 : h / 2, most = Math.min(25, y - 1), L = w * 0.11, weigh = (q) => (q.part === PART.Turbo ? 0.62 : q.part === PART.Tip ? 0.45 : 0.30 + 0.75 * Math.pow(q.len, 0.6)), sum = this.sec.reduce((t, q) => t + weigh(q), 0); let x = L; const max = Math.max(...this.sec.map((q) => q.dia)), main = (this.sec.find((q) => q.part === PART.Pipe || q.part === PART.Collector) || this.sec[0])?.dia || 0.06;
    this.at = this.sec.map((q) => { const l = weigh(q) / sum * (w - L - 6), r = clamp(q.dia / main * 7, 3.5, Math.min(most, 7 * max / main)); const o = { q, x, l, r }; x += l; return o; }); this.L = L; this.w = w; this.h = h; if (!this.box) return;
    const span = (g) => { if (g.key === 'manifold') return [0, L]; const m = this.at.filter((a) => g.parts.includes(a.q.part)); if (m.length) return [m[0].x, m.at(-1).x + m.at(-1).l]; const f = this.at.find((a) => a.q.part === PART.Pipe) || this.at[0]; if (g.key === 'cat') return [f.x, f.x + f.l * 0.5]; const t = this.at.at(-1); if (g.key === 'exit') return [t.x, t.x + t.l]; const mid = this.at.filter((a) => a.q.part === PART.Pipe).at(-1) || t; return g.key === 'mid' ? [mid.x - mid.l * 0.2, mid.x + mid.l * 0.45] : [mid.x + mid.l * 0.1, mid.x + mid.l]; };
    // A button as wide as its word, in narrow letters if they would not all fit, and then as wide as the part it stands for.
    const G = this.groups, room = w - 2 * (G.length - 1), t = this.b.x, widths = (font) => { t.font = font; return G.map((g) => Math.ceil(t.measureText(g.word).width) + 6); }, total = () => want.reduce((n, q) => n + Math.min(q, wide), 0);
    let want = widths('500 12px Barlow, system-ui, sans-serif'), wide = 200; const tight = total() > room; if (tight) want = widths('500 12.5px "Barlow Condensed", system-ui, sans-serif'); this.box.classList.toggle('tight', tight); while (wide > 30 && total() > room) wide--;
    const put = G.map((g, i) => { const [a, b] = span(g), l = Math.min(want[i], wide), left = clamp((a + b) / 2 - l / 2, 0, w - l); return { g, a, b, left, right: left + l }; }), shift = (p, d) => { p.left += d; p.right += d; };
    for (let i = 1; i < put.length; i++) shift(put[i], Math.max(0, put[i - 1].right + 2 - put[i].left));                 // no two on top of each other
    for (let i = put.length - 1, edge = w; i >= 0; i--) { shift(put[i], Math.min(0, edge - put[i].right)); edge = put[i].left - 2; }   // and none past the end
    put.forEach((p, i) => { p.left = Math.min(p.left, Math.max(p.a, i ? put[i - 1].right + 2 : 0)); p.right = Math.max(p.right, Math.min(p.b, i + 1 < put.length ? put[i + 1].left - 2 : w)); });
    this.box.replaceChildren(...put.map(({ g, left, right }) => el('button', { style: `left:${left}px;width:${right - left}px`, class: g.changed ? 'changed' : '', title: `${g.title}: ${g.now}. Click to change it`, onclick: () => this.onPart(g.key) }, el('span', {}, g.word))));
  }
  // st: the stage with the engine; picked: a part to point out, as a list of kinds.
  draw(e, snap, st, pace, picked) {
    const b = this.b, x = b.open(); if (!x || !this.sec.length) return; const { w, h } = b, { heat, load, flare } = st; if (w !== this.w || h !== this.h) this.layout(w, h); const y = this.y, slow = pace < 0.3 && snap;
    x.lineWidth = 1.4; const wave = (j, k) => (slow ? snap[S.pipe + j * 4 + k] * 5 : 0), n = e.cyl.length, cyc = cycleOf(e);
    // A pulse is drawn over the whole way it came while an eye still sees it, and so much fainter.
    const by = Math.min(st.speed * EYE / cyc, 1.2), thin = 1 / (1 / 700 + by * by / 6), faint = Math.pow(thin / 700, 0.3) * load;
    const pulse = (pos) => { if (slow) return 0; let s = 0; for (const c of e.cyl) { let a = (st.deg - c.fire) / cyc - by / 2 - 0.35 - pos * 0.6; a -= Math.floor(a); s += Math.exp(-a * a * thin) + Math.exp(-(a - 1) * (a - 1) * thin); } return s * faint; };
    const ports = e.kind === 'rotary' ? n / 3 : Math.min(n, 6);
    for (let i = 0; i < ports; i++) { const py = y + (i - (ports - 1) / 2) * Math.min(9, Math.min(44, y * 2 - 8) / ports); x.beginPath(); x.moveTo(4, py); x.bezierCurveTo(this.L * 0.55, py, this.L * 0.5, y, this.L, y); x.strokeStyle = hot(0.30 + heat * 0.45); x.lineWidth = 4.5; x.stroke(); }
    this.at.forEach((o, j) => {
      const { q, l, r } = o, X = o.x, f = X / w, t = heat * (0.72 - 0.6 * f), on = picked?.includes(q.part); x.beginPath();
      const body = q.part === PART.Muffler || q.part === PART.Resonator || q.part === PART.Cat || q.part === PART.Chamber;
      if (q.part === PART.Turbo) { x.rect(X, y - r, l, r * 2); x.moveTo(X + l * 0.4 + 16, y); x.arc(X + l * 0.4, y, 16, 0, 7); x.moveTo(X + l * 0.4 + 9, y); x.arc(X + l * 0.4, y, 9, 0, 7); } else if (body) x.roundRect(X + 1, y - r, l - 2, r * 2, Math.min(7, r * 0.6)); else if (q.part === PART.Tip) { x.moveTo(X, y - r * 0.8); x.lineTo(X + l, y - r); x.lineTo(X + l, y + r); x.lineTo(X, y + r * 0.8); x.closePath(); } else x.rect(X, y - r, l, r * 2);
      const g = x.createLinearGradient(X, 0, X + l, 0); for (let k = 0; k < 4; k++) { const v = slow ? wave(j, k) : pulse(f + (k + 0.5) / 4 * l / w), b = clamp(v); g.addColorStop((k + 0.5) / 4, b > 0.04 ? heatCss(0.36 + 0.5 * b, 0.25 + 0.75 * b) : v < -0.05 ? `rgba(120,185,215,${Math.min(0.5, -v)})` : 'rgba(60,72,78,.55)'); }
      x.fillStyle = 'rgba(30,38,42,.95)'; x.fill(); x.fillStyle = g; x.fill(); if (t > 0.2) { x.fillStyle = heatCss(t, (t - 0.2) * 0.7); x.fill(); } if (flare > 0.02 && f > 0.4) { x.fillStyle = heatCss(0.55 + 0.45 * flare, flare * (f - 0.4) * 1.6); x.fill(); } x.strokeStyle = on ? INK : picked?.length ? 'rgba(238,235,226,.45)' : 'rgba(238,235,226,.75)'; x.lineWidth = on ? 2.4 : 1.2; x.stroke();
      if (q.part === PART.Cat) { x.beginPath(); for (let k = 1; k < 6; k++) { x.moveTo(X + l * k / 6, y - r + 3); x.lineTo(X + l * k / 6, y + r - 3); } x.strokeStyle = 'rgba(238,235,226,.28)'; x.lineWidth = 1.2; x.stroke(); }
      if (q.valved && snap) { const a = (1 - snap[S.valve]) * Math.PI / 2, m = X + l / 2; x.beginPath(); x.moveTo(m - Math.cos(a) * r * 0.55, y - Math.sin(a) * r * 0.55); x.lineTo(m + Math.cos(a) * r * 0.55, y + Math.sin(a) * r * 0.55); x.strokeStyle = '#8fc3d9'; x.lineWidth = 2; x.stroke(); }
    });
  }
}

// ---- power against revs: the build, and stock behind it. A new measurement grows out of the last one --------------------------------
const round2 = (v) => { const s = 10 ** Math.max(0, Math.floor(Math.log10(v)) - 1); return Math.floor(v / s) * s; };      // where its axis starts: 1,600 for 1,632
export class Sheet {
  constructor(c) { this.b = new Board(c); this.now = null; }
  clear() { this.now = this.to = null; this.b.open(); }
  show(stock, now) { const top = Math.max(...stock.map((q) => q[1]), ...now.map((q) => q[1])) * 1.12; this.to = { stock, now, top }; this.from = this.now?.now.length === now.length ? this.now : { stock, now: stock.length === now.length ? stock : now, top }; this.t = 0; }
  draw(dt) {
    const b = this.b, dirty = b.fresh; if (!this.to || (this.t >= 1 && !dirty)) return; const x = b.open(); if (!x) return; this.t = Math.min(1, this.t + dt * 2.6); const u = 1 - (1 - this.t) ** 3, blend = (A, B) => B.map((q, i) => [mix(A[i]?.[0] ?? q[0], q[0], u), mix(A[i]?.[1] ?? q[1], q[1], u)]);
    const now = this.now = { stock: this.to.stock, now: blend(this.from.now, this.to.now), top: mix(this.from.top, this.to.top, u) }, { w } = b, h = b.h - 18, A = now.stock, B = now.now, r0 = round2(Math.min(A[0][0], B[0][0])), r1 = Math.max(A.at(-1)[0], B.at(-1)[0]), X = (r) => (r - r0) / (r1 - r0) * w, Y = (v) => h - v / now.top * (h - 6), n = (v) => Math.round(v).toLocaleString('en-US');
    x.font = FONT; x.textBaseline = 'alphabetic'; x.fillStyle = QUIET; x.textAlign = 'left'; x.fillText(`${n(r0)} rpm`, 0, b.h - 3); x.textAlign = 'right'; x.fillText(n(r1), w, b.h - 3); x.fillStyle = LINE; for (let q = 0; q <= 3; q++) x.fillRect(0, h - q / 3 * (h - 6), w, 1);
    const line = (d, c, l, dash) => { x.beginPath(); d.forEach(([r, v], i) => { const px = X(r), py = Y(v); if (!i) x.moveTo(px, py); else { const [a, q] = d[i - 1], m = (X(a) + px) / 2; x.bezierCurveTo(m, Y(q), m, py, px, py); } }); x.setLineDash(dash || []); x.strokeStyle = c; x.lineWidth = l; x.stroke(); x.setLineDash([]); };
    line(A, '#7f9096', 1.5, [4, 4]); line(B, INK, 2.4); const best = B.reduce((a, q) => (q[1] > a[1] ? q : a)); x.fillStyle = INK; x.beginPath(); x.arc(X(best[0]), Y(best[1]), 3.5, 0, 7); x.fill();
  }
}

// ---- a sound's fingerprint: one full engine cycle bent into a circle. Each firing is a petal ----------------------------------------------
export class Fingerprint {
  constructor(c) { this.b = new Board(c); this.s = new Float32Array(240); this.q = new Float32Array(240); this.old = Array.from({ length: 14 }, () => new Float32Array(240)); this.have = 0; this.t = 0; }
  draw(sound, e, rpm, dt) {
    const b = this.b, x = b.open(), an = sound.scope, N = 240; if (!x || !an) return; const { w, h } = b, R = Math.min(w, h) / 2, now = this.q, s = this.s, d = this.d ||= new Float32Array(an.fftSize); an.getFloatTimeDomainData(d);
    const len = Math.min(d.length - 1, an.context.sampleRate * 60 / Math.max(rpm, 300) * cycleOf(e) / 360); let pk = 0.02; for (let i = 0; i < N; i++) { const a = d.length - 1 - len + i / N * len, k = Math.floor(a), f = a - k, v = now[i] = d[k] * (1 - f) + (d[k + 1] || 0) * f; if (Math.abs(v) > pk) pk = Math.abs(v); }
    this.pk = Math.max(pk, (this.pk || 0.1) * 0.97); let best = 0, score = -1e9; for (let o = 0; o < N; o += 2) { let q = 0; for (let i = 0; i < N; i += 3) q += now[(i + o) % N] * s[i]; if (q > score) { score = q; best = o; } }
    const k = 1 - Math.exp(-dt * 28); for (let i = 0; i < N; i++) s[i] += (now[(i + best) % N] / this.pk - s[i]) * k; this.t += dt; if (this.t > 1 / 62) { this.t = 0; const o = this.old.pop(); o.set(s); this.old.unshift(o); this.have = Math.min(14, this.have + 1); }
    x.translate(w / 2, h / 2); for (let k = this.have - 1; k >= 0; k -= k > 2 ? 3 : 1) { const o = k ? this.old[k] : s; x.beginPath(); for (let i = 0; i <= N; i++) { const a = i / N * Math.PI * 2 - Math.PI / 2, r = R * (0.60 + 0.34 * o[i % N] - k * 0.012); if (i) x.lineTo(Math.cos(a) * r, Math.sin(a) * r); else x.moveTo(Math.cos(a) * r, Math.sin(a) * r); } x.closePath(); x.lineWidth = k ? 1 : 2.4; x.strokeStyle = k ? heatCss(0.62 - k * 0.03, 0.5 - k * 0.03) : INK; if (!k) { x.fillStyle = 'rgba(240,105,42,.07)'; x.fill(); } x.stroke(); }
  }
}
