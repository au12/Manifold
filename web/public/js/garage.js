// Exhaust and engine: what can be changed on a car, and the panel where you change it.
import { STOCK, RANGE, saveBuild, stockBuild } from './state.js';
import { PARTS, TUNE, S, numbers } from './audio.js';
import { PART } from './model.js';
import { Sheet, Strip } from './panels.js';
import { $, bring, choice, el, fmt, held, icon, revBar, segs, slider, toast, toggle } from './ui.js';

const { intake: _, ...EXHAUST } = STOCK;             // a ready-made exhaust leaves the intake alone
const O = (value, name, text, word = name) => ({ value, name, text, word });      // word: a short name, to go under the part in the strip
export const OPTIONS = {
  manifold: { title: 'Headers', options: [O(0, 'Factory manifold', 'Pipes as the maker cast or bent them.', 'Headers'), O(1, 'Equal-length', 'Every pulse travels the same distance. Cleaner and higher; it removes a boxer\'s rumble.'), O(2, 'Long-tube', 'Two thirds longer. Deeper, with a stronger pull low down.')] },
  cat: { title: 'Downpipe and catalyst', options: [O(0, 'Factory catalyst', 'Thousands of hair-thin channels. Eats treble and swallows pops.', 'Catalyst'), O(1, 'High-flow cat', 'A coarser core: sharper and freer, still filtered.', 'High-flow'), O(2, 'Catless', 'An empty pipe. Raw, loud, and every pop gets out. For track use.')] },
  mid: { title: 'Middle section', options: [O(0, 'Factory middle', 'As it left the factory.', 'Resonator'), O(1, 'Resonator delete', 'Takes out the chamber that hides the drone.', 'No resonator'), O(2, 'X-pipe', 'Joins both banks: smoother, higher, more exotic.'), O(3, 'H-pipe', 'A small bridge between banks: keeps the V8 thump.')] },
  muffler: { title: 'Muffler', options: [O(0, 'Factory muffler', 'The can it was built with, packed to keep it quiet.', 'Muffler'), O(1, 'Sport cat-back', 'Freer than most factory cans, still civil.', 'Cat-back'), O(2, 'Race muffler', 'Straight through with thin packing.'), O(3, 'No muffler', 'Just pipe.')] },
  exit: { title: 'Where it ends', options: [O(0, 'Rear exit', 'Behind the car.'), O(1, 'Side exit', 'Ahead of the rear wheel: a shorter pipe, a harder note.'), O(2, 'Open headers', 'Nothing after the collector. Drag strip only.')] },
};
export const has = (e) => ({ manifold: e.layout !== 'radial' && new Set(e.cyl.map((c) => c.bank)).size <= 2 && (e.cyl.length > 1), cat: !!e.exhaust.cats, mid: !e.exhaust.fixed, muffler: !!e.exhaust.muffler, exit: !e.exhaust.fixed });
export const breathes = (e) => e.kind === 'four-stroke' && !e.diesel && !!e.exhaust.cats;             // road cars with an airbox to take off
const banks = (e) => new Set(e.cyl.map((c) => c.bank)).size;
export function optionsFor(e, key) {
  return OPTIONS[key].options.filter((o) => { if (key === 'mid') return o.value === 1 ? e.exhaust.resonator : o.value >= 2 ? banks(e) === 2 : true; if (key === 'manifold') return o.value !== 2 || (e.blown === 'none' && e.kind !== 'two-stroke'); return true; })
    .map((o) => { if (key === 'muffler' && e.family === 'Bikes') { const name = ['Factory can', 'Sport can', 'Race can', 'No can'][o.value]; return { ...o, name, word: o.value ? name : o.word }; } if (key === 'muffler' && o.value === 1 && !e.exhaust.cats) return { ...o, name: 'Sport muffler', word: 'Sport' }; return key === 'mid' && !o.value && !e.exhaust.resonator ? { ...o, word: 'Middle' } : o; });
}
export function groupsFor(e, parts) {
  const h = has(e), P = { cat: [PART.Cat], mid: [PART.Resonator], muffler: [PART.Muffler], exit: [PART.Tip], manifold: [] }, open = parts.exit === 2, out = [];
  for (const key of ['manifold', 'cat', 'mid', 'muffler', 'exit']) { if (!h[key] || (open && (key === 'cat' || key === 'mid' || key === 'muffler')) || optionsFor(e, key).length < 2) continue; const o = optionsFor(e, key).find((q) => q.value === parts[key]) || optionsFor(e, key)[0]; out.push({ key, parts: P[key], title: OPTIONS[key].title, now: o.name, word: o.word, changed: parts[key] !== 0 }); }
  return out;
}
export function presetsFor(e) {
  const p = (name, o) => ({ name, parts: { ...EXHAUST, ...o } }), h = has(e);
  if (e.exhaust.fixed) return h.muffler ? [p('Stock', {}), p('Sport', { muffler: 1 }), p('Race', { muffler: 2 }), p('No muffler', { muffler: 3 })] : [];
  const cat = h.cat ? 2 : 0, long = e.blown === 'none' && e.kind !== 'rotary' ? 2 : 1;
  return [p('Stock', {}), p(h.cat ? 'Cat-back' : 'Sport muffler', { muffler: 1 }), ...(h.cat ? [p(e.blown === 'turbo' ? 'Downpipe' : 'Cat delete', { cat: 2 })] : []), p('Full sport', { cat: h.cat ? 1 : 0, mid: e.exhaust.resonator ? 1 : 0, muffler: 1, tip: 1.15 }), p('Race', { manifold: banks(e) <= 2 ? long : 0, cat, mid: e.exhaust.resonator ? 1 : 0, muffler: 2, tip: 1.2 }), p('Straight pipe', { cat, mid: e.exhaust.resonator ? 1 : 0, muffler: 3 }), p('Open headers', { exit: 2 })];
}
export const sameParts = (a, b) => Object.keys(EXHAUST).every((k) => a[k] === b[k]);

