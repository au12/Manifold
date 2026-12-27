// "How the sound is made": the walk through the simulation. core/show.hpp has the pages, the words and what is written over the picture, the same for every app;
// film.js lets the engine fly. Here is what a person touches: the chapters, the terms, the buttons and sliders, and the engine that is heard.
// It opens by itself on the first visit, with a Golf GTI. The list over the picture has every engine a page can be about: any, only turbos, or only superchargers. Settings opens the pages from BOOST on directly.
import { $, el, icon, held } from './ui.js';
import { settings, toured, ownBuild } from './state.js';
import { trace } from './debug.js';
import { Film } from './film.js';

const PAGES = 16, LIVE = 8, BOOST = 9, MUFFLER = 1, ALONE = 2, VALVE = 3, CLOCK = 1, UTF8 = new TextDecoder(), HOLD = '<svg viewBox="0 0 46 46" aria-hidden="true"><circle cx="23" cy="23" r="21.500"/><circle cx="23" cy="23" r="21.500" pathLength="100"/><path class="ii" d="M19 16v14M27 16v14"/><path class="go" d="m19 15.500 12 7.500-12 7.500z"/></svg>';

export class Tour {
  constructor(app) { this.app = app; this.on = false; this.page = 0; this.gas = 0; this.flipped = false; this.slide = -1; this.paused = false; this.box = $('#tour'); this.film = new Film(app); }
  get able() { return !!this.app.core; }

