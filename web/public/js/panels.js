// The instruments: firing trace, cylinder pressure, spectrum, and the exhaust drawn end to end.
import { S } from './audio.js';
import { PART } from './model.js';
import { paint, el, $ } from './ui.js';
import { clamp, heatCss, mix } from './math.js';

const NOTES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];
export const noteOf = (hz) => { if (hz < 16) return ''; const n = Math.round(12 * Math.log2(hz / 440) + 69); return NOTES[((n % 12) + 12) % 12] + (Math.floor(n / 12) - 1); };
export const perTurn = (e) => (e.kind === 'two-stroke' ? 1 : e.kind === 'rotary' ? e.cyl.length / 3 : e.cyl.length / 2);
const INK = '#eeebe2', QUIET = '#8b9ba0', LINE = 'rgba(120,140,146,.28)';

export class Trace {
  constructor(c) { this.c = c; this.ev = []; }
  take(snap, pace) {                                                     // events come as "so many seconds ago"
    const n = snap[S.events], fresh = this.n === undefined ? 0 : Math.min(32, (n - this.n + 0x100000) & 0xFFFFF); this.n = n; const now = snap[S.seconds]; let kinds = [0, 0, 0, 0];
    for (let i = fresh - 1; i >= 0; i--) { const k = snap[S.event + i * 3 + 2]; this.ev.push([now - snap[S.event + i * 3], snap[S.event + i * 3 + 1], k]); kinds[k]++; }
    if (this.ev.length > 900) this.ev.splice(0, 300); this.now = now; this.at = performance.now(); this.pace = pace; return kinds;
  }
  draw(e, snap) {
    const p = paint(this.c); if (!p) return; const [x, w, h] = p, rot = e.kind === 'rotary', n = rot ? e.cyl.length / 3 : e.cyl.length, rows = n + 1, rh = h / rows, L = 26, rpm = snap ? snap[S.rpm] : 0;
    const span = clamp((snap ? snap[S.cycle] : 720) / 6 / Math.max(rpm, 200) * 5, 0.05, 1.6), now = this.now + Math.min(0.05, (performance.now() - this.at) / 1000) * (this.pace || 1);
    x.font = '400 12px Barlow'; x.textBaseline = 'middle'; x.fillStyle = QUIET; const skip = Math.ceil(12 / rh);
    for (let r = 0; r < rows; r++) { const y = (r + 0.5) * rh; x.fillStyle = LINE; x.fillRect(L, y, w - L, 1); if (r === n || r % skip === 0) { x.fillStyle = QUIET; x.fillText(r === n ? 'pop' : String(r + 1), 0, y); } }
    for (let i = this.ev.length - 1; i >= 0; i--) {
      const [t, c, k] = this.ev[i], a = (now - t) / span; if (a > 1) break; if (a < 0) continue; const row = k === 3 ? n : e.cyl[c] ? e.cyl[c].num - 1 : 0, X = w - a * (w - L), H = Math.max(3, rh * 0.74);
      x.fillStyle = k === 2 ? 'rgba(143,195,217,.45)' : k === 1 ? '#ffd27a' : k === 3 ? '#fff3d6' : heatCss(0.86 - a * 0.5, 1); const W = k === 3 ? 4 : 2.5; x.fillRect(X - W, (row + 0.5) * rh - H / 2, W, H);
    }
  }
}

export function drawPV(c, e, snap) {
  const p = paint(c); if (!p) return 0; const [x, w, h] = p; if (!snap) return 0; const N = 180, cyc = e.kind === 'two-stroke' ? 360 : 720; let top = 0; for (let i = 0; i < N; i++) top = Math.max(top, snap[S.pv + i]);
  drawPV.max = Math.max(top * 1.08, (drawPV.max || 20) * 0.985, 8); const M = drawPV.max, rl = e.rod / e.stroke * 2, vc = 1 / (e.compression - 1), X = (v) => 4 + v * (w - 8), Y = (b) => h - 4 - Math.pow(clamp(b / M), 0.62) * (h - 10);
  x.fillStyle = LINE; x.fillRect(4, Y(1.013), w - 8, 1); let px, py; x.lineWidth = 2; x.lineCap = 'round';
  for (let i = 0; i <= N; i++) { const b = snap[S.pv + i % N], a = (i % N) / N * cyc * Math.PI / 180, s = e.kind === 'rotary' ? (1 - Math.cos(a)) / 2 : (1 + rl - Math.cos(a) - Math.sqrt(rl * rl - Math.sin(a) ** 2)) / 2, q = X((s + vc) / (1 + vc)), r = Y(b); if (i) { x.strokeStyle = heatCss(0.40 + 0.6 * Math.pow(clamp(b / M), 0.5), 1); x.beginPath(); x.moveTo(px, py); x.lineTo(q, r); x.stroke(); } px = q; py = r; }
  return top;
}