export const TUNES = (e) => (e.flap ? [['Stock', 'As nature mapped it.', {}], ...e.kits.map((k) => [k.name, k.text, k.tune, k.parts])] : e.hitMiss ? [
  ['Stock', 'As the maker set it.', {}],
  ['Show', 'Heavy flywheels, slowest idle: one hit, then a long coast.', { idle: e.tune.idle * 0.75, flywheel: 1.6 }],
  ['Work', 'A faster governor, for a saw or a pump on the belt.', { idle: e.tune.idle * 1.15, redline: e.tune.redline * 1.1 }],
  ['Race', 'Bigger cam, light flywheels and a faster governor still.', { lope: 0.45, flywheel: 0.6, redline: e.tune.redline * 1.2 }],
] : [
  ['Stock', 'As the maker mapped it.', {}],
  ['Street', e.blown === 'none' ? 'A few more revs and a little life on the overrun.' : 'More boost and a little life on the overrun.', { crackle: Math.max(e.tune.crackle, 0.3), popWindow: Math.max(e.tune.popWindow, 1.2), boost: e.tune.boost * 1.15, redline: e.tune.redline * 1.02 }],
  ['Pops and bangs', 'Fuel left on after you lift, lit as late as possible.', { crackle: 1, popLoud: 1.3, popWindow: 3, popFrom: 0.2, brap: Math.max(e.tune.brap, 0.8) }],
  ['Race', 'Everything on: bigger cam, light flywheel' + (e.blown === 'turbo' ? ', anti-lag.' : '.'), { crackle: 0.5, popLoud: 1.1, popWindow: 2, lope: 0.45, flywheel: 0.6, redline: e.tune.redline * 1.06, boost: e.tune.boost * 1.4, antiLag: e.blown === 'turbo' ? 1 : 0, brap: 0.7, launch: 0.55 }],
  ...e.kits.map((k) => [k.name, k.text, k.tune, k.parts]),
]);

// ---- the garage as lists of rows, for the web and, through tools/build-phone.mjs, for the phone apps ---------------------------
// A row changes one number of the build. kind: pick (cards), seg (a few words side by side), slide, flip (a switch).
// hide: not shown while another number has one of these values. point: which pipes to outline while a section is being used, as bits.
const clean = (o) => Object.fromEntries(Object.entries(o).filter(([, v]) => v !== undefined && v !== null && v !== false));
const slide = (e, k, label, hint) => { const [min, max] = RANGE[k](e); return clean({ kind: 'slide', id: TUNE[k], label, hint, min, max }); };
const flip = (id, label, hint, on = 1) => clean({ kind: 'flip', id, label, hint, on });
const section = (title, rows, more = {}) => ({ title, rows: rows.filter(Boolean), ...more });
const OPEN = [[PARTS.exit, [2]]], NOPOPS = [[TUNE.crackle, [0]]];
const POINT = { manifold: [], cat: [PART.Cat], mid: [PART.Resonator], muffler: [PART.Muffler], exit: [PART.Tip] };

