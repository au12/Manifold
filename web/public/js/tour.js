// "How the sound is made": the walk through the simulation. core/show.hpp draws it and has the words, the same for every app;
// here it gets its place on the page, its buttons, and the engine that is heard. It opens by itself on the first visit.
// The pages after LIVE are the part about boost. They have an engine of their own when yours has no turbo, and Settings opens them directly.
import { $, el, icon, held } from './ui.js';
import { settings, toured } from './state.js';
import { trace } from './debug.js';
import { Film } from './film.js';

const PAGES = 16, LIVE = 8, BOOST = 9, MUFFLER = 1, ALONE = 2, VALVE = 3, UTF8 = new TextDecoder();

export class Tour {
  constructor(app) { this.app = app; this.on = false; this.page = 0; this.gas = 0; this.flipped = false; this.slide = -1; this.paused = false; this.box = $('#tour'); this.film = new Film(app); }
  get able() { return !!this.app.core; }

  open(first = 0) {
    const a = this.app, x = a.core; if (this.on || !x) return; if (a.recording) a.record(); a.setDemo(false); a.garage.hide(); a.deck.shut(); this.asked = $('#sheet').open; $('#sheet').close?.();
    this.on = true; this.page = -1; this.index = -1; this.fed = null; this.flipped = false; const shows = (page) => x.fo_show_shows(a.index, page);
    this.says = (page, what) => { const m = new Uint8Array(x.memory.buffer), p = x.fo_show_say(shows(page), page, what); return UTF8.decode(m.subarray(p, m.indexOf(0, p))); };
    this.canvas = el('canvas', { 'aria-hidden': 'true' }); this.pen = this.canvas.getContext('2d'); let from = null; this.canvas.onpointerdown = (e) => { from = e.clientX; }; this.canvas.onpointerup = (e) => { const d = e.clientX - (from ?? e.clientX); from = null; if (Math.abs(d) > 48) this.go(this.page - Math.sign(d)); };
    // Every step's words lie on one place, so nothing moves when one follows the other.
    this.flips = []; this.steps = Array.from({ length: PAGES }, (_, i) => {
      const engine = a.engines[shows(i)], can = this.can(i), pedal = !!x.fo_show_pedal(i) && el('button', { class: 'plain' }, 'Hold the gas'); if (pedal) held(pedal, (v) => { this.gas = v ? 1 : 0; });
      this.flips[i] = can && el('button', { class: 'plain', onclick: () => this.flip(!this.flipped) }, this.says(i, 5));
      return el('article', {}, el('small', {}, this.says(i, 2) || (a.engine === engine ? engine.name : `Shown on the ${engine.name}`)), el('h2', { tabIndex: -1 }, this.says(i, 0)), el('p', {}, this.says(i, i === LIVE && !can ? 4 : 1)), (pedal || can) && el('div', { class: 'try' }, pedal, this.flips[i]));
    });
    this.back = el('button', { class: 'plain', onclick: () => (this.page ? this.go(this.page - 1) : this.close()) }); this.next = el('button', { class: 'main', onclick: () => (this.page < PAGES - 1 ? this.go(this.page + 1) : this.close()) }); this.leave = el('button', { class: 'plain', onclick: () => this.close() }, this.says(LIVE, 7));
    this.dots = this.steps.map((_, i) => el('button', { 'aria-label': i ? this.says(i, 0) : 'Beginning', onclick: () => this.go(i) }));
    this.box.replaceChildren(this.canvas, el('div', { class: 'steps' }, ...this.steps), el('nav', {}, this.back, this.leave, el('div', { class: 'dots', role: 'group', 'aria-label': 'Steps' }, ...this.dots), this.next), el('button', { class: 'tile', 'aria-label': 'Close', title: 'Close (Esc)', html: icon.close, onclick: () => this.close() }));
    this.box.hidden = false; for (const n of this.others()) n.inert = true; this.size(); this.film.open(this); this.go(first); trace('app', 'tour', this.engine.id);
  }
  // Has the page's switch something to change? A muffler that is off already cannot come off.
  can(i) { const x = this.app.core, a = this.app, what = x.fo_show_switch(x.fo_show_shows(a.index, i), i), parts = a.index === x.fo_show_shows(a.index, i) ? a.build.parts : {}; return !!what && !(what === MUFFLER && (Number(parts.muffler || 0) === 3 || Number(parts.exit || 0) === 2)); }
  others() { return [...$('#app').children].filter((n) => n !== this.box); }
  go(i) {
    if (!this.on || i < 0 || i >= PAGES || i === this.page) return; const a = this.app, x = a.core, starts = i === 1 && this.page === 0, index = x.fo_show_shows(a.index, i); if (this.flipped) this.flip(false); const boost = this.page >= BOOST; this.page = i; this.gas = 0;
    const other = index !== this.index; if (other) { this.index = index; this.engine = a.engines[index]; }
    // Your own build, and on the pages about boost your own parts with the factory's tune: what they say about the boost, the lag and the valve is about that.
    if (a.engine !== this.engine) this.build = { parts: {}, tune: {} }; else if (i >= BOOST) this.build = { parts: a.build.parts, tune: { ...this.engine.tune } }; else this.build = a.build;
    this.film.load(this.engine, this.build); if (other) { this.fed = null; x.fo_show_open(index, ...this.engine.levels, i); }
    this.steps.forEach((s, k) => { s.inert = k !== i; s.classList.toggle('now', k === i); }); this.dots.forEach((d, k) => { d.hidden = i === LIVE || k >= BOOST !== i >= BOOST; if (k === i) d.setAttribute('aria-current', 'step'); else d.removeAttribute('aria-current'); });
    this.back.textContent = i ? 'Back' : 'Skip'; this.next.textContent = this.says(i, 3); this.leave.hidden = i !== LIVE; this.leave.parentNode.classList.toggle('three', i === LIVE); $('h2', this.steps[i]).focus({ preventScroll: true });
    // Browsers allow sound from here on, because something was pressed. Until it runs somebody may have turned a few pages, or left.
    if (i && !a.started) this.coming ??= a.begin(true).then(() => { this.coming = null; if (!a.started) this.close(); else if (this.on) this.play(this.page === 1 ? 'cold' : 'warm'); else a.play('cold'); });
    else if (starts) this.play('cold'); else if (a.started && other) this.play('warm'); else if (a.started) { this.ear(); if (boost !== i >= BOOST && a.engine === this.engine) a.sound.tune(this.build.tune); }
  }
  // The engine that is heard joins in, and from then on it is the one that is drawn.
  play(start) { const a = this.app, d = a.sound; if (!this.on || !a.started) return; d.select(this.index, this.engine, this.build, start); d.sent = { throttle: 0, brake: 0, clutch: 0 }; a.applySettings(); d.set('volume', 0); d.set('tunnel', 0); d.set('driver', 0); d.set('automatic', 0); d.set('watch', 1); this.ear(); this.steer(start === 'cold' ? [0, 1, 0, 0, 0, 0] : undefined); }
  ear() { const x = this.app.core, d = this.app.sound; d.set('mic', x.fo_show_mic(this.page)); d.set('alone', x.fo_show_alone(this.page, this.flipped ? 1 : 0)); }
  // The switch of a page: the muffler comes off the engine that is heard, the rest of the engine falls silent, or the blow-off valve goes. And back.
  flip(on) {
    const x = this.app.core, d = this.app.sound, i = this.page, what = x.fo_show_switch(this.index, i); if (!this.app.started || !this.flips[i]) return; this.flipped = on; this.flips[i].textContent = this.says(i, on ? 6 : 5);
    if (what === MUFFLER) { const parts = { ...this.build.parts, muffler: on ? 3 : this.build.parts.muffler || 0 }; d.parts({ muffler: parts.muffler }); this.film.load(this.engine, { ...this.build, parts }); } else if (what === VALVE) d.tune({ bov: on ? x.fo_show_valve(this.index, 1) : this.build.tune.bov ?? this.engine.tune.bov }); else if (what === ALONE) this.ear();
  }
  hear(inside) { if (this.on) this.fed = this.told = inside; }
  steer(o) { const d = this.app.sound; if (o) { d.set('pace', o[0]); d.set('hold', o[1]); d.set('volume', o[2] ? 0 : settings.volume); } d.set('throttle', o ? o[3] : 0); }

