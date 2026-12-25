// The instruments: strokes, cylinder pressure, spectrum, the exhaust from end to end, and a sound's fingerprint.
// The phone apps draw the same ones from apps/phone/sheet.hpp. Change both together.
import { S } from './audio.js';
import { PART } from './model.js';
import { Board, el } from './ui.js';
import { clamp, heatCss, mix } from './math.js';

const NOTES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];
export const noteOf = (hz) => { if (hz < 16) return ''; const n = Math.round(12 * Math.log2(hz / 440) + 69); return NOTES[((n % 12) + 12) % 12] + (Math.floor(n / 12) - 1); };
export const perTurn = (e) => (e.kind === 'two-stroke' ? 1 : e.kind === 'rotary' ? e.cyl.length / 3 : e.cyl.length / 2);
export const cycleOf = (e) => (e.kind === 'two-stroke' ? 360 : e.kind === 'rotary' ? 1080 : 720);
const INK = '#eeebe2', QUIET = '#8b9ba0', LINE = 'rgba(120,140,146,.28)', FONT = '500 12px Barlow, sans-serif', HEATS = [], hot = (t) => HEATS[Math.round(clamp(t) * 48)] ||= heatCss(Math.round(clamp(t) * 48) / 48, 1);

// ---- the stroke chart -------------------------------------------------------------------------------------------------
// One row for each cylinder, and what it is doing at each angle of the crank. The chart runs with the engine in the picture,
// at the picture's speed: a flame crosses the line when that cylinder's flame is drawn. What the simulation reports decides
// how it burned: well, late, or not at all.
const IN = 'rgba(143,195,217,.75)', SQUEEZE = 'rgba(139,155,160,.50)', OUT = 'rgba(196,72,44,.80)', COLD = 'rgba(143,195,217,.55)', LATE = '#ffd27a', NONE = 'rgba(139,155,160,.30)';
export const strokesOf = (e) => (e.kind === 'rotary' ? { turn: 360, burn: 230, rest: [[230, 360, OUT]] } : e.kind === 'two-stroke' ? { turn: 360, burn: e.evo, rest: [[e.evo, 180, OUT], [180, 360 - e.evo, IN], [360 - e.evo, 360, SQUEEZE]] } : { turn: 720, burn: 180, rest: [[180, 360, OUT], [360, 540, IN], [540, 720, SQUEEZE]] });
export class Trace {
  constructor(c) { this.b = new Board(c); this.clear(); }
  clear() { this.n = undefined; this.last = []; this.rows = []; this.pops = []; this.e = null; this.b.fresh = true; }
  // The newest events. Each comes as "so many seconds ago, this cylinder, this kind": 0 fired, 1 fired late, 2 no spark, 3 a pop in the exhaust.
  take(snap, turned, rate) {
    const n = snap[S.events], fresh = this.n === undefined ? 0 : Math.min(32, (n - this.n + 0x100000) & 0xFFFFF), kinds = [0, 0, 0, 0]; this.n = n; this.now = snap[S.seconds]; this.live = rate > snap[S.rpm] * 5.4;                      // live: the picture turns as fast as the engine
    for (let i = fresh - 1; i >= 0; i--) { const o = S.event + i * 3, k = snap[o + 2]; kinds[k]++; if (k === 3) { this.bank = snap[o + 1]; this.pops.push(turned - Math.min(snap[o] * rate, 90)); } else this.last[snap[o + 1]] = { at: this.now - snap[o], kind: k }; }
    if (this.pops.length > 60) this.pops.splice(0, this.pops.length - 60); return kinds;
  }
  begin(e) {                                                               // which cylinder belongs in which row, and where it fires
    const rot = e.kind === 'rotary', seen = new Map(); this.e = e; this.s = strokesOf(e); e.cyl.forEach((c, i) => { if (!seen.has(c.num)) seen.set(c.num, { num: c.num, fire: c.fire % this.s.turn, from: [], n: null, was: [] }); seen.get(c.num).from.push(i); if (rot) seen.get(c.num).fire = Math.min(seen.get(c.num).fire, c.fire % 360); });
    this.rows = [...seen.values()].sort((a, b) => a.num - b.num); this.b.fresh = true;
  }
  // How a cylinder that is about to be drawn burning really burned, the last time it had the chance.
  burned(row, snap, load) { let q = null; for (const i of row.from) { const l = this.last[i]; if (l && (!q || l.at > q.at)) q = l; } const old = q ? (this.now - q.at + 1000) % 1000 : 1e9; return old > Math.max(0.12, snap[S.cycle] / 6 / Math.max(snap[S.rpm], 60) * 2.4) ? { kind: 4, heat: 0 } : { kind: q.kind, heat: 0.62 + 0.36 * load }; }
  // Keeps the history, also while nobody looks at the chart.
  run(e, snap, turned, load) {
    if (this.e !== e) this.begin(e); const s = this.s;
    for (const row of this.rows) {
      const n = Math.floor((turned - row.fire) / s.turn); if (row.n === null || n - row.n > 8) row.n = row.n === null ? n : n - 8;
      for (; row.n < n; row.n++) { row.was.unshift(this.burned(row, snap, load)); if (row.was.length > 8) row.was.pop(); }
      if (this.live && row.was.length && turned - row.fire - n * s.turn < 60) row.was[0] = this.burned(row, snap, load);            // the news of this very flame comes a moment after it
    }
  }
  draw(turned) {
    const b = this.b, fresh = b.fresh, x = this.e && b.open(true); if (!x) return; const { w, h } = b, s = this.s, e = this.e, R = this.rows, pop = !e.diesel, legend = h >= 92, L = 24, rows = R.length + (pop ? 1 : 0), H = legend ? h - 19 : h, rh = H / rows, SPAN = s.turn === 720 ? 2160 : 1440, X1 = L + (w - L) * 0.80, k = (X1 - L) / SPAN, tall = Math.max(3, Math.min(rh * 0.80, 15));
    if (fresh || this.b.fresh) { b.fresh = false; x.clearRect(0, 0, w, h); this.words(x, w, h, R, pop, rh, L, legend, H); } x.clearRect(L - 2, 0, w - L + 2, H);
    for (let r = 0; r < R.length; r++) {
      const row = R[r], y = (r + 0.5) * rh, n = Math.floor((turned - row.fire) / s.turn);
      for (let q = n + 1; q >= n - 4; q--) {
        const p = X1 + (row.fire + q * s.turn - turned) * k; if (p > w || p + s.turn * k < L) continue;
        for (const [a, z, colour] of s.rest) { const u = Math.max(L, p + a * k), v = Math.min(w, p + z * k - 1); if (v > u) { x.fillStyle = colour; x.globalAlpha = (u > X1 ? 0.45 : 1) * clamp((v - L) / 26); if (colour === SQUEEZE) { const f0 = 1 - (p + z * k - u) / ((z - a) * k), f1 = 1 - (p + z * k - v) / ((z - a) * k), g = (f) => 1 + tall * 0.24 * f * f; x.beginPath(); x.moveTo(u, y - g(f0)); x.lineTo(v, y - g(f1)); x.lineTo(v, y + g(f1)); x.lineTo(u, y + g(f0)); x.fill(); } else x.fillRect(u, y - 1, v - u, 2); } }
        const end = p + s.burn * k - 1, was = q <= n ? row.was[n - q] : null; this.flame(x, p, end, y, tall, X1, L, w, was, clamp((X1 - p) / (X1 - L)));
      }
    }
    if (pop) { const y = (R.length + 0.5) * rh; x.globalAlpha = 1; x.fillStyle = LINE; x.fillRect(L, y - 0.5, w - L, 1); let n = 0; for (const at of this.pops) { const X = X1 + (at - turned) * k; if (X < L) continue; this.pops[n++] = at; const a = (X1 - X) / (X1 - L), r = Math.min(rh * 0.46, 5.4) * (1 - 0.35 * a); x.globalAlpha = clamp((X - L) / 26); x.fillStyle = hot(1 - a * 0.4); x.beginPath(); x.arc(X, y, Math.max(1.5, r), 0, 7); x.fill(); } this.pops.length = n; }
    x.globalAlpha = 1; x.fillStyle = 'rgba(238,235,226,.80)'; x.fillRect(X1 - 0.5, 0, 1, H);
  }
  // A power stroke: full height as it lights, half when the valve opens. Only an outline until it has reached the line.
  flame(x, p, end, y, tall, X1, L, w, was, age) {
    const h = (X) => tall / 2 * (1 - 0.55 * clamp((X - p) / Math.max(1, end - p))), shape = (u, v) => { x.beginPath(); x.moveTo(u, y - h(u)); x.lineTo(v, y - h(v)); x.lineTo(v, y + h(v)); x.lineTo(u, y + h(u)); x.closePath(); };
    const u = Math.max(L, p), v = Math.min(w, end), mid = Math.min(v, X1); if (mid > u) { x.globalAlpha = clamp((mid - L) / 26) * (was ? 1 : 0.5); shape(u, mid); x.fillStyle = !was ? NONE : was.kind === 0 ? hot(was.heat - age * 0.36) : was.kind === 1 ? LATE : was.kind === 2 ? COLD : NONE; x.fill(); }
    if (v > Math.max(u, X1)) { x.globalAlpha = 0.5; shape(Math.max(u, X1), v); x.fillStyle = NONE; x.fill(); }
  }
  words(x, w, h, R, pop, rh, L, legend, H) {
    x.globalAlpha = 1; x.font = FONT; x.textBaseline = 'middle'; x.textAlign = 'left'; x.fillStyle = QUIET; const skip = Math.ceil(12 / rh), at = (r) => clamp((r + 0.5) * rh + 0.5, 5, H - 6); R.forEach((r, i) => { if (i % skip === 0 && !(pop && skip > 1 && i > R.length - skip)) x.fillText(String(r.num), 0, at(i)); }); if (pop) x.fillText('pop', 0, at(R.length)); if (!legend) return;
    const rot = this.s.turn === 360 && this.s.rest.length === 1, list = (rot ? [['burns', hot(0.72)], ['exhaust', OUT]] : [['in', IN], ['squeeze', SQUEEZE], ['bang', hot(0.72)], ['out', OUT]]).map(([t, c]) => [t, c, 17 + x.measureText(t).width]), gap = clamp((w - L - list.reduce((n, q) => n + q[2], 0)) / (list.length - 1), 4, 14); let X = L;
    for (const [name, c, wide] of list) { x.fillStyle = c; x.fillRect(X, h - 8, 12, 3); x.fillStyle = QUIET; x.fillText(name, X + 17, h - 6); X += wide + gap; }
  }
}