  // first: the page to open, whose Back button leads out again. Without it the walk begins at its beginning, and offers to go on where you left it.
  open(first = 0) {
    const a = this.app, x = a.core; if (this.on || !x) return; if (a.recording) a.record(); a.setDemo(false); a.garage.hide(); a.deck.shut(); this.asked = $('#sheet').open; $('#sheet').close?.();
    this.on = true; this.page = this.index = this.over = this.word = -1; this.first = first; this.fed = null; this.flipped = this.paused = this.keyed = false; this.downs = new Map(); this.left = first ? 0 : toured.at(); x.fo_show_units(settings.units === 'mph' ? 1 : 0);
    this.says = (page, what) => { const p = x.fo_show_say(x.fo_show_shows(page), page, what), m = new Uint8Array(x.memory.buffer); return UTF8.decode(m.subarray(p, m.indexOf(0, p))); };
    this.canvas = el('canvas', { role: 'img' }); this.pen = this.canvas.getContext('2d');
    this.stack = el('div', { class: 'steps' }); this.tell();
    this.back = el('button', { class: 'plain', onclick: () => this.before() }); this.next = el('button', { class: 'main', onclick: () => this.after() }); this.leave = el('button', { class: 'plain', onclick: () => this.close(this.page === LIVE ? BOOST : this.page) });
    this.hold = el('button', { class: 'hold', html: HOLD, onclick: () => this.still(!this.paused) }); this.ring = this.hold.querySelectorAll('circle')[1]; this.where = el('small', { 'aria-hidden': 'true' });
    this.list = el('select', { 'aria-label': 'Engine', onchange: () => this.choose(+this.list.value) }); this.label = el('b', {}); this.names1 = null;
    this.bars = Array.from({ length: x.fo_show_chapter(PAGES - 1) + 1 }, (_, c) => { const p = x.fo_show_first(c), b = el('button', { onclick: () => this.go(p, true) }, el('span'), el('i')); return b; });
    this.box.replaceChildren(this.canvas, el('label', { class: 'which' }, this.label, el('i', { html: icon.down }), this.list), el('div', { class: 'chapters', role: 'group', 'aria-label': 'Chapters' }, ...this.bars, this.where), el('div', { class: 'words' }, this.stack, el('nav', {}, this.back, el('div', {}, this.hold, this.leave), this.next)), el('button', { class: 'tile', 'aria-label': 'Close', title: 'Close (Esc)', html: icon.close, onclick: () => this.close() }));
    this.box.hidden = false; for (const n of this.others()) n.inert = true; this.engine = a.engines[x.fo_show_shows(first)]; this.size(); this.touch(); this.film.open(this); this.go(first); trace('app', 'tour', this.engine.id);
  }
  // The words of every page, for the engine it is about now. They lie on one place, so nothing moves when one follows the other. So do the text and the explanations of its terms, which are links and not buttons because a button can't go on in the next line.
  tell() { this.flips = []; this.sliders = []; this.names = []; this.steps = Array.from({ length: PAGES }, (_, i) => this.write(i)); this.stack.replaceChildren(...this.steps); }
  // Another engine, for this chapter and those like it. Its words may differ, so all of them are written anew.
  choose(k) { this.app.core.fo_show_pick(k, this.page); if (this.app.core.fo_show_shows(this.page) === this.index) return; this.explain(-1, true); if (this.flipped) this.flip(false); this.tell(); this.go(this.page); if (this.keyed) this.list.focus({ preventScroll: true }); trace('app', 'tour', this.engine.id); }
  // The engines this page can be about, in the order and the families of the garage.
  offer() {
    const a = this.app, x = a.core, can = a.engines.map((_, k) => !!x.fo_show_offers(k, this.page)), key = can.join(); if (key !== this.names1) { this.names1 = key; const all = new Map(); a.engines.forEach((e, k) => { if (can[k]) { if (!all.has(e.family)) all.set(e.family, []); all.get(e.family).push(el('option', { value: k }, e.name)); } }); this.list.replaceChildren(...[...all].map(([f, l]) => el('optgroup', { label: f }, ...l))); }
    this.list.value = this.index; this.label.textContent = this.engine.short; this.bars.forEach((b, c) => { const name = this.says(x.fo_show_first(c), 11); b.firstChild.textContent = name; b.setAttribute('aria-label', `Chapter ${c + 1}, ${name}`); });
  }
  write(i) {
    const a = this.app, x = a.core, can = this.can(i), pedal = !!x.fo_show_pedal(i) && el('button', { class: 'plain' }, 'Hold the gas'), slides = x.fo_show_slides(i); if (pedal) held(pedal, (v) => { this.gas = v ? 1 : 0; });
    this.flips[i] = can && el('button', { class: 'plain', onclick: () => this.flip(!this.flipped) }, this.says(i, 5));
    const knob = slides ? el('input', { type: 'range', min: 0, max: 1, step: 0.01, 'aria-label': slides === CLOCK ? 'Speed of the clock' : 'How far the parts are taken apart' }) : null; if (knob) { knob.oninput = knob.onpointerdown = () => { this.slide = +knob.value; this.slid(knob, this.slide); }; knob.ends = [this.says(i, 9), this.says(i, 10)]; knob.value = 0; this.slid(knob, 0); this.sliders[i] = knob; }
    const words = this.says(i, i === LIVE && !can ? 4 : 1).split(/\[(.+?)\]/), told = this.says(i, 8).split('\n'), all = this.names[i] = [], text = el('p', {}, ...words.map((w, k) => { if (k % 2 === 0) return w; const n = all.length, b = el('a', { class: 'term', role: 'button', tabIndex: 0, title: 'What is that?', onclick: () => this.explain(n), onkeydown: (e) => { if (['Enter', 'Space'].includes(e.code)) { e.preventDefault(); this.keyed = true; this.explain(n); } } }, w); all.push([b]); return b; }));
    all.forEach((q, k) => { const [name, what] = told[k].split('|'); q.push(el('button', { class: 'gloss', onclick: () => this.explain(-1) }, el('b', {}, name[0].toUpperCase() + name.slice(1)), el('span', {}, what), el('i', { html: icon.close }))); });
    const again = !i && this.left > 1 && el('button', { class: 'plain', onclick: () => this.go(this.left) }, `Go on: ${this.says(this.left, 0)}`);
    return el('article', {}, el('small', {}, this.says(i, 2)), el('h2', { tabIndex: -1 }, this.says(i, 0)), el('div', { class: 'text' }, text, ...all.map((q) => q[1])), (pedal || can || knob || again) && el('div', { class: 'try' }, pedal, knob && el('div', { class: 'run' }, knob, el('span', {}, knob.ends[0]), el('span', {}, knob.ends[1])), this.flips[i], again));
  }
  // The text of a page gives way to what one of its terms means, on the same place, so nothing moves. -1: back to the text.
  explain(k, quiet) {
    const was = this.word, now = this.names[this.page]; if (k === was || !now) return; this.word = k; this.steps[this.page].classList.toggle('asks', k >= 0); now.forEach(([, g], n) => g.classList.toggle('now', n === k)); if (quiet) return; (k >= 0 ? now[k][1] : now[was][0]).focus({ preventScroll: true });
  }
  // Has the page's switch something to change? A muffler that is off already cannot come off.
  can(i) { const x = this.app.core, a = this.app, k = x.fo_show_shows(i), what = x.fo_show_switch(k, i), parts = a.index === k ? a.build.parts : {}; return !!what && !(what === MUFFLER && (Number(parts.muffler || 0) === 3 || Number(parts.exit || 0) === 2)); }
  others() { return [...$('#app').children].filter((n) => n !== this.box); }
  before() { if (this.page === this.first) this.close(); else this.go(this.page - 1); }
  after() { if (this.page < PAGES - 1) this.go(this.page + 1); else this.close(0); }
  // again: a chapter that is pressed starts over, also from its first page.
  go(i, again) {
    const index = this.app.core.fo_show_shows(i); if (!this.on || i < 0 || i >= PAGES || (i === this.page && !again && index === this.index)) return; if (i === this.page && index === this.index) { this.slide = -1; this.still(false); return; } const a = this.app, x = a.core, starts = i === 1 && this.page === 0; this.explain(-1, true); if (this.flipped) this.flip(false); const boost = this.page >= BOOST; this.page = i; this.gas = 0; this.slide = -1; this.ripe = 0; if (i < this.first) this.first = 0;
    const other = index !== this.index; if (other) { this.index = index; this.engine = a.engines[index]; }
    // As the engine comes in the list, or your own build of it. On the pages about boost only your parts, and always the factory's valve: what they say about the boost, the lag and the valve is about that.
    const own = ownBuild(this.engine), mine = a.engine === this.engine; this.build = i >= BOOST ? { parts: mine ? a.build.parts : own.parts, tune: { ...own.tune, bov: this.engine.tune.bov } } : mine ? a.build : own;
    this.film.load(this.engine, this.build); if (other) { this.fed = null; x.fo_show_open(index, ...this.engine.levels, i); }
    this.steps.forEach((s, k) => { s.inert = k !== i; s.classList.toggle('now', k === i); }); const c = x.fo_show_chapter(i); this.bars.forEach((b, k) => { if (k === c) b.setAttribute('aria-current', 'step'); else b.removeAttribute('aria-current'); }); this.fill(0);
    this.where.textContent = this.says(i, 2); this.offer(); this.canvas.setAttribute('aria-label', this.says(i, 12)); const out = this.says(i, 7), waits = !!x.fo_show_pauses(i);
    this.back.textContent = i ? 'Back' : toured.get() ? 'Close' : 'Skip'; this.next.textContent = !i && this.left > 1 ? 'From the start' : this.says(i, 3); this.leave.hidden = !out; this.leave.textContent = out; this.hold.hidden = !waits; this.still(false); $('h2', this.steps[i]).focus({ preventScroll: true });
    // Browsers allow sound from here on, because something was pressed. Until it runs somebody may have turned a few pages, or left.
    if (i && !a.started) this.coming ??= a.begin(true).then(() => { this.coming = null; if (!a.started) this.close(); else if (this.on) this.play(this.page === 1 ? 'cold' : 'warm'); else a.play('cold'); });
    else if (starts) this.play('cold'); else if (a.started && other) this.play('warm'); else if (a.started) { this.ear(); if (boost !== i >= BOOST) a.sound.tune(this.build.tune); }
  }
  // Sound and picture stand still together, on the pages that can.
  still(on) { this.paused = on && !this.hold.hidden; this.hold.classList.toggle('on', this.paused); this.hold.setAttribute('aria-label', this.paused ? 'Go on' : 'Pause'); }
  // How far the walk has come: the chapters before are full, and this one as far as its pages were seen.
  fill(over) { const x = this.app.core, c = x.fo_show_chapter(this.page), from = x.fo_show_first(c), n = x.fo_show_first(c + 1) - from, part = (this.page - from + (this.turns ? over : 1)) / n; this.bars.forEach((b, k) => b.style.setProperty('--k', k < c ? 1 : k > c ? 0 : part)); }
  // Does this page turn by itself? Not for those who asked for less motion, nor for those who use keys or a screen reader: they take the time they need.
  get turns() { return !this.hold.hidden && !this.keyed && !matchMedia('(prefers-reduced-motion: reduce)').matches; }
  slid(knob, v) { knob.style.setProperty('--v', `${v * 100}%`); knob.setAttribute('aria-valuetext', v < 0.005 ? knob.ends[0] : v > 0.995 ? knob.ends[1] : `${Math.round(v * 100)}%`); }