  size() { const c = this.canvas; if (!this.on) return; const w = c.clientWidth, h = c.clientHeight, k = Math.min(devicePixelRatio || 1, 2); this.w = w; this.h = h; this.k = k; c.width = Math.round(w * k); c.height = Math.round(h * k); }
  frame(dt) {
    const x = this.app.core; if (!this.w) return;
    if (this.fed) { new Float32Array(x.memory.buffer, x.fo_show_news(), this.fed.length).set(this.fed); this.fed = null; x.fo_show_feed(); }
    x.fo_show_press(this.gas, this.flipped ? 1 : 0, this.slide, this.paused ? 1 : 0); const at = x.fo_show_step(this.page, dt, this.w, this.h), o = new Float64Array(x.memory.buffer, at, 11).slice(); if (this.app.started) this.steer(o); this.film.frame(dt, o, this.page); const drawn = x.fo_show_draw(), [count, where] = new Float64Array(x.memory.buffer, drawn, 2);
    this.pen.setTransform(this.k, 0, 0, this.k, 0, 0); this.pen.clearRect(0, 0, this.w, this.h); play(this.pen, new Float32Array(x.memory.buffer, where, count));
  }
  key(e, down) {
    const c = e.code, gas = ['KeyW', 'ArrowUp', 'Space'].includes(c); if (gas && this.app.core.fo_show_pedal(this.page)) { this.gas = down ? 1 : 0; e.preventDefault(); return; } if (!down || e.repeat) return;
    if (c === 'ArrowRight' || c === 'Enter' || c === 'Space') { if (this.page < PAGES - 1) this.go(this.page + 1); else if (c === 'Enter') this.close(); } else if (c === 'ArrowLeft') this.go(this.page - 1); else if (c === 'Escape') this.close();
  }
  close() {
    if (!this.on) return; const a = this.app, d = a.sound, key = this.asked && this.box.contains(document.activeElement); this.on = false; toured.set(); this.app.core.fo_show_close(); this.film.close(); this.box.hidden = true; this.box.replaceChildren(); for (const n of this.others()) n.inert = false;
    if (a.started) { a.play('warm'); for (const k of ['hold', 'watch', 'alone']) d.set(k, 0); d.sent = { throttle: 0, brake: 0, clutch: 0 }; a.applySettings(); } a.layout(); if (!a.started) $('#go')?.focus({ preventScroll: true }); else if (key) $('#b-settings').focus({ preventScroll: true });
  }
}