export class Spectrum {
  constructor(c) { this.c = c; this.d = null; this.pk = []; }
  draw(sound, e, rpm) {
    const p = paint(this.c); if (!p) return 0; const [x, w, h0] = p, h = h0 - 16, an = sound.scope, hz = rpm / 60 * perTurn(e); if (!an) return 0;
    this.d ||= new Float32Array(an.frequencyBinCount); an.getFloatFrequencyData(this.d); const bin = an.context.sampleRate / an.fftSize, F = (u) => 30 * Math.pow(9000 / 30, u), U = (f) => Math.log(f / 30) / Math.log(300);
    x.font = '400 12px Barlow'; x.textBaseline = 'alphabetic'; x.textAlign = 'center'; for (const f of [100, 1000]) { const X = U(f) * w; x.fillStyle = LINE; x.fillRect(X, 0, 1, h); x.fillStyle = QUIET; x.fillText(f === 1000 ? '1 kHz' : '100 Hz', X, h0 - 2); }
    if (hz > 30) for (let k = 1; k <= 6; k++) { const X = U(hz * k) * w; if (X < w) { x.fillStyle = `rgba(240,105,42,${0.75 / k})`; x.fillRect(X - 0.75, 0, 1.5, h); } }
    x.beginPath(); x.moveTo(0, h); const n = Math.floor(w / 2);
    for (let i = 0; i <= n; i++) { const a = F(i / n) / bin, b = Math.max(a + 1, F((i + 1) / n) / bin); let m = -200; for (let k = Math.floor(a); k < b; k++) m = Math.max(m, this.d[k] ?? -200); if (b - a <= 1.01) { const f = a - Math.floor(a); m = mix(this.d[Math.floor(a)] ?? -200, this.d[Math.floor(a) + 1] ?? -200, f); } const y = clamp((m + 96) / 82); this.pk[i] = Math.max(y, (this.pk[i] || 0) - 0.02); x.lineTo(i / n * w, h - y * h); }
    x.lineTo(w, h); x.fillStyle = 'rgba(238,235,226,.16)'; x.fill(); x.beginPath(); for (let i = 0; i <= n; i++) { const y = h - (this.pk[i] || 0) * h; if (i) x.lineTo(i / n * w, y); else x.moveTo(0, y); } x.strokeStyle = INK; x.lineWidth = 1.5; x.stroke(); return hz;
  }
}

