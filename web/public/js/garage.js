// Exhaust and tune: the drawer where you change the car.
import { STOCK, RANGE, link, stockBuild } from './state.js';
import { PARTS, TUNE, numbers } from './audio.js';
import { PART } from './model.js';
import { el, slider, toggle, choice, icon, toast, paint, fmt, $ } from './ui.js';
import { clamp } from './math.js';

const { intake: _, ...EXHAUST } = STOCK;             // a ready-made exhaust leaves the intake alone
const O = (value, name, text) => ({ value, name, text });
export const OPTIONS = {
  manifold: { title: 'Headers', options: [O(0, 'Factory manifold', 'Pipes as the maker cast or bent them.'), O(1, 'Equal-length', 'Every pulse travels the same distance. Cleaner and higher; it removes a boxer\'s rumble.'), O(2, 'Long-tube', 'Two thirds longer. Deeper, with a stronger pull low down.')] },
  cat: { title: 'Downpipe and catalyst', options: [O(0, 'Factory catalyst', 'Thousands of hair-thin channels. Eats treble and swallows pops.'), O(1, 'High-flow cat', 'A coarser core: sharper and freer, still filtered.'), O(2, 'Catless', 'An empty pipe. Raw, loud, and every pop gets out. For track use.')] },
  mid: { title: 'Middle section', options: [O(0, 'Factory middle', 'As it left the factory.'), O(1, 'Resonator delete', 'Takes out the chamber that hides the drone.'), O(2, 'X-pipe', 'Joins both banks: smoother, higher, more exotic.'), O(3, 'H-pipe', 'A small bridge between banks: keeps the V8 thump.')] },
  muffler: { title: 'Muffler', options: [O(0, 'Factory muffler', 'Chambers that bounce sound back on itself.'), O(1, 'Sport cat-back', 'One packed chamber. Louder, still civil.'), O(2, 'Race muffler', 'Straight through with thin packing.'), O(3, 'No muffler', 'Just pipe.')] },
  exit: { title: 'Where it ends', options: [O(0, 'Rear exit', 'Behind the car.'), O(1, 'Side exit', 'Ahead of the rear wheel: a shorter pipe, a harder note.'), O(2, 'Open headers', 'Nothing after the collector. Drag strip only.')] },
};
export const has = (e) => ({ manifold: e.layout !== 'radial' && new Set(e.cyl.map((c) => c.bank)).size <= 2 && (e.cyl.length > 1), cat: !!e.exhaust.cats, mid: !e.exhaust.fixed, muffler: !!e.exhaust.muffler, exit: !e.exhaust.fixed });
export const breathes = (e) => e.kind === 'four-stroke' && !e.diesel && !!e.exhaust.cats;             // road cars with an airbox to take off
const banks = (e) => new Set(e.cyl.map((c) => c.bank)).size;
export function optionsFor(e, key) {
  return OPTIONS[key].options.filter((o) => { if (key === 'mid') return o.value === 1 ? e.exhaust.resonator : o.value >= 2 ? banks(e) === 2 : true; if (key === 'manifold') return o.value !== 2 || (e.blown === 'none' && e.kind !== 'two-stroke'); return true; })
    .map((o) => (key === 'muffler' && e.family === 'Bikes' ? { ...o, name: ['Factory can', 'Sport can', 'Race can', 'No can'][o.value] } : o));
}
export function groupsFor(e, parts) {
  const h = has(e), P = { cat: [PART.Cat], mid: [PART.Resonator], muffler: [PART.Muffler], exit: [PART.Tip], manifold: [] }, open = parts.exit === 2, out = [];
  for (const key of ['manifold', 'cat', 'mid', 'muffler', 'exit']) { if (!h[key] || (open && (key === 'cat' || key === 'mid' || key === 'muffler')) || optionsFor(e, key).length < 2) continue; const o = optionsFor(e, key).find((q) => q.value === parts[key]) || optionsFor(e, key)[0]; out.push({ key, parts: P[key], title: OPTIONS[key].title, now: o.name, changed: parts[key] !== 0 }); }
  return out;
}
export function presetsFor(e) {
  const p = (name, o) => ({ name, parts: { ...EXHAUST, ...o } }), h = has(e);
  if (e.exhaust.fixed) return h.muffler ? [p('Stock', {}), p('Sport', { muffler: 1 }), p('Race', { muffler: 2 }), p('No muffler', { muffler: 3 })] : [];
  const cat = h.cat ? 2 : 0, long = e.blown === 'none' && e.kind !== 'rotary' ? 2 : 1;
  return [p('Stock', {}), p('Cat-back', { muffler: 1 }), ...(h.cat ? [p(e.blown === 'turbo' ? 'Downpipe' : 'Cat delete', { cat: 2 })] : []), p('Full sport', { cat: h.cat ? 1 : 0, mid: e.exhaust.resonator ? 1 : 0, muffler: 1, tip: 1.15 }), p('Race', { manifold: banks(e) <= 2 ? long : 0, cat, mid: e.exhaust.resonator ? 1 : 0, muffler: 2, tip: 1.2 }), p('Straight pipe', { cat, mid: e.exhaust.resonator ? 1 : 0, muffler: 3 }), p('Open headers', { exit: 2 })];
}
export const sameParts = (a, b) => Object.keys(EXHAUST).every((k) => a[k] === b[k]);