  // Fingers and the mouse. One finger to the side turns the page, wherever nothing else is to be pressed; a tap on the picture holds it still. The mouse, or two fingers, turn the engine.
  touch() {
    const box = this.box, d = this.downs, end = new AbortController(), on = (n, k, f, o) => n.addEventListener(k, f, { signal: end.signal, ...o }), mid = () => { const [p, q] = [...d.values()].filter((e) => e.free); return q && { x: (p.x + q.x) / 2, y: (p.y + q.y) / 2, l: Math.hypot(p.x - q.x, p.y - q.y) || 1 }; }; let two = null, many = false; this.end = end;
    on(box, 'pointerdown', (e) => {
      const t = e.target; if (this.word >= 0 && !t.closest('.gloss, .term')) { this.explain(-1, true); if (t === this.canvas) return; } if (e.button > 0) return;
      const free = !t.closest('button, input, a, label'); if (free && !d.size) many = false; d.set(e.pointerId, { x: e.clientX, y: e.clientY, x0: e.clientX, y0: e.clientY, t: performance.now(), free, mouse: e.pointerType === 'mouse', picture: t === this.canvas }); two = mid(); if (two) many = true; if (free && e.pointerType === 'mouse' && t === this.canvas) box.setPointerCapture(e.pointerId);
    });
    on(box, 'pointermove', (e) => { const p = d.get(e.pointerId); if (!p?.free) return; const dx = e.clientX - p.x, dy = e.clientY - p.y; p.x = e.clientX; p.y = e.clientY; if (p.mouse) { if (p.picture) this.film.drag(dx, dy); } else if (two) { const now = mid(); if (now) { this.film.drag(now.x - two.x, now.y - two.y); this.film.pinch(now.l / two.l); } two = now; } });
    on(window, 'pointerup', (e) => { const p = d.get(e.pointerId); d.delete(e.pointerId); two = mid(); if (!p?.free || many || !this.on) return; const dx = e.clientX - p.x0, dy = e.clientY - p.y0, far = Math.hypot(dx, dy); if (!p.mouse && Math.abs(dx) > 48 && Math.abs(dx) > Math.abs(dy) * 1.4) { if (dx < 0) this.after(); else if (this.page) this.before(); } else if (p.picture && far < 8 && performance.now() - p.t < 500) this.still(!this.paused); });
    on(window, 'pointercancel', (e) => { d.delete(e.pointerId); two = mid(); }); on(this.canvas, 'wheel', (e) => { e.preventDefault(); this.film.pinch(Math.exp(-e.deltaY * 0.0015)); }, { passive: false });
    on(box, 'click', (e) => { if (e.isTrusted && !e.detail) this.keyed = true; }, { capture: true });        // pressed, but not with a finger or the mouse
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
    if (this.fed) { const at = x.fo_show_news(); new Float32Array(x.memory.buffer, at, this.fed.length).set(this.fed); this.fed = null; x.fo_show_feed(); }
    x.fo_show_press(this.gas, this.flipped ? 1 : 0, this.slide, this.paused ? 1 : 0); const at = x.fo_show_step(this.page, dt, this.w, this.h), o = this.o = new Float64Array(x.memory.buffer, at, 11).slice(); this.shown = this.page; if (this.app.started) this.steer(o); this.film.frame(dt, o, this.page); const drawn = x.fo_show_draw(), [count, where] = new Float64Array(x.memory.buffer, drawn, 2);
    this.pen.setTransform(this.k, 0, 0, this.k, 0, 0); this.pen.clearRect(0, 0, this.w, this.h); play(this.pen, new Float32Array(x.memory.buffer, where, count));
    const knob = this.sliders[this.page]; if (knob && this.slide < 0 && Math.abs(knob.value - o[5]) > 0.004) { knob.value = o[5]; this.slid(knob, o[5]); }
    const over = Math.max(0, o[6]); if (Math.abs(over - this.over) > 0.003 || (over === 1 && this.over < 1)) { this.over = over; this.ring.style.strokeDasharray = `${over * 100} 100`; this.fill(over); }
    // The next page comes by itself when this one is over, but not under a finger, and not while somebody reads what a term means.
    if (over >= 1 && this.turns && !this.paused && !this.downs.size && this.word < 0) { this.ripe += dt; if (this.ripe > 0.4) this.go(this.page + 1); }
  }
  key(e, down) {
    const c = e.code; if (c === 'KeyW' || c === 'ArrowUp') { if (this.app.core.fo_show_pedal(this.page)) this.gas = down ? 1 : 0; e.preventDefault(); return; } if (!down) return; if (c === 'Space') e.preventDefault(); if (e.repeat) return;
    if (c === 'Tab') { this.keyed = true; this.fill(1); } else if (c === 'ArrowRight' || c === 'Enter') { if (c === 'Enter' || this.page < PAGES - 1) this.after(); } else if (c === 'ArrowLeft') { if (this.page > this.first) this.before(); } else if (c === 'Space') this.still(!this.paused); else if (c === 'Escape') { if (this.word >= 0) this.explain(-1); else this.close(); } else { const n = /^(?:Digit|Numpad)([1-9])$/.exec(c)?.[1]; if (this.bars[n - 1]) this.go(this.app.core.fo_show_first(n - 1), true); }
  }
  // Leaves the walk, and keeps the page to go on with. The title and the first sound are no place to come back to, and after the last page there is none.
  close(at = this.page) {
    if (!this.on) return; const a = this.app, d = a.sound, key = this.asked && this.box.contains(document.activeElement); this.on = false; this.end.abort(); toured.set(); if (at > 1 || !at && this.page) toured.leave(at); this.app.core.fo_show_close(); this.film.close(); this.box.hidden = true; this.box.replaceChildren(); for (const n of this.others()) n.inert = false;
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