export function exhaustRows(e) {
  const h = has(e), out = [];
  for (const key of ['manifold', 'cat', 'mid', 'muffler', 'exit']) {
    const options = h[key] ? optionsFor(e, key) : []; if (options.length < 2) continue;
    out.push(section(OPTIONS[key].title, [clean({ kind: 'pick', id: PARTS[key], label: OPTIONS[key].title, options: options.map((o) => ({ v: o.value, name: o.name, text: o.text })) })], clean({ point: POINT[key].reduce((n, p) => n | 1 << p, 0), hide: ['cat', 'mid', 'muffler'].includes(key) ? OPEN : null })));
  }
  if (e.exhaust.valve) out.push(section('Exhaust valve', [{ kind: 'seg', id: PARTS.valve, label: 'Exhaust valve', hint: 'A flap in the muffler. Automatic opens it with the revs.', options: [{ v: 0, name: 'Automatic' }, { v: 1, name: 'Open' }, { v: 2, name: 'Closed' }] }], { point: 1 << PART.Muffler, hide: [...OPEN, [PARTS.muffler, [2, 3]]] }));
  if (e.flap) return [section('Sizes', [{ kind: 'slide', id: PARTS.tip, label: 'Neck diameter', hint: 'A wide one is lower and more relaxed about it.', min: 0.6, max: 1.6, step: 0.05 }], { point: 1 << PART.Tip })];
  out.push(section('Material', [{ kind: 'seg', id: PARTS.metal, label: 'Material', hint: 'The walls ring too. Thin titanium adds a metallic edge.', options: [{ v: 0, name: 'Stainless' }, { v: 1, name: 'Titanium' }, { v: 2, name: 'Mild steel' }] }], { point: 0 }));
  out.push(section('Sizes', [!e.exhaust.fixed && { kind: 'slide', id: PARTS.pipe, label: 'Pipe diameter', hint: 'Wider flows better and sounds deeper.', min: 0.7, max: 1.5, step: 0.05 }, { kind: 'slide', id: PARTS.tip, label: 'Tip diameter', hint: 'A wide tip lets more treble out.', min: 0.6, max: 1.6, step: 0.05 }], { point: 1 << PART.Tip | 1 << PART.Pipe }));
  return out;
}
export function tuneRows(e) {
  const S = (...a) => slide(e, ...a), out = [], T = TUNE;
  if (e.flap) {                                                        // it needs no pops, and uses their numbers for its own: see retune() in engine.hpp
    out.push(section('Gas', [S('popLoud', 'Lunch', 'How much there is to work with.'), S('popSharp', 'Tension', 'Tight ones hurry. Loose ones take their time.'), S('brap', 'Moisture', 'Best left low.')]));
    out.push(section('Limiter', [S('launch', 'Launch rpm', 'Hold brake and gas in first gear. It holds everything in until you let go of the brake.'), flip(T.softLimit, 'Soft rev limiter', 'Closes the throttle instead of cutting the spark. Quieter, no stutter.')]));
  } else if (!e.diesel && !e.hitMiss) {                               // a hit-and-miss engine burns every charge it takes, and has no limiter but its governor
    out.push(section('Pops and burble', [flip(T.crackle, 'Pops when you lift', 'Unburned fuel lighting up in the hot exhaust.', Math.max(0.5, e.tune.crackle)), ...[S('crackle', 'How many', 'A catalyst swallows some of these. Take it out for more.'), S('popLoud', 'How loud'), S('popSharp', 'Character', 'From a round thud to a dry crack.'), S('popWindow', 'How long after you lift'), S('popFrom', 'Only above')].map((r) => ({ ...r, hide: NOPOPS }))]));
    out.push(section(e.gears ? 'Shifts and limiter' : 'Limiter', [e.gears && S('brap', 'Brap between gears', 'On quick shifts the charge is lit so late that it burns in the exhaust.'), e.gears && S('launch', 'Launch rpm', 'Hold brake and gas in first gear. It bounces off this until you let go of the brake.'), flip(T.fuelCut, 'Cut fuel when coasting', 'What road cars do. Off, it keeps burbling all the way down.'), flip(T.softLimit, 'Soft rev limiter', 'Closes the throttle instead of cutting the spark. Quieter, no stutter.')]));
  }
  if (e.blown === 'turbo') out.push(section('Turbo', [S('boost', 'Boost'), S('spool', 'Turbo size', 'A big one makes you wait.'), S('whistle', 'Whistle'), { kind: 'seg', id: T.bov, label: 'When you lift off', options: [{ v: 1, name: 'Blow-off' }, { v: 3, name: 'Light flutter' }, { v: 2, name: 'Flutter' }, { v: 0, name: 'Quiet' }] }, !e.diesel && flip(T.antiLag, 'Anti-lag', 'Burns fuel in the manifold to keep the turbo spinning. Rally-loud.')]));
  if (e.blown === 'roots') out.push(section('Supercharger', [S('boost', 'Boost', e.geared ? 'Quicker gears: more boost and a higher whine.' : 'A smaller pulley: more boost and a higher whine.'), S('whistle', 'Whine')]));
  if (breathes(e)) out.push(section('Air', [flip(PARTS.intake, 'Cold air intake', e.blown === 'none' ? 'An open filter instead of the airbox, which was there to keep the intake quiet.' : `An open filter instead of the airbox. You hear the ${e.blown === 'turbo' ? 'turbo' : 'supercharger'} much more.`), e.blown !== 'none' && flip(T.water, 'Water-methanol injection', 'Sprayed in under boost. It cools the charge, so there is more of it and it can burn sooner.')]));
  out.push(section('Engine', [S('redline', 'Redline'), S('idle', 'Idle speed', `With a light flywheel${e.kind === 'four-stroke' && !e.diesel ? ' or a wild cam' : ''} it may idle faster than this, so that it doesn't stall.`), e.kind === 'four-stroke' && !e.diesel && S('lope', 'Cam', 'More overlap leaks exhaust into the intake, and the idle starts to lope.'), S('flywheel', 'Flywheel weight', 'Light ones snap up and down.'), e.gears && S('finalDrive', 'Final drive', 'Shorter gears pull harder and run out sooner.')]));
  return out;
}