// ---- pressure against volume in cylinder 1, one whole cycle, and a dot where the piston in the picture is ------------------
export class Pressure {
  constructor(c) { this.b = new Board(c); this.max = 20; this.X = new Float32Array(181); this.Y = new Float32Array(181); }
  draw(e, snap, turned) {
    const b = this.b, x = b.open(); if (!x) return 0; const { w, h } = b, N = 180, cyc = e.kind === 'two-stroke' ? 360 : 720, { X, Y } = this; let top = 0; for (let i = 0; i < N; i++) if (snap[S.pv + i] > top) top = snap[S.pv + i];
    this.max += (Math.max(top * 1.08, 8) - this.max) * (top * 1.08 > this.max ? 0.35 : 0.03); const M = this.max, rl = e.rod / e.stroke * 2, vc = 1 / (e.compression - 1), at = (p) => h - 4 - Math.pow(clamp(p / M), 0.62) * (h - 10);
    if (this.e !== e || this.w !== w) { this.e = e; this.w = w; for (let i = 0; i <= N; i++) { const a = (i % N) / N * cyc * Math.PI / 180, s = e.kind === 'rotary' ? (1 - Math.cos(a)) / 2 : (1 + rl - Math.cos(a) - Math.sqrt(rl * rl - Math.sin(a) ** 2)) / 2; X[i] = 4 + (s + vc) / (1 + vc) * (w - 8); } }
    x.fillStyle = LINE; x.fillRect(4, at(1.013), w - 8, 1); x.lineWidth = 2; x.lineCap = x.lineJoin = 'round'; let was = -1;
    for (let i = 0; i <= N; i++) { const p = snap[S.pv + i % N], c = Math.round((0.40 + 0.6 * Math.sqrt(clamp(p / M))) * 24); Y[i] = at(p); if (!i) { x.beginPath(); x.moveTo(X[0], Y[0]); was = c; continue; } x.lineTo(X[i], Y[i]); if (c !== was) { x.strokeStyle = hot(was / 24); x.stroke(); x.beginPath(); x.moveTo(X[i], Y[i]); was = c; } } x.strokeStyle = hot(was / 24); x.stroke();     // one line for each run of a colour
    const f = (((turned - e.cyl[0].fire) % cyc) + cyc) % cyc / cyc * N, i = Math.floor(f), t = f - i, q = Math.min(N, i + 1); x.fillStyle = INK; x.beginPath(); x.arc(mix(X[i], X[q], t), mix(Y[i], Y[q], t), 4, 0, 7); x.fill(); return top;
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

// ---- the exhaust from port to tip, with the pressure in it. Buttons over the parts open the garage --------------------------------
export class Strip {
  constructor(c, box, onPart) { this.b = new Board(c); this.box = box; this.onPart = onPart; this.sec = []; }
  set(sections, groups) { this.sec = sections; this.groups = groups; this.w = 0; }
  layout(w) {
    const L = w * 0.11, weigh = (q) => (q.part === PART.Turbo ? 0.62 : q.part === PART.Tip ? 0.45 : 0.30 + 0.75 * Math.pow(q.len, 0.6)), sum = this.sec.reduce((t, q) => t + weigh(q), 0); let x = L; const max = Math.max(...this.sec.map((q) => q.dia)), main = (this.sec.find((q) => q.part === PART.Pipe || q.part === PART.Collector) || this.sec[0])?.dia || 0.06;
    this.at = this.sec.map((q) => { const l = weigh(q) / sum * (w - L - 6), r = clamp(q.dia / main * 7, 3.5, Math.min(25, 7 * max / main)); const o = { q, x, l, r }; x += l; return o; }); this.L = L; this.w = w; if (!this.box) return;
    const span = (g) => { if (g.key === 'manifold') return [0, L]; const m = this.at.filter((a) => g.parts.includes(a.q.part)); if (m.length) return [m[0].x, m.at(-1).x + m.at(-1).l]; const f = this.at.find((a) => a.q.part === PART.Pipe) || this.at[0]; if (g.key === 'cat') return [f.x, f.x + f.l * 0.5]; const t = this.at.at(-1); if (g.key === 'exit') return [t.x, t.x + t.l]; const mid = this.at.filter((a) => a.q.part === PART.Pipe).at(-1) || t; return g.key === 'mid' ? [mid.x - mid.l * 0.2, mid.x + mid.l * 0.45] : [mid.x + mid.l * 0.1, mid.x + mid.l]; };
    // A button as wide as its word, in narrow letters if they would not all fit, and then as wide as the part it stands for.
    const G = this.groups, room = w - 2 * (G.length - 1), t = this.b.x, widths = (font) => { t.font = font; return G.map((g) => Math.ceil(t.measureText(g.word).width) + 6); }, total = () => want.reduce((n, q) => n + Math.min(q, most), 0);
    let want = widths('500 12px Barlow, system-ui, sans-serif'), most = 200; const tight = total() > room; if (tight) want = widths('500 12.5px "Barlow Condensed", system-ui, sans-serif'); this.box.classList.toggle('tight', tight); while (most > 30 && total() > room) most--;
    const put = G.map((g, i) => { const [a, b] = span(g), l = Math.min(want[i], most), left = clamp((a + b) / 2 - l / 2, 0, w - l); return { g, a, b, left, right: left + l }; }), shift = (p, d) => { p.left += d; p.right += d; };
    for (let i = 1; i < put.length; i++) shift(put[i], Math.max(0, put[i - 1].right + 2 - put[i].left));                 // no two on top of each other
    for (let i = put.length - 1, edge = w; i >= 0; i--) { shift(put[i], Math.min(0, edge - put[i].right)); edge = put[i].left - 2; }   // and none past the end
    put.forEach((p, i) => { p.left = Math.min(p.left, Math.max(p.a, i ? put[i - 1].right + 2 : 0)); p.right = Math.max(p.right, Math.min(p.b, i + 1 < put.length ? put[i + 1].left - 2 : w)); });
    this.box.replaceChildren(...put.map(({ g, left, right }) => el('button', { style: `left:${left}px;width:${right - left}px`, class: g.changed ? 'changed' : '', title: `${g.title}: ${g.now}. Click to change it`, onclick: () => this.onPart(g.key) }, el('span', {}, g.word))));
  }
  // picked: a part to point out, as a list of kinds.
  draw(e, snap, heat, load, deg, pace, picked) {
    const b = this.b, x = b.open(); if (!x || !this.sec.length) return; const { w, h } = b; if (w !== this.w) this.layout(w); const y = this.box ? 30 : h / 2, slow = pace < 0.3 && snap;
    x.lineWidth = 1.4; const wave = (j, k) => (slow ? snap[S.pipe + j * 4 + k] * 5 : 0), n = e.cyl.length, cyc = cycleOf(e);
    const pulse = (pos) => { if (slow) return 0; let s = 0; for (const c of e.cyl) { let a = (((deg - c.fire) % cyc + cyc) % cyc) / cyc - 0.35 - pos * 0.6; a -= Math.floor(a); if (a > 0.5) a -= 1; s += Math.exp(-a * a * 700); } return s * load; };
    const ports = e.kind === 'rotary' ? n / 3 : Math.min(n, 6);
    for (let i = 0; i < ports; i++) { const py = y + (i - (ports - 1) / 2) * Math.min(9, 44 / ports); x.beginPath(); x.moveTo(4, py); x.bezierCurveTo(this.L * 0.55, py, this.L * 0.5, y, this.L, y); x.strokeStyle = hot(0.30 + heat * 0.45); x.lineWidth = 4.5; x.stroke(); }
    this.at.forEach((o, j) => {
      const { q, l, r } = o, X = o.x, f = X / w, t = heat * (0.72 - 0.6 * f), on = picked?.includes(q.part); x.beginPath();
      const body = q.part === PART.Muffler || q.part === PART.Resonator || q.part === PART.Cat || q.part === PART.Chamber;
      if (q.part === PART.Turbo) { x.rect(X, y - r, l, r * 2); x.moveTo(X + l * 0.4 + 16, y); x.arc(X + l * 0.4, y, 16, 0, 7); x.moveTo(X + l * 0.4 + 9, y); x.arc(X + l * 0.4, y, 9, 0, 7); } else if (body) x.roundRect(X + 1, y - r, l - 2, r * 2, Math.min(7, r * 0.6)); else if (q.part === PART.Tip) { x.moveTo(X, y - r * 0.8); x.lineTo(X + l, y - r); x.lineTo(X + l, y + r); x.lineTo(X, y + r * 0.8); x.closePath(); } else x.rect(X, y - r, l, r * 2);
      const g = x.createLinearGradient(X, 0, X + l, 0); for (let k = 0; k < 4; k++) { const v = slow ? wave(j, k) : pulse(f + (k + 0.5) / 4 * l / w), b = clamp(v); g.addColorStop((k + 0.5) / 4, b > 0.04 ? heatCss(0.36 + 0.5 * b, 0.25 + 0.75 * b) : v < -0.05 ? `rgba(120,185,215,${Math.min(0.5, -v)})` : 'rgba(60,72,78,.55)'); }
      x.fillStyle = 'rgba(30,38,42,.95)'; x.fill(); x.fillStyle = g; x.fill(); if (t > 0.2) { x.fillStyle = heatCss(t, (t - 0.2) * 0.7); x.fill(); } x.strokeStyle = on ? INK : picked?.length ? 'rgba(238,235,226,.45)' : 'rgba(238,235,226,.75)'; x.lineWidth = on ? 2.4 : 1.2; x.stroke();
      if (q.part === PART.Cat) { x.beginPath(); for (let k = 1; k < 6; k++) { x.moveTo(X + l * k / 6, y - r + 3); x.lineTo(X + l * k / 6, y + r - 3); } x.strokeStyle = 'rgba(238,235,226,.28)'; x.lineWidth = 1.2; x.stroke(); }
      if (q.valved && snap) { const a = (1 - snap[S.valve]) * Math.PI / 2, m = X + l / 2; x.beginPath(); x.moveTo(m - Math.cos(a) * r * 0.55, y - Math.sin(a) * r * 0.55); x.lineTo(m + Math.cos(a) * r * 0.55, y + Math.sin(a) * r * 0.55); x.strokeStyle = '#8fc3d9'; x.lineWidth = 2; x.stroke(); }
    });
  }
}

// ---- power against revs: the build, and stock behind it. A new measurement grows out of the last one --------------------------------
const round2 = (v) => { const s = 10 ** Math.max(0, Math.floor(Math.log10(v)) - 1); return Math.floor(v / s) * s; };      // where its axis starts: 1,600 for 1,632
export class Sheet {
  constructor(c) { this.b = new Board(c); this.now = null; }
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
