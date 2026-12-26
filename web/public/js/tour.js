// "How the sound is made": the walk through the simulation. core/show.hpp draws it and has the words, the same for every app;
// here it gets its place on the page, its buttons, and the engine that is heard. It opens by itself on the first visit.
import { $, el, icon, held } from './ui.js';
import { settings, toured } from './state.js';
import { trace } from './debug.js';

const PAGES = 9, LIVE = 8, UTF8 = new TextDecoder();

export class Tour {
  constructor(app) { this.app = app; this.on = false; this.page = 0; this.gas = 0; this.off = false; this.box = $('#tour'); }
  get able() { return !!this.app.core; }

  open() {
    const a = this.app, x = a.core; if (this.on || !x) return; a.setDemo(false); a.garage.hide(); a.deck.shut(); $('#sheet').close?.();
    this.on = true; this.index = x.fo_show_follows(a.index); this.engine = a.engines[this.index]; x.fo_show_open(this.index, ...this.engine.levels); this.fed = null;
    const say = (page, what) => { const m = new Uint8Array(x.memory.buffer), p = x.fo_show_say(this.index, page, what); return UTF8.decode(m.subarray(p, m.indexOf(0, p))); };
    this.build = a.engine === this.engine ? a.build : { parts: {}, tune: {} }; const parts = this.build.parts, can = !!x.fo_show_muffled(this.index) && Number(parts.muffler || 0) !== 3 && Number(parts.exit || 0) !== 2; this.says = say;
    this.canvas = el('canvas', { 'aria-hidden': 'true' }); this.pen = this.canvas.getContext('2d'); let from = null; this.canvas.onpointerdown = (e) => { from = e.clientX; }; this.canvas.onpointerup = (e) => { const d = e.clientX - (from ?? e.clientX); from = null; if (Math.abs(d) > 48) this.go(this.page - Math.sign(d)); };
    // Every step's words lie on one place, so nothing moves when one follows the other.
    this.steps = Array.from({ length: PAGES }, (_, i) => el('article', {}, el('small', {}, say(i, 2) || (a.engine === this.engine ? this.engine.name : `Shown on the ${this.engine.name}`)), el('h2', { tabIndex: -1 }, say(i, 0)), el('p', {}, say(i, i === LIVE && !can ? 4 : 1)), i === LIVE && el('div', { class: 'try' }, this.pedal = el('button', { class: 'plain' }, 'Hold the gas'), can && (this.muff = el('button', { class: 'plain', onclick: () => this.muffler(!this.off) }, say(LIVE, 5))))));
    held(this.pedal, (v) => { this.gas = v ? 1 : 0; });
    this.back = el('button', { class: 'plain', onclick: () => (this.page ? this.go(this.page - 1) : this.close()) }); this.next = el('button', { class: 'main', onclick: () => (this.page < LIVE ? this.go(this.page + 1) : this.close()) });
    this.dots = el('div', { class: 'dots', role: 'group', 'aria-label': 'Steps' }, ...this.steps.map((_, i) => el('button', { 'aria-label': i ? say(i, 0) : 'Beginning', onclick: () => this.go(i) })));
    this.box.replaceChildren(this.canvas, el('div', { class: 'steps' }, ...this.steps), el('nav', {}, this.back, this.dots, this.next), el('button', { class: 'tile', 'aria-label': 'Close', title: 'Close (Esc)', html: icon.close, onclick: () => this.close() }));
    this.box.hidden = false; for (const n of this.others()) n.inert = true; this.go(0); this.size(); if (a.started) this.play('warm'); trace('app', 'tour', this.engine.id);
  }
  others() { return [...$('#app').children].filter((n) => n !== this.box); }
  go(i) {
    if (!this.on || i < 0 || i >= PAGES) return; const a = this.app, starts = i === 1 && this.page === 0; this.page = i; this.gas = 0; this.muffler(false);
    this.steps.forEach((s, k) => { s.inert = k !== i; s.classList.toggle('now', k === i); }); [...this.dots.children].forEach((d, k) => (k === i ? d.setAttribute('aria-current', 'step') : d.removeAttribute('aria-current')));
    this.back.textContent = i ? 'Back' : 'Skip'; this.next.textContent = this.says(i, 3); $('h2', this.steps[i]).focus({ preventScroll: true });
    if (i && !a.started) a.begin(true).then(() => this.play(starts ? 'cold' : 'warm')); else if (starts) this.play('cold');       // browsers allow sound from here on, because something was pressed
  }
  // The engine that is heard joins in, and from then on it is the one that is drawn.
  play(start) { const a = this.app, d = a.sound; if (!this.on || !a.started) return; d.sent = {}; a.applySettings(); d.set('volume', 0); d.set('mic', 0); d.set('tunnel', 0); d.set('driver', 0); d.set('automatic', 0); d.set('watch', 1); d.select(this.index, this.engine, this.build, start); this.off = false; this.steer(start === 'cold' ? [0, 1, 0, 0, 0] : undefined); }
  // Takes the muffler off the engine that is heard, or puts back the one it had.
  muffler(off) { if (this.off === off || !this.app.started) return; this.off = off; this.app.sound.parts({ muffler: off ? 3 : this.build.parts.muffler || 0 }); this.muff.textContent = this.says(LIVE, off ? 6 : 5); }
  hear(inside) { if (this.on) this.fed = this.told = inside; }
  steer(o) { const d = this.app.sound, hold = o ? o[2] : 0; if (o) { d.set('pace', o[1]); d.set('hold', hold); d.set('volume', o[4] ? 0 : settings.volume); } d.set('throttle', hold > 0 || (this.page === LIVE && this.gas) ? 1 : 0); }