// ---- the panel -------------------------------------------------------------------------------------------------------------------
const KEYS = { ...Object.fromEntries(Object.entries(PARTS).map(([k, id]) => [id, ['parts', k]])), ...Object.fromEntries(Object.entries(TUNE).map(([k, id]) => [id, ['tune', k]])) };     // where a row's number is kept
const pct = (v) => (v < 0.005 ? 'Off' : `${Math.round(v * 100)}%`), rpm = (v) => `${fmt(Math.round(v / 10) * 10)} rpm`, times = (v) => `${v.toFixed(2)}x`, bar = (v) => `${v.toFixed(2)} bar, ${(v * 14.5).toFixed(0)} psi`, wide = (v) => (Math.abs(v - 1) < 0.01 ? 'Factory' : `${v > 1 ? '+' : '\u2212'}${Math.abs(Math.round((v - 1) * 100))}%`);
const SAYS = { popSharp: (v) => (v < 0.75 ? 'Thud' : v < 1.35 ? 'Natural' : 'Crack'), popWindow: (v) => `${v.toFixed(1)} s`, popFrom: (v, T) => rpm(v * T.redline), launch: (v, T) => rpm(T.idle + v * (T.redline - T.idle)), boost: bar, spool: (v) => (v < 0.55 ? 'Small, quick' : v < 1.1 ? 'Medium' : 'Big, laggy'), redline: rpm, idle: rpm, lope: (v) => (v < 0.02 ? 'Factory' : v < 0.4 ? 'Hot' : v < 0.75 ? 'Race' : 'Barely idles'), flywheel: times, finalDrive: times, pipe: wide, tip: wide };

const rest = (t) => el('span', { class: 'rest' }, t);          // the words that a phone on its side has no room for
const MEASURING = () => [el('b', {}, 'Measuring'), el('small', {}, 'A dyno run, in the background')];
// The fart engine's own words for three of them.
const LUNCH = { popLoud: (v) => (v < 0.6 ? 'Salad' : v < 1.3 ? 'Sandwich' : v < 2 ? 'Beans' : 'Buffet'), popSharp: (v) => (v < 0.45 ? 'Relaxed' : v < 1.15 ? 'Normal' : 'Clenched'), brap: (v) => (v < 0.2 ? 'Dry' : v < 0.6 ? 'Damp' : 'Regrettable') };