export const TUNES = (e) => [
  ['Stock', 'As the maker mapped it.', {}],
  ['Street', e.blown === 'none' ? 'A few more revs and a little life on the overrun.' : 'More boost and a little life on the overrun.', { crackle: Math.max(e.tune.crackle, 0.45), popWindow: 1.6, boost: e.tune.boost * 1.15, redline: e.tune.redline * 1.02 }],
  ['Pops and bangs', 'Fuel left on after you lift, lit as late as possible.', { crackle: 1.3, popLoud: 1.5, popWindow: 4.5, popFrom: 0.2, brap: Math.max(e.tune.brap, 0.8) }],
  ['Race', 'Everything on: bigger cam, light flywheel' + (e.blown === 'turbo' ? ', anti-lag.' : '.'), { crackle: 0.9, popLoud: 1.2, popWindow: 5, lope: 0.45, flywheel: 0.6, redline: e.tune.redline * 1.06, boost: e.tune.boost * 1.4, antiLag: e.blown === 'turbo' ? 1 : 0, brap: 0.7, launch: 0.55 }],
  ...e.kits.map((k) => [k.name, k.text, k.tune, k.parts]),
];

export class Garage {
  constructor(app) { this.app = app; this.box = $('#drawer'); this.tab = 'exhaust'; this.id = 0; }
  get open() { return !this.box.hidden; }
  show(part, tab) { this.tab = tab || (part ? 'exhaust' : this.tab); this.box.hidden = false; document.body.classList.add('garage'); this.app.view(this.tab === 'exhaust' ? 'exhaust' : 'engine'); this.draw(); this.app.layout(); if (part) requestAnimationFrame(() => $(`[data-part=${part}]`, this.box)?.scrollIntoView({ block: 'start', behavior: 'smooth' })); }
  hide() { if (!this.open) return; this.box.hidden = true; document.body.classList.remove('garage'); this.app.view('engine'); this.app.layout(); }
  changed(what) { const a = this.app; a.built(what); this.measure(); }
  draw() {
    const a = this.app, e = a.engine, b = a.build, keep = $('.body', this.box)?.scrollTop, tabs = el('div', { class: 'seg', style: 'margin:0 20px 8px' }, ...[['exhaust', 'Exhaust'], ['tune', 'Tune']].map(([k, t]) => el('button', { 'aria-pressed': String(this.tab === k), onclick: () => { this.tab = k; a.view(k === 'exhaust' ? 'exhaust' : 'engine'); this.draw(); $('.body', this.box).scrollTop = 0; } }, t)));
    const hear = el('button', { class: 'second' }, 'Hold to hear stock'); const cmp = (on) => { hear.classList.toggle('held', on); a.compare(on); }; hear.addEventListener('pointerdown', () => cmp(true)); for (const n of ['pointerup', 'pointerleave', 'pointercancel']) hear.addEventListener(n, () => { if (hear.classList.contains('held')) cmp(false); });
    hear.addEventListener('keydown', (k) => { if ((k.key === ' ' || k.key === 'Enter') && !k.repeat) { k.preventDefault(); cmp(!hear.classList.contains('held')); } });
    this.dyno = el('canvas'); this.words = el('p', {}, 'Measuring.');
    this.box.replaceChildren(el('div', { class: 'head' }, el('h2', {}, 'Exhaust and tune'), el('button', { class: 'sq', 'aria-label': 'Close', html: icon.close, onclick: () => this.hide() })), tabs, el('div', { class: 'body' }, el('div', { class: 'dyno' }, this.dyno, this.words), ...(this.tab === 'exhaust' ? this.exhaust(e, b) : this.tune(e, b))),
      el('div', { class: 'foot' }, hear, el('button', { class: 'second', onclick: () => { a.build = stockBuild(e); this.changed('all'); this.draw(); toast('Back to stock'); } }, 'Reset'), el('button', { class: 'second', onclick: () => a.share() }, 'Copy link')));
    if (keep) $('.body', this.box).scrollTop = keep; this.measure();
  }
  exhaust(e, b) {
    const h = has(e), P = b.parts, set = (k, v) => { P[k] = v; this.changed('parts'); if (k === 'exit') this.draw(); }, out = [], ps = presetsFor(e);
    if (ps.length) out.push(el('h3', {}, 'Ready-made systems'), el('div', { style: 'display:flex;flex-wrap:wrap;gap:6px;margin-top:8px' }, ...ps.map((p) => el('button', { class: 'chip', style: 'border-color:var(--line-2)', 'aria-pressed': String(sameParts(p.parts, P)), onclick: () => { Object.assign(P, p.parts); this.changed('parts'); this.draw(); } }, p.name))));
    for (const key of ['manifold', 'cat', 'mid', 'muffler', 'exit']) { const os = h[key] ? optionsFor(e, key) : []; if (os.length < 2) continue; const off = P.exit === 2 && ['cat', 'mid', 'muffler'].includes(key); out.push(el('h3', { 'data-part': key }, OPTIONS[key].title), off && el('p', { class: 'sub' }, 'Not fitted while the headers are open.'), choice({ label: OPTIONS[key].title, value: P[key], options: os.map((o) => ({ ...o, off })), on: (v) => set(key, v) })); }
    if (e.exhaust.valve && P.exit !== 2 && P.muffler < 2) out.push(el('h3', {}, 'Exhaust valve'), el('p', { class: 'sub' }, 'A flap in the muffler. Automatic opens it with the revs.'), this.seg([[0, 'Automatic'], [1, 'Open'], [2, 'Closed']], P.valve, (v) => set('valve', v)));
    out.push(el('h3', {}, 'Material'), el('p', { class: 'sub' }, 'The walls ring too. Thin titanium adds a metallic edge.'), this.seg([[0, 'Stainless'], [1, 'Titanium'], [2, 'Mild steel']], P.metal, (v) => set('metal', v)), el('h3', {}, 'Sizes'));
    if (!e.exhaust.fixed) out.push(slider({ label: 'Pipe diameter', hint: 'Wider flows better and sounds deeper.', min: 0.7, max: 1.5, step: 0.05, value: P.pipe, base: 1, show: (v) => (v === 1 ? 'Factory' : `${v > 1 ? '+' : ''}${Math.round((v - 1) * 100)}%`), on: (v) => this.later(() => set('pipe', v)) }));
    out.push(slider({ label: 'Tip diameter', hint: 'A wide tip lets more treble out.', min: 0.6, max: 1.6, step: 0.05, value: P.tip, base: 1, show: (v) => (v === 1 ? 'Factory' : `${v > 1 ? '+' : ''}${Math.round((v - 1) * 100)}%`), on: (v) => this.later(() => set('tip', v)) })); return out;
  }
  later(f) { clearTimeout(this.t); this.t = setTimeout(f, 60); }
  seg(list, value, on) { const box = el('div', { class: 'seg' }); for (const [v, t] of list) box.append(el('button', { 'aria-pressed': String(v === value), onclick: (e) => { for (const b of box.children) b.setAttribute('aria-pressed', 'false'); e.currentTarget.setAttribute('aria-pressed', 'true'); on(v); } }, t)); return box; }
  tune(e, b) {
    const T = b.tune, set = (k, v) => { T[k] = Number(v); this.changed('tune'); }, pct = (v) => (v < 0.005 ? 'Off' : `${Math.round(v * 100)}%`), S = (k, label, hint, show = pct) => { const [min, max] = RANGE[k](e); return slider({ label, hint, min, max, value: T[k], base: e.tune[k], show, on: (v) => set(k, v) }); }, sec = (v) => `${v.toFixed(1)} s`, rpm = (v) => `${fmt(Math.round(v / 10) * 10)} rpm`, times = (v) => `${v.toFixed(2)}x`;
    const out = [el('h3', {}, 'Maps'), choice({ label: 'Maps', value: TUNES(e).findIndex(([, , o, p = {}]) => Object.keys(e.tune).every((k) => Math.abs(T[k] - (o[k] ?? e.tune[k])) < 1e-6) && Object.keys(p).every((k) => b.parts[k] === p[k])), options: TUNES(e).map(([name, text], i) => ({ value: i, name, text })), on: (i) => { const [, , o, p] = TUNES(e)[i], whole = Object.keys(p || {}).length > 0; Object.assign(T, e.tune, o); if (whole) Object.assign(b.parts, STOCK, p); this.changed(whole ? 'all' : 'tune'); this.draw(); } })];
    if (!e.diesel) {
      const on = T.crackle > 0.001; out.push(el('h3', {}, 'Pops and burble'), toggle({ label: 'Pops when you lift', hint: 'Unburnt fuel lighting up in the hot exhaust.', value: on, on: (v) => { T.crackle = v ? Math.max(0.5, e.tune.crackle) : 0; this.changed('tune'); this.draw(); } }));
      if (on) out.push(S('crackle', 'How many', 'A catalyst swallows some of these. Take it out for more.'), S('popLoud', 'How loud', null), S('popSharp', 'Character', 'From a round thud to a dry crack.', (v) => (v < 0.75 ? 'Thud' : v < 1.35 ? 'Natural' : 'Crack')), S('popWindow', 'How long after you lift', null, sec), S('popFrom', 'Only above', null, (v) => rpm(v * T.redline)));
      if (e.gears) out.push(el('h3', {}, 'Shifts and launch'), S('brap', 'Brap between gears', 'On quick shifts the charge is lit so late that it burns in the exhaust.'), S('launch', 'Launch rpm', 'Hold brake and throttle in first gear. It bounces off this until you let go of the brake.', (v) => rpm(T.idle + v * (T.redline - T.idle))));
      out.push(toggle({ label: 'Cut fuel when coasting', hint: 'What road cars do. Off, it keeps burbling all the way down.', value: T.fuelCut, on: (v) => set('fuelCut', v) }), toggle({ label: 'Soft rev limiter', hint: 'Closes the throttle instead of cutting the spark. Quieter, no stutter.', value: T.softLimit, on: (v) => set('softLimit', v) }));
    }
    if (e.blown === 'turbo') out.push(el('h3', {}, 'Turbo'), S('boost', 'Boost', null, (v) => `${v.toFixed(2)} bar, ${(v * 14.5).toFixed(0)} psi`), S('spool', 'Turbo size', 'A big one makes you wait.', (v) => (v < 0.55 ? 'Small, quick' : v < 1.1 ? 'Medium' : 'Big, laggy')), S('whistle', 'Whistle', null), el('p', { class: 'sub', style: 'margin-top:8px' }, 'When you lift off'), this.seg([[1, 'Blow-off'], [3, 'Light flutter'], [2, 'Flutter'], [0, 'Quiet']], T.bov, (v) => set('bov', v)), !e.diesel && toggle({ label: 'Anti-lag', hint: 'Burns fuel in the manifold to keep the turbo spinning. Rally-loud.', value: T.antiLag, on: (v) => set('antiLag', v) }));
    if (e.blown === 'roots') out.push(el('h3', {}, 'Supercharger'), S('boost', 'Boost', 'A smaller pulley.', (v) => `${v.toFixed(2)} bar, ${(v * 14.5).toFixed(0)} psi`), S('whistle', 'Whine', null));
    if (breathes(e)) out.push(el('h3', {}, 'Air'), toggle({ label: 'Cold air intake', hint: 'An open filter instead of the airbox, which was there to keep the intake quiet.', value: b.parts.intake === 1, on: (v) => { b.parts.intake = v ? 1 : 0; this.changed('parts'); } }), e.blown !== 'none' && toggle({ label: 'Water-methanol injection', hint: 'Sprayed in under boost. It cools the charge, so there is more of it and it can burn sooner.', value: T.water, on: (v) => set('water', v) }));
    out.push(el('h3', {}, 'Engine'), S('redline', 'Redline', null, rpm), S('idle', 'Idle speed', null, rpm), e.kind === 'four-stroke' && !e.diesel && S('lope', 'Cam', 'More overlap leaks exhaust into the intake, and the idle starts to lope.', (v) => (v < 0.02 ? 'Factory' : v < 0.4 ? 'Hot' : v < 0.75 ? 'Race' : 'Barely idles')), S('flywheel', 'Flywheel weight', 'Light ones snap up and down.', times)); if (e.gears) out.push(S('finalDrive', 'Final drive', 'Shorter gears pull harder and run out sooner.', times)); return out;
  }
  // Measures the build against stock on the background dyno.
  measure() { clearTimeout(this.m); this.m = setTimeout(() => { const a = this.app, e = a.engine, b = a.build; if (!this.open) return; if (!this.w) { this.w = new Worker(new URL('./dyno.js', import.meta.url)); this.w.postMessage({ wasm: a.wasm }); this.w.onmessage = (m) => { if (m.data.id === this.id) this.plot(m.data); }; this.w.onerror = () => { this.words.textContent = 'The dyno could not start in this browser.'; }; } this.w.postMessage({ id: ++this.id, index: a.index, levels: e.levels, redline: e.redline, set: { ...numbers(PARTS, b.parts), ...numbers(TUNE, b.tune) } }); }, 220); }
  plot({ stock, now }) {
    const p = paint(this.dyno); if (!p) return; const [x, w, h0] = p, h = h0 - 18, e = this.app.engine, hp = (r) => r.map(([n, t]) => [n, Math.max(0, t) * n / 7127]), A = hp(stock), B = hp(now), k = e.scale, top = Math.max(...A.map((q) => q[1]), ...B.map((q) => q[1])) * k * 1.12, r0 = A[0][0], r1 = Math.max(A.at(-1)[0], B.at(-1)[0]), X = (r) => (r - r0) / (r1 - r0) * w, Y = (v) => h - v / top * (h - 6);
    x.font = '400 12px Barlow'; x.fillStyle = '#8b9ba0'; x.textAlign = 'left'; x.fillText(`${fmt(r0)} rpm`, 0, h0 - 3); x.textAlign = 'right'; x.fillText(fmt(r1), w, h0 - 3); x.fillStyle = 'rgba(120,140,146,.28)'; for (let q = 0; q <= 3; q++) x.fillRect(0, h - q / 3 * (h - 6), w, 1);
    const line = (d, c, l, dash) => { x.beginPath(); d.forEach(([r, v], i) => { const px = X(r), py = Y(v * k); if (!i) x.moveTo(px, py); else { const [a, b] = d[i - 1], m = (X(a) + px) / 2; x.bezierCurveTo(m, Y(b * k), m, py, px, py); } }); x.setLineDash(dash || []); x.strokeStyle = c; x.lineWidth = l; x.stroke(); x.setLineDash([]); };
    line(A, '#7f9096', 1.5, [4, 4]); line(B, '#eeebe2', 2.4); const best = (d) => d.reduce((a, q) => (q[1] > a[1] ? q : a)), a = best(A), b = best(B), db = now.reduce((t, q) => t + q[2], 0) / now.length - stock.reduce((t, q) => t + q[2], 0) / stock.length, gain = Math.abs(b[1] / a[1] - 1) < 0.006 ? 0 : Math.round((b[1] - a[1]) * k), loud = Math.abs(db) < 0.7 ? 'About as loud as stock.' : `${Math.abs(db).toFixed(0)} dB ${db > 0 ? 'louder' : 'quieter'} than stock${db > 5 ? `: ${(2 ** (db / 10)).toFixed(1)} times as loud to the ear` : ''}.`;
    this.words.replaceChildren(el('b', {}, `${fmt(b[1] * k)} hp`), ` at ${fmt(Math.round(b[0] / 10) * 10)} rpm${gain ? `, ${Math.abs(gain)} ${gain > 0 ? 'more' : 'less'} than stock` : ''}. `, loud);
  }
}