  size() { const c = this.canvas; if (!this.on) return; const w = c.clientWidth, h = c.clientHeight, k = Math.min(devicePixelRatio || 1, 2); this.w = w; this.h = h; this.k = k; c.width = Math.round(w * k); c.height = Math.round(h * k); }
  frame(dt) {
    const x = this.app.core; if (!this.w) return;
    if (this.fed) { new Float32Array(x.memory.buffer, x.fo_show_news(), this.fed.length).set(this.fed); this.fed = null; x.fo_show_feed(); }
    const p = x.fo_show_draw(this.page, dt, this.w, this.h), o = new Float64Array(x.memory.buffer, p, 5).slice(); if (this.app.started) this.steer(o);
    this.pen.setTransform(this.k, 0, 0, this.k, 0, 0); this.pen.clearRect(0, 0, this.w, this.h); play(this.pen, new Float32Array(x.memory.buffer, o[3], o[0]));
  }
  key(e, down) {
    const c = e.code, gas = ['KeyW', 'ArrowUp', 'Space'].includes(c); if (gas && this.page === LIVE) { this.gas = down ? 1 : 0; e.preventDefault(); return; } if (!down || e.repeat) return;
    if (c === 'ArrowRight' || c === 'Enter' || gas) { if (this.page < LIVE) this.go(this.page + 1); else if (c === 'Enter') this.close(); } else if (c === 'ArrowLeft') this.go(this.page - 1); else if (c === 'Escape') this.close();
  }
  close() {
    if (!this.on) return; const a = this.app, d = a.sound; this.on = false; toured.set(); this.app.core.fo_show_close(); this.box.hidden = true; this.box.replaceChildren(); for (const n of this.others()) n.inert = false;
    if (a.started) { for (const k of ['hold', 'watch']) d.set(k, 0); d.sent = {}; a.applySettings(); a.play('warm'); } a.layout(); if (!a.started) $('#go')?.focus({ preventScroll: true });
  }
}

// The drawing orders, see core/show.hpp.
function play(x, v) {
  const colour = (k, a = v[k + 3]) => `rgba(${v[k] * 255},${v[k + 1] * 255},${v[k + 2] * 255},${a})`; x.lineJoin = 'round'; x.lineCap = 'butt';
  for (let i = 0; i < v.length;) {
    const X = v[i + 1], Y = v[i + 2], r = v[i + 3];
    switch (v[i]) {
      case 1: case 2: { const n = v[i + 6]; x.beginPath(); for (let k = 0; k < n; k++) x.lineTo(v[i + 7 + k * 2], v[i + 8 + k * 2]); if (v[i] === 1) { x.lineWidth = X; x.strokeStyle = colour(i + 2); x.stroke(); } else { x.fillStyle = colour(i + 2); x.fill(); } i += 7 + n * 2; break; }
      case 3: x.fillStyle = colour(i + 5); x.fillRect(X, Y, r, v[i + 4]); i += 9; break;
      case 4: { const n = v[i + 9]; x.font = `500 ${r}px Barlow, system-ui, sans-serif`; x.textAlign = ['left', 'center', 'right'][v[i + 4] + 1]; x.fillStyle = colour(i + 5); x.fillText(UTF8.decode(Uint8Array.from(v.subarray(i + 10, i + 10 + n))), X, Y); i += 10 + n; break; }
      case 5: { const g = x.createRadialGradient(X, Y, 0, X, Y, r); g.addColorStop(0, colour(i + 4)); g.addColorStop(1, colour(i + 4, 0)); x.fillStyle = g; x.fillRect(X - r, Y - r, 2 * r, 2 * r); i += 8; break; }
      case 6: x.fillStyle = colour(i + 4); x.beginPath(); x.arc(X, Y, r, 0, 7); x.fill(); i += 8; break;
      default: return;
    }
  }
}