export class Garage {
  constructor(app) { this.app = app; this.box = $('#drawer'); this.tab = 'exhaust'; this.id = 0; this.chosen = {}; }
  get open() { return !this.box.hidden; }
  show(part, tab) {
    const a = this.app, was = this.open; this.tab = tab || (part ? 'exhaust' : this.tab); this.box.hidden = false; document.body.classList.add('garage'); a.deck.shut(); a.view(this.tab === 'exhaust' ? 'exhaust' : 'engine'); this.draw(); a.layout(); if (!was) this.settle(); a.deck.tell(); this.picked = null;          // on a phone on its side the panel has no width before that
    if (part) requestAnimationFrame(() => { const n = $(`[data-id="${PARTS[part]}"]`, this.box); n?.scrollIntoView({ block: 'start', behavior: was ? 'smooth' : 'auto' }); });
  }
  hide() { if (!this.open) return; const key = this.box.contains(document.activeElement); this.box.hidden = true; document.body.classList.remove('garage'); const a = this.app; a.compare(false); a.press('gas', 0); a.view('engine'); a.layout(); a.deck.tell(); if (key) $('#b-garage').focus({ preventScroll: true }); }
  // Which card of each row that scrolls sideways is chosen, and where the row stands. `stood` says where they were before the panel was drawn again; without it they open.
  stands() { return new Map([...this.box.querySelectorAll('.chips, .pick')].map((n) => [n.dataset.id, n.scrollLeft])); }
  settle(stood) {
    for (const n of this.box.querySelectorAll('.chips, .pick')) { const id = n.dataset.id, b = $('[aria-checked=true], [aria-pressed=true]', n), k = [...n.children].indexOf(b), opens = !stood?.has(id), same = this.chosen[id] === k; this.chosen[id] = k; if (!opens) n.scrollLeft = stood.get(id); if (opens || !same) bring(n, b, opens); }
  }
  value(id) { const [set, k] = KEYS[id]; return Number(this.app.build[set][k]); }
  shown(o) { return !o.hide?.some(([id, vs]) => vs.includes(this.value(id))); }
  // What of the panel can be seen with this build. When that changes it is laid out again.
  shape(list) { return list.map((s) => (this.shown(s) ? s.rows.map((r) => (this.shown(r) ? 1 : 0)).join('') : '-')).join(); }
  change(id, v, point) { const a = this.app, [set, k] = KEYS[id]; a.build[set][k] = typeof a.build[set][k] === 'boolean' ? !!v : Number(v); this.picked = point; this.changed(set); }
  changed(set) {
    const a = this.app; a.built(set); this.measure(); const s = this.shape(this.list); if (s !== this.was) return this.draw(); for (const f of this.sync) f();
  }