// The drawing orders, see core/show.hpp.
function play(x, v) {
  const color = (k, a = v[k + 3]) => `rgba(${v[k] * 255},${v[k + 1] * 255},${v[k + 2] * 255},${a})`; x.lineJoin = 'round'; x.lineCap = 'butt';
  for (let i = 0; i < v.length;) {
    const X = v[i + 1], Y = v[i + 2], r = v[i + 3];
    switch (v[i]) {
      case 1: case 2: { const n = v[i + 6]; x.beginPath(); for (let k = 0; k < n; k++) x.lineTo(v[i + 7 + k * 2], v[i + 8 + k * 2]); if (v[i] === 1) { x.lineWidth = X; x.strokeStyle = color(i + 2); x.stroke(); } else { x.fillStyle = color(i + 2); x.fill(); } i += 7 + n * 2; break; }
      case 3: x.fillStyle = color(i + 5); x.fillRect(X, Y, r, v[i + 4]); i += 9; break;
      case 4: { const n = v[i + 9]; x.font = `500 ${r}px Barlow, system-ui, sans-serif`; x.textAlign = ['left', 'center', 'right'][v[i + 4] + 1]; x.fillStyle = color(i + 5); x.fillText(UTF8.decode(Uint8Array.from(v.subarray(i + 10, i + 10 + n))), X, Y); i += 10 + n; break; }
      case 5: { const g = x.createRadialGradient(X, Y, 0, X, Y, r); g.addColorStop(0, color(i + 4)); g.addColorStop(1, color(i + 4, 0)); x.fillStyle = g; x.fillRect(X - r, Y - r, 2 * r, 2 * r); i += 8; break; }
      case 6: x.fillStyle = color(i + 4); x.beginPath(); x.arc(X, Y, r, 0, 7); x.fill(); i += 8; break;
      default: return;
    }
  }
}