// The exhaust from port to tip, with the pressure in it. Buttons over the parts open the garage.
export class Strip {
  constructor(c, box, onPart) { this.c = c; this.box = box; this.onPart = onPart; this.sec = []; }
  set(sections, groups) { this.sec = sections; this.groups = groups; this.w = 0; }
  layout(w) {
    const L = w * 0.11, weigh = (q) => (q.part === PART.Turbo ? 0.62 : q.part === PART.Tip ? 0.45 : 0.30 + 0.75 * Math.pow(q.len, 0.6)), sum = this.sec.reduce((t, q) => t + weigh(q), 0); let x = L; const max = Math.max(...this.sec.map((q) => q.dia)), main = (this.sec.find((q) => q.part === PART.Pipe || q.part === PART.Collector) || this.sec[0])?.dia || 0.06;
    this.at = this.sec.map((q) => { const l = weigh(q) / sum * (w - L - 6), r = clamp(q.dia / main * 7, 3.5, Math.min(25, 7 * max / main)); const o = { q, x, l, r }; x += l; return o; }); this.L = L; this.w = w;
    const span = (g) => { if (g.key === 'manifold') return [0, L]; const m = this.at.filter((a) => g.parts.includes(a.q.part)); if (m.length) return [m[0].x, m.at(-1).x + m.at(-1).l]; const f = this.at.find((a) => a.q.part === PART.Pipe) || this.at[0]; if (g.key === 'cat') return [f.x, f.x + f.l * 0.5]; const t = this.at.at(-1); if (g.key === 'exit') return [t.x, t.x + t.l]; const mid = this.at.filter((a) => a.q.part === PART.Pipe).at(-1) || t; return g.key === 'mid' ? [mid.x - mid.l * 0.2, mid.x + mid.l * 0.45] : [mid.x + mid.l * 0.1, mid.x + mid.l]; };
    const G = this.groups, wide = w / Math.max(1, G.length), put = G.map((g) => { const [a, b] = span(g), bw = Math.max(58, Math.min(wide, Math.max(b - a, 64))); return { g, bw, left: clamp((a + b) / 2 - bw / 2, 0, w - bw) }; });
    for (let i = 1; i < put.length; i++) put[i].left = Math.max(put[i].left, put[i - 1].left + put[i - 1].bw + 2);                 // no two on top of each other
    for (let i = put.length - 1, edge = w; i >= 0; i--) { put[i].left = Math.max(0, Math.min(put[i].left, edge - put[i].bw)); edge = put[i].left - 2; }   // and none past the end
    this.box.replaceChildren(...put.map(({ g, bw, left }) => el('button', { style: `left:${left}px;width:${bw}px`, class: g.changed ? 'changed' : '', title: `${g.title}: ${g.now}`, onclick: () => this.onPart(g.key) }, g.now)));
  }
  draw(e, snap, heat, load, deg, pace) {
    const p = paint(this.c); if (!p || !this.sec.length) return; const [x, w] = p; if (w !== this.w) this.layout(w); const y = 34, slow = pace < 0.3 && snap;
    x.lineWidth = 1.4; const wave = (j, k) => (slow ? snap[S.pipe + j * 4 + k] * 5 : 0), n = e.cyl.length, cyc = e.kind === 'two-stroke' ? 360 : e.kind === 'rotary' ? 1080 : 720;
    const pulse = (pos) => { if (slow) return 0; let s = 0; for (const c of e.cyl) { let a = (((deg - c.fire) % cyc + cyc) % cyc) / cyc - 0.35 - pos * 0.6; a -= Math.floor(a); if (a > 0.5) a -= 1; s += Math.exp(-a * a * 700); } return s * load; };
    const ports = e.kind === 'rotary' ? n / 3 : Math.min(n, 6);
    for (let i = 0; i < ports; i++) { const py = y + (i - (ports - 1) / 2) * Math.min(9, 48 / ports); x.beginPath(); x.moveTo(4, py); x.bezierCurveTo(this.L * 0.55, py, this.L * 0.5, y, this.L, y); x.strokeStyle = heatCss(0.30 + heat * 0.45, 1); x.lineWidth = 4.5; x.stroke(); x.strokeStyle = 'rgba(15,19,21,.55)'; x.lineWidth = 1; }
    this.at.forEach((o, j) => {
      const { q, l, r } = o, X = o.x, f = X / w, t = heat * (0.72 - 0.6 * f); x.beginPath();
      const body = q.part === PART.Muffler || q.part === PART.Resonator || q.part === PART.Cat || q.part === PART.Chamber;
      if (q.part === PART.Turbo) { x.rect(X, y - r, l, r * 2); x.moveTo(X + l * 0.4 + 16, y); x.arc(X + l * 0.4, y, 16, 0, 7); x.moveTo(X + l * 0.4 + 9, y); x.arc(X + l * 0.4, y, 9, 0, 7); } else if (body) x.roundRect(X + 1, y - r, l - 2, r * 2, Math.min(7, r * 0.6)); else if (q.part === PART.Tip) { x.moveTo(X, y - r * 0.8); x.lineTo(X + l, y - r); x.lineTo(X + l, y + r); x.lineTo(X, y + r * 0.8); x.closePath(); } else x.rect(X, y - r, l, r * 2);
      const g = x.createLinearGradient(X, 0, X + l, 0); for (let k = 0; k < 4; k++) { const v = slow ? wave(j, k) : pulse(f + (k + 0.5) / 4 * l / w), b = clamp(v); g.addColorStop((k + 0.5) / 4, b > 0.04 ? heatCss(0.36 + 0.5 * b, 0.25 + 0.75 * b) : v < -0.05 ? `rgba(120,185,215,${Math.min(0.5, -v)})` : 'rgba(60,72,78,.55)'); }
      x.fillStyle = 'rgba(30,38,42,.95)'; x.fill(); x.fillStyle = g; x.fill(); if (t > 0.2) { x.fillStyle = heatCss(t, (t - 0.2) * 0.7); x.fill(); } x.strokeStyle = 'rgba(238,235,226,.75)'; x.lineWidth = 1.2; x.stroke();
      if (q.part === PART.Cat) { x.beginPath(); for (let k = 1; k < 6; k++) { x.moveTo(X + l * k / 6, y - r + 3); x.lineTo(X + l * k / 6, y + r - 3); } x.strokeStyle = 'rgba(238,235,226,.28)'; x.stroke(); }
      if (q.valved && snap) { const a = (1 - snap[S.valve]) * Math.PI / 2, m = X + l / 2; x.beginPath(); x.moveTo(m - Math.cos(a) * r * 0.55, y - Math.sin(a) * r * 0.55); x.lineTo(m + Math.cos(a) * r * 0.55, y + Math.sin(a) * r * 0.55); x.strokeStyle = '#8fc3d9'; x.lineWidth = 2; x.stroke(); }
    });
  }
}