  draw() {
    const a = this.app, e = a.engine, b = a.build, ex = this.tab === 'exhaust', top = $('.body', this.box)?.scrollTop, at = document.activeElement, focus = this.box.contains(at) && (at.closest('[data-id]')?.dataset.id || 'tabs'), about = `${e.id} ${this.tab}`, stood = this.about === about ? this.stands() : undefined; this.about = about; this.list = ex ? exhaustRows(e) : tuneRows(e); this.was = this.shape(this.list); this.sync = [];
    const tabs = segs([['exhaust', 'Exhaust'], ['tune', 'Engine']], this.tab, (k) => { this.tab = k; this.picked = null; a.view(k === 'exhaust' ? 'exhaust' : 'engine'); this.draw(); $('.body', this.box).scrollTop = 0; }, 'What to change'); tabs.dataset.id = 'tabs';
    this.box.className = this.tab; const undo = el('button', { class: 'tile', id: 'b-stock', 'aria-label': 'Back to stock', title: 'Back to stock', html: icon.reset, onclick: () => this.reset() }), says = this.words ||= el('p', { class: 'measured' }, ...MEASURING()); this.sync.push(() => { undo.hidden = !a.changes; compare.hidden = !a.changes; });
    const compare = held(el('button', { class: 'plain' }, 'Hold for stock'), (on) => { a.compare(on); compare.textContent = on ? 'Stock' : 'Hold for stock'; });
    this.sheet ||= new Sheet(el('canvas', { class: 'power' })); this.strip ||= new Strip(el('canvas', { class: 'pipes' }), null); this.strip.set(a.stage.sections, []); this.rev ||= revBar('Hold to rev', (v) => a.press('gas', v), 'W'); this.go ||= el('button', { class: 'plain', onclick: () => a.ignition() }, 'Start the engine');
    const kits = ex ? this.presets() : this.maps(), rows = this.list.filter((s) => this.shown(s)).map((s) => el('section', { 'data-id': s.rows[0]?.id }, el('h3', {}, s.title), ...s.rows.filter((r) => this.shown(r)).map((r) => { const n = this.row(r, s); n.dataset.id = r.id; return n; })));
    this.box.replaceChildren(el('div', { class: 'head' }, tabs, undo, el('button', { class: 'tile', 'aria-label': 'Copy a link to this build', title: 'Copy a link to this build', html: icon.link, onclick: () => a.share() }), el('button', { class: 'tile', 'aria-label': 'Close', title: 'Close (Esc)', html: icon.close, onclick: () => this.hide() })), says,
      el('div', { class: 'body' }, el('div', { class: 'against' }, this.sheet.b.c), ex && this.strip.b.c, kits, ...rows), el('div', { class: 'foot' }, this.go, this.rev, compare));
    this.toggleFoot(); if (top) $('.body', this.box).scrollTop = top; for (const f of this.sync) f(); this.settle(stood); if (focus) this.focus(focus); this.measure();
  }
  // Everything here is new after a change that shows or hides a row. Whoever works it by key stays on the same control.
  focus(id) { const n = $(`[data-id="${id}"]:not(section)`, this.box) || $('[data-id=tabs]', this.box); (n.matches('button') ? n : $('[aria-checked=true], [aria-pressed=true]', n) || $('button, input', n)).focus({ preventScroll: true }); }
  presets() { const a = this.app, P0 = a.build.parts, list = presetsFor(a.engine); if (!list.length) return null; const box = el('div', { class: 'chips', 'data-id': 'kits' }, ...list.map((p) => el('button', { class: 'chip', onclick: () => { Object.assign(P0, p.parts); this.picked = null; this.changed('parts'); this.draw(); } }, p.name))); this.sync.push(() => list.forEach((p, i) => box.children[i].setAttribute('aria-pressed', String(sameParts(p.parts, a.build.parts))))); return box; }
  maps() {
    const a = this.app, e = a.engine, b = a.build, list = TUNES(e), fits = ([, , o, p = {}]) => Object.keys(e.tune).every((k) => Math.abs(b.tune[k] - (o[k] ?? e.tune[k])) < 1e-6) && Object.keys(p).every((k) => b.parts[k] === p[k]), box = choice({ label: 'Maps', value: list.findIndex(fits), options: list.map(([name, text], i) => ({ value: i, name, text })), on: (i) => { const [, , o, p] = list[i], whole = Object.keys(p || {}).length > 0; Object.assign(b.tune, e.tune, o); if (whole) Object.assign(b.parts, STOCK, p); this.changed(whole ? 'all' : 'tune'); this.draw(); } });
    box.dataset.id = 'maps'; this.sync.push(() => box.set(list.findIndex(fits))); return box;
  }
  row(r, s) {
    const a = this.app, [set, k] = KEYS[r.id], stock = set === 'parts' ? STOCK[k] : Number(a.engine.tune[k]), put = (v) => this.change(r.id, v, s.point); let n;
    if (r.kind === 'pick') { n = choice({ label: r.label, value: this.value(r.id), options: r.options.map((o) => ({ value: o.v, name: o.name, text: o.text })), on: (v) => { put(v); this.settle(this.stands()); } }); this.sync.push(() => n.set(this.value(r.id))); return n; }
    if (r.kind === 'seg') { const g = segs(r.options.map((o) => [o.v, o.name]), this.value(r.id), put, r.label); this.sync.push(() => g.set(this.value(r.id))); return el('div', { class: 'line2' }, r.label !== s.title && el('b', {}, r.label), g, r.hint && el('small', {}, r.hint)); }
    if (r.kind === 'flip') { n = toggle({ label: r.label, hint: r.hint, value: this.value(r.id) > 0, on: (v) => put(v ? r.on : 0) }); this.sync.push(() => n.setAttribute('aria-checked', String(this.value(r.id) > 0))); return n; }
    n = slider({ label: r.label, hint: r.hint, min: r.min, max: r.max, step: r.step, value: this.value(r.id), base: stock, show: (v) => ((a.engine.flap && LUNCH[k]) || SAYS[k] || pct)(v, a.build.tune), on: (v) => (set === 'parts' ? this.later(() => put(v)) : put(v)) }); this.sync.push(() => n.sync(this.value(r.id))); return n;
  }
  later(f) { clearTimeout(this.t); this.t = setTimeout(f, 60); }         // every new pipe size is a new set of pipes: not for each pixel the mouse moves
  reset() {
    const a = this.app, e = a.engine, was = a.build; a.build = stockBuild(e); this.picked = null; this.changed('all'); this.draw();
    toast('Back to stock', ['Undo', () => { if (a.engine !== e || a.quiz.on) return saveBuild(e, was); a.build = was; this.changed('all'); this.draw(); }]);          // a build belongs to its engine, whichever is on the screen by now
  }
  toggleFoot() { if (!this.go) return; const on = this.app.on; this.go.hidden = !document.body.classList.contains('bare') || on; this.rev.hidden = !document.body.classList.contains('bare') || !on; }
  frame(dt, s) { if (!this.open) return; const a = this.app; this.sheet.draw(dt); if (s && this.tab === 'exhaust') this.strip.draw(a.engine, s, a.stage, a.pace, this.picked ? Object.values(PART).filter((p) => this.picked >> p & 1) : null); if (this.saw !== a.on) { this.saw = a.on; this.toggleFoot(); } if (s) this.rev.show(Math.max(a.ped.gas, s[S.pedal])); }

  // Measures the build against stock on the background dyno.
  measure() {
    // Another engine: what was measured on the last one, and a slider still settling, are not about this one.
    if (this.of !== this.app.engine) { this.of = this.app.engine; this.id++; clearTimeout(this.t); this.sheet.clear(); this.words.replaceChildren(...MEASURING()); }
    clearTimeout(this.m); this.m = setTimeout(() => {
      const a = this.app, e = a.engine, b = a.build; if (!this.open) return;
      if (!this.w) { this.w = new Worker(new URL('./dyno.js', import.meta.url)); this.w.postMessage({ wasm: a.wasm }); this.w.onmessage = (m) => { if (m.data.id === this.id) this.plot(m.data); }; this.w.onerror = () => { this.words.replaceChildren(el('b', {}, 'No dyno'), el('small', {}, 'It could not start in this browser.')); }; }
      this.w.postMessage({ id: ++this.id, index: a.index, levels: e.levels, redline: e.redline, set: { ...numbers(PARTS, b.parts), ...numbers(TUNE, b.tune) } });
    }, 160);
  }
  plot({ stock, now }) {
    const e = this.app.engine; if (e !== this.of) return; const hp = (r) => r.map(([n, t]) => [n, Math.max(0, t) * n / 7127 * e.scale]), A = hp(stock), B = hp(now), best = (d) => d.reduce((a, q) => (q[1] > a[1] ? q : a)), a = best(A), b = best(B), db = now.reduce((t, q) => t + q[2], 0) / now.length - stock.reduce((t, q) => t + q[2], 0) / stock.length, gain = Math.abs(b[1] / a[1] - 1) < 0.006 ? 0 : Math.round(b[1]) - Math.round(a[1]); this.sheet.show(A, B);
    this.words.replaceChildren(el('b', {}, `${fmt(b[1])} hp`), el('span', {}, ` at ${fmt(Math.round(b[0] / 10) * 10)} rpm${gain ? `, ${Math.abs(gain)} ${gain > 0 ? 'more' : 'less'}` : ''}`, gain ? rest(' than stock') : null), !this.app.changes ? el('small', {}, 'As it left the factory') : Math.abs(db) < 0.7 ? el('small', {}, rest('About '), 'as loud as stock') : el('small', {}, `${Math.abs(db).toFixed(0)} dB ${db > 0 ? 'louder' : 'quieter'}`, rest(` than stock${db > 5 ? `: ${(2 ** (db / 10)).toFixed(1)} times as loud to the ear` : ''}`)));
  }
}