// A sound's fingerprint: one full engine cycle bent into a circle. Each firing is a petal.
export class Fingerprint {
  constructor(c) { this.c = c; this.s = new Float32Array(240); this.old = []; }
  draw(sound, e, rpm, colour) {
    const p = paint(this.c); if (!p) return; const [x, w, h] = p, R = Math.min(w, h) / 2, an = sound.scope, N = 240; x.translate(w / 2, h / 2); if (!an) return;
    this.d ||= new Float32Array(an.fftSize); an.getFloatTimeDomainData(this.d); const cyc = e.kind === 'two-stroke' ? 1 : e.kind === 'rotary' ? 3 : 2, len = Math.min(this.d.length - 1, an.context.sampleRate * 60 / Math.max(rpm, 300) * cyc), now = new Float32Array(N); let pk = 0.02;
    for (let i = 0; i < N; i++) { const a = this.d.length - 1 - len + i / N * len, b = Math.floor(a), f = a - b, v = this.d[b] * (1 - f) + (this.d[b + 1] || 0) * f; now[i] = v; pk = Math.max(pk, Math.abs(v)); }
    this.pk = Math.max(pk, (this.pk || 0.1) * 0.97); let best = 0, score = -1e9; for (let s = 0; s < N; s += 2) { let q = 0; for (let i = 0; i < N; i += 3) q += now[(i + s) % N] * this.s[i]; if (q > score) { score = q; best = s; } }
    for (let i = 0; i < N; i++) this.s[i] = this.s[i] * 0.62 + now[(i + best) % N] / this.pk * 0.38; this.old.unshift(this.s.slice()); if (this.old.length > 14) this.old.pop();
    for (let k = this.old.length - 1; k >= 0; k -= k > 2 ? 3 : 1) { const s = this.old[k]; x.beginPath(); for (let i = 0; i <= N; i++) { const a = i / N * Math.PI * 2 - Math.PI / 2, r = R * (0.60 + 0.34 * s[i % N] - k * 0.012); if (i) x.lineTo(Math.cos(a) * r, Math.sin(a) * r); else x.moveTo(Math.cos(a) * r, Math.sin(a) * r); } x.closePath(); x.lineWidth = k ? 1 : 2.4; x.strokeStyle = k ? heatCss(0.62 - k * 0.03, 0.5 - k * 0.03) : colour || INK; if (!k) { x.fillStyle = 'rgba(240,105,42,.07)'; x.fill(); } x.stroke(); }
  }
}
