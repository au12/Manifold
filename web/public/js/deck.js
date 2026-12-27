// The cockpit: pedals, gear lever, tools, start button and instruments, and how they share the space there is.
import { S, FLAG } from './audio.js';
import { Order, Pressure, Spectrum, Strip, noteOf } from './panels.js';
import { settings, saveSettings, diff } from './state.js';
import { $, Board, el, flag, fmt, icon, rail, segs, toggle, toast, write } from './ui.js';
import { clamp, heatCss, mix } from './math.js';
import { niceTop } from './stage.js';

export const MICS = [['Outside', 'Behind the car, where the exhaust is.'], ['Engine bay', 'Hood up: valves, gears, belts and the intake.'], ['Cabin', 'From the driver\'s seat, through glass and carpet.'], ['Roadside', 'Beside the road. The car goes past by itself, and the pitch falls as it does.']];
export const PACES = [1, 0.5, 0.1, 0.02, 0.005, 0.001], VIEWS = [['engine', 'Engine'], ['exhaust', 'Exhaust'], ['apart', 'Taken apart']];
export const speed = (p) => (p > 0.99 ? 'Slow' : p > 0.45 ? 'Half' : `1/${Math.round(1 / p)}`);
const LEVER = ['Neutral, revs freely', 'Shifts by itself', 'You shift'], TITLES = { order: 'Firing order', pv: 'Pressure', fft: 'Spectrum', strip: 'Exhaust', dials: 'Rev counter', nums: 'Numbers', about: 'About' }, SHORT = { order: 'Firing', strip: 'Pipes' };
// Which instruments stand side by side. Those in one place share it, and you pick one.
const PLACES = { vast: [['order'], ['pv'], 'dials', ['fft'], ['strip']], wide: [['order', 'pv'], 'dials', ['fft', 'strip']], mid: ['dials', ['order', 'pv', 'fft', 'strip', 'about']], tall: null, flat: null }, PAGES = ['dials', 'nums', 'order', 'fft', 'pv', 'strip', 'about'];
const ease = (dt, rate) => 1 - Math.exp(-dt * rate);

export class Deck {
  constructor(app) {
    this.app = app; const box = $('#instruments').content.cloneNode(true); this.in = Object.fromEntries([...box.children].map((n) => [n.dataset.i, n])); $('#inst').append(box); for (const k in this.in) this.in[k].on = true;
    this.order = new Order($('#c-order')); this.pv = new Pressure($('#c-pv')); this.fft = new Spectrum($('#c-fft')); this.strip = new Strip($('#c-strip'), $('#parts'), (k) => app.garage.show(k));
    this.note = {}; for (const k of ['order', 'pv', 'fft', 'strip']) this.note[k] = el('span', { class: 'aside', 'data-n': k });
    this.n = { hint: $('#hint'), rpm: $('#rpm b'), gear: $('#gear b'), speed: $('#speed b'), unit: $('#speed i'), start: $('#start'), word: $('#start b'), ring: $('#ring'), red: $('#redline'), nums: $('#nums'), inst: $('#inst'), about: $('#about'), presets: $('#presets') }; this.presets = rail(this.n.presets);
    this.gas = new Pedal($('#gas'), 7, (v) => app.press('gas', v)); this.brake = new Pedal($('#brake'), 5, (v) => app.press('brake', v)); this.esc = new Esc($('#esc'), () => app.setEsc(!settings.traction)); this.shown = { rpm: 0, ring: -1 }; this.t = { slow: 0, num: 0 };
    const tool = (id, ic, name) => { const b = $(id); b.innerHTML = icon[ic]; b.append(el('span', {}, name)); return b.lastChild; };
    this.words = { garage: tool('#b-garage', 'wrench', 'Build'), view: tool('#b-view', 'engine', 'Engine'), mic: tool('#b-mic', 'mic', 'Outside'), pace: tool('#b-pace', 'slow', 'Slow'), demo: tool('#b-demo', 'wheel', 'Demo'), record: tool('#b-record', 'record', 'Record') };
    $('#prev').innerHTML = icon.left; $('#next').innerHTML = icon.right; $('#b-settings').innerHTML = icon.cog; $('#tab-quiz').insertAdjacentHTML('afterbegin', icon.ear); $('#car').after(el('i', { class: 'chev', html: icon.down }));
    this.views = segs(VIEWS.map(([k, t]) => [k, el('span', { html: icon[k] }, el('span', {}, t)), t]), 'engine', (v) => app.view(v), 'View'); this.views.querySelectorAll('button').forEach((b, i) => { b.dataset.view = VIEWS[i][0]; }); $('#views').append(this.views);
    this.lever = segs([[0, 'N', 'Neutral (N)'], [1, 'D', 'Shifts by itself (G)'], [2, 'M', 'You shift (G)']], 0, (v) => app.setLever(v), 'Gears'); this.says = el('small'); $('#lever').append(this.lever, this.says);
    this.road = el('i', { class: 'road' }, el('i')); this.hintText = el('span'); this.n.hint.append(this.road, this.hintText);
    new ResizeObserver(() => app.layout()).observe($('#deck')); this.fit = ''; this.w = innerWidth;
  }

  // ---- who stands where --------------------------------------------------------------------------------------------------
  // flat: a phone on its side. tall: an upright phone or a narrow window. mid, wide, vast: more and more instruments side by side.
  arrange(fit) {
    if (fit === this.fit) return; this.fit = fit; document.body.dataset.fit = fit; const box = this.n.inst, dots = $('#dots'), all = this.in; this.look?.disconnect(); dots.replaceChildren(); $(fit === 'flat' ? '#bar' : '#deck').append(box, dots);
    if (PLACES[fit]) {
      box.className = 'places'; box.replaceChildren(...PLACES[fit].map((p) => {
        if (p === 'dials') { all.dials.on = all.nums.on = true; return el('div', { class: 'place dialed' }, all.dials, all.nums); }
        const key = `place.${p[0]}`, was = settings.places?.[key], pick = p.includes(was) ? was : p[0], show = (k) => { for (const q of p) { all[q].on = q === k; all[q].hidden = q !== k; if (this.note[q]) this.note[q].hidden = q !== k; } head.querySelectorAll('button').forEach((b) => b.setAttribute('aria-selected', String(b.dataset.k === k))); };
        const head = el('div', { class: 'ihead', role: p.length > 1 ? 'tablist' : undefined }, ...p.map((k) => (p.length > 1 ? el('button', { role: 'tab', 'data-k': k, onclick: () => { show(k); settings.places = { ...settings.places, [key]: k }; saveSettings(); } }, ...(p.length > 3 && SHORT[k] ? [SHORT[k]] : k === 'order' ? ['Firing', el('i', {}, ' order')] : [TITLES[k]])) : el('b', {}, TITLES[k]))), ...p.map((k) => this.note[k])); show(pick);
        return el('div', { class: 'place' }, head, ...p.map((k) => all[k]));
      })); return;
    }
    box.className = 'pager'; const pages = fit === 'flat' ? PAGES.slice(0, 5) : PAGES; box.replaceChildren(...pages.map((k) => { all[k].hidden = false; all[k].on = false; const n = this.note[k]; if (n) n.hidden = false; return el('div', { class: `page p-${k}`, 'data-k': k }, n && el('div', { class: 'ihead' }, el('b', {}, TITLES[k]), n), all[k]); }));
    dots.append(...pages.map((k, i) => el('button', { role: 'tab', 'aria-label': TITLES[k], onclick: () => box.scrollTo({ left: box.children[i].offsetLeft, behavior: 'smooth' }) })));
    this.look = new IntersectionObserver((es) => { for (const e of es) { const k = e.target.dataset.k; all[k].on = e.isIntersecting; const near = e.intersectionRatio > 0.5; dots.children[pages.indexOf(k)].setAttribute('aria-selected', String(near)); if (near) this.page = k; } }, { root: box, threshold: [0, 0.51] }); for (const p of box.children) this.look.observe(p);
    const at = pages.indexOf(this.page); if (at > 0) box.scrollLeft = box.children[at].offsetLeft;
  }

  // ---- what the buttons say ------------------------------------------------------------------------------------------------
  tell() {
    const a = this.app, e = a.engine, n = diff(e, a.build).n, W = this.words, press = (id, on) => flag($(id), 'aria-pressed', !!on); write(W.garage, n ? `Build \u00b7 ${n}` : 'Build'); press('#b-garage', a.garage.open);
    const v = VIEWS.findIndex(([k]) => k === a.stage.view); if (this.v !== v) { this.v = v; $('#b-view svg').outerHTML = icon[VIEWS[v][0]]; write(W.view, ['Engine', 'Exhaust', 'Apart'][v]); press('#b-view', v); this.views.set(a.stage.view); }
    write(W.mic, MICS[settings.mic][0]); press('#b-mic', settings.mic || settings.tunnel || this.card === 'listen'); write(W.pace, speed(a.pace)); press('#b-pace', a.pace < 1); press('#b-demo', a.demo);
    const own = a.demo || settings.mic === 3; document.body.dataset.lever = e.gears ? a.lever : 'none'; this.lever.set(own ? null : a.lever); write(this.says, own ? 'Drives by itself' : LEVER[a.lever]); write(this.n.unit, settings.units === 'mph' ? 'mph' : 'km/h'); document.body.classList.toggle('lefty', !!settings.lefty); this.esc.set(settings.traction);
  }

  // ---- where you listen from, and how fast time goes. They open where the dials are ---------------------------------------------
  open(what) { this.card = this.card === what ? null : what; const c = $('#card'); c.hidden = !this.card; document.body.classList.toggle('carded', !!this.card); if (this.card) { c.replaceChildren(...(what === 'listen' ? this.listen() : this.slow())); c.dataset.what = what; } this.tell(); if (this.fit === 'flat') this.app.layout(); }
  shut() { if (this.card) this.open(this.card); }
  veil(v) { $('#card').hidden = v; document.body.classList.toggle('carded', !v); }      // for as long as the page is measured without it
  listen() {
    const a = this.app, text = el('p', {}, MICS[settings.mic][1]), places = segs(MICS.map(([t], i) => [i, t]), settings.mic, (i) => { a.setMic(i); text.textContent = MICS[i][1]; }, 'Where you listen from'), vol = volume(a);
    this.refresh = () => { places.set(settings.mic); text.textContent = MICS[settings.mic][1]; vol.sync(); flag(tun, 'aria-checked', !!settings.tunnel); };
    const tun = toggle({ label: 'Tunnel', value: settings.tunnel, on: () => a.setTunnel(!settings.tunnel) }); tun.id = 'b-tunnel'; tun.title = 'Drive through a tunnel (T)'; return [places, text, el('div', { class: 'line' }, el('span', { class: 'ic', html: icon.sound }), vol, tun)];
  }
  slow() {
    const a = this.app, least = PACES.at(-1), title = el('b'), i = el('input', { type: 'range', min: 0, max: 1, step: 0.001, 'aria-label': 'How fast time goes' }), marks = el('div', { class: 'marks' }, ...PACES.map((p) => el('button', { onclick: () => a.setPace(p), style: `left:${Math.log(p) / Math.log(least) * 100}%` }, p === 1 ? 'Real' : speed(p))));
    this.refresh = () => { const u = a.pace >= 1 ? 0 : Math.log(a.pace) / Math.log(least); i.value = u; i.style.setProperty('--v', `${u * 100}%`); title.textContent = a.pace >= 1 ? 'Real time' : a.pace > 0.45 ? 'Half speed' : `${fmt(1 / a.pace)} times slower`; i.setAttribute('aria-valuetext', title.textContent); [...marks.children].forEach((b, k) => b.classList.toggle('on', Math.abs(a.pace - PACES[k]) < 1e-6)); back.hidden = a.pace >= 1; };
    const back = el('button', { class: 'plain', onclick: () => { a.setPace(1); } }, 'Real time'); i.addEventListener('input', () => { let p = Math.pow(least, +i.value); for (const d of PACES) if (Math.abs(Math.log(p / d)) < 0.09) p = d; a.setPace(p); }); this.refresh();
    title.title = 'Nothing is faked: the sound, flames and pressure are the same simulation, stretched.'; return [el('div', { class: 'line' }, title, back), el('div', { class: 'pace' }, i, marks)];
  }

  // ---- every frame ------------------------------------------------------------------------------------------------------------------
  frame(dt, t, s) {
    const a = this.app, e = a.engine, st = a.stage, mph = settings.units === 'mph', f = s ? s[S.flags] : 0, on = a.on, I = this.in; if (!s) return;
    this.gas.draw(dt, Math.max(a.ped.gas, s[S.pedal]), on ? s[S.throttle] * (0.45 + 0.55 * st.heat) : 0); this.brake.draw(dt, Math.max(a.ped.brake, s[S.brake]), s[S.brake] * clamp(s[S.kmh] / 160, 0, 0.75)); this.esc.light(t, on && f & FLAG.traction, st.calm);
    const u = on || s[S.rpm] > 20 ? clamp(st.rpm / (st.top || niceTop(e.redline))) * 100 : 0; if (Math.abs(u - this.shown.ring) > 0.25 || (!u && this.shown.ring)) { this.shown.ring = u; this.n.ring.setAttribute('stroke-dasharray', `${u.toFixed(1)} 100`); }
    if (I.order.on) this.order.draw(e, s, st.turned, st.speed, st.load); if (I.pv.on) this.peak = this.pv.draw(e, s, st.turned, st.speed) || this.peak; if (I.strip.on) this.strip.draw(e, s, st, a.pace); if (I.fft.on) this.hz = this.fft.draw(a.sound, e, s[S.rpm] * a.pace, dt);
    if (t - this.t.slow > 66) {
      this.t.slow = t; const r = st.rpm, n = this.n; write(n.rpm, fmt(r > 2000 ? Math.round(r / 10) * 10 : Math.round(r))); write(n.speed, String(Math.round(s[S.kmh] * (mph ? 0.621371 : 1)))); write(n.gear, s[S.gear] ? String(s[S.gear]) : 'N'); n.rpm.classList.toggle('over', !!(f & FLAG.limiter) || r > a.build.tune.redline * 0.985);
      const way = on ? 'on' : f & FLAG.cranking ? 'crank' : 'ready'; if (n.start.className !== way) { n.start.className = way; n.word.textContent = on ? 'Stop' : 'Start'; n.start.setAttribute('aria-label', on ? 'Stop the engine' : 'Start the engine'); } write(n.red, on ? `${fmt(a.build.tune.redline)} redline` : 'Ignition off'); this.say(s, f, on, e);
      if (a.recording) { const q = Math.floor((t - a.recording) / 1000); write(this.words.record, `${Math.floor(q / 60)}:${String(q % 60).padStart(2, '0')}`); }
    }
    if (t - this.t.num > 160) { this.t.num = t; if (I.nums.on) this.numbers(s, e, mph); if (this.peak) write(this.note.pv, `${this.peak.toFixed(0)} bar at the peak`); const hz = s[S.rpm] * a.pace / 60 * (e.kind === 'two-stroke' ? 1 : e.kind === 'rotary' ? e.cyl.length / 3 : e.cyl.length / 2); write(this.note.fft, hz > 16 ? `${fmt(hz)} Hz, ${noteOf(hz)}` : ''); }
  }
  numbers(s, e, mph) {
    const turbo = e.blown !== 'none', rows = [[`${fmt(Math.max(0, s[S.kw]) * 1.341 * e.scale)} hp`, 'power'], [mph ? `${fmt(s[S.nm] * e.scale * 0.7376)} lb-ft` : `${fmt(s[S.nm] * e.scale)} Nm`, 'torque'], turbo ? [mph ? `${(s[S.boost] * 14.5).toFixed(1)} psi` : `${s[S.boost].toFixed(2)} bar`, 'boost'] : [`${(s[S.map] * 1.013).toFixed(2)} bar`, 'manifold'], [fmt(mph ? s[S.egt] * 1.8 + 32 : s[S.egt]) + (mph ? ' \u00b0F' : ' \u00b0C'), 'exhaust gas'], [`${Math.round(s[S.throttle] * 100)}%`, 'throttle'], [`${fmt(s[S.rpm] / 60 * this.app.pace * (e.kind === 'two-stroke' ? 1 : e.kind === 'rotary' ? e.cyl.length / 3 : e.cyl.length / 2))} Hz`, 'firing']];
    const box = this.n.nums; if (!box.children.length) box.append(...rows.map(() => el('div', {}, el('dd'), el('dt')))); rows.forEach(([v, name], i) => { const d = box.children[i]; write(d.firstChild, v); write(d.lastChild, name); });
  }
  say(s, f, on, e) {
    const a = this.app, st = a.stage, r = s[S.rpm], by = settings.mic === 3, key = this.keys ??= matchMedia('(pointer: fine)').matches; let h = '';
    if (a.sound.ctx.state !== 'running' && performance.now() - a.snapAt > 700) h = `The browser paused the sound. ${key ? 'Click' : 'Tap'} to go on`;
    else if (by) { const d = s[S.distance], c = (s[S.doppler] - 1) * 100; this.road.firstChild.style.transform = `translateX(${clamp((s[S.carX] + 220) / 440) * 100}%)`; h = `${s[S.carX] < 0 ? 'Coming' : 'Going'}: ${settings.units === 'mph' ? `${fmt(d * 3.281)} ft` : `${fmt(d)} m`} away, pitch ${c >= 0 ? '+' : '\u2212'}${Math.abs(c).toFixed(1)}%`; }
    else if (!on) h = f & FLAG.cranking ? 'Turning it over' : r > 20 ? 'Running down' : 'Press Start to turn it over'; else if (e.flap && s[S.brake] > 0.3) { if (!a.demo) this.heldIn = true; h = s[S.bag] < 0.65 ? 'Holding it in' : s[S.bag] < 0.9 ? 'Still holding it in' : `This was a mistake.${a.demo ? '' : ' Let go of the brake'}`; } else if (f & FLAG.launch) h = 'Launch control. Let go of the brake'; else if (Math.abs(s[S.slip]) > 0.3 && s[S.kmh] > 1) h = s[S.slip] > 0 ? 'Wheelspin' : 'Wheels locking'; else if (f & FLAG.traction) h = 'ESC is easing the throttle';
    else if (a.pace < 0.999) h = `${PLACES[this.fit] ? `${a.pace > 0.45 ? 'Half speed' : `${fmt(1 / a.pace)} times slower than real`}. ` : ''}${st.view === 'engine' && st.turn.to > 0.8 ? `${key ? 'Scroll' : 'Pinch'} to zoom in on the ${e.flap ? 'cushion' : 'fire'}` : 'The glow in the pipes is the pressure in them'}`; else if (!a.revved && !a.demo) h = a.lever === 0 || !e.gears ? (key ? 'Hold W, or press the gas pedal, to rev it' : 'Hold the gas. Higher up is harder') : key ? 'Hold W, or press the gas pedal, to drive' : 'Hold the gas to drive. Higher up is harder';
    else if (f & FLAG.cam2 && e.camRpm) h = 'High-lift cam'; else if (e.flap && !this.heldIn && !a.demo) h = 'Now hold the brake for a while'; else if (!a.toldD && a.lever === 0 && e.gears && !a.demo && r < 2500) h = 'Pick D and it drives itself: you only need the pedals'; else if (st.strobe > 1.6 && st.view !== 'exhaust') h = `Drawn ${st.strobe < 10 ? st.strobe.toFixed(1) : Math.round(st.strobe)} times slower so you can follow it`;
    flag(this.n.hint, 'data-road', by); flag(this.n.hint, 'aria-live', by ? 'off' : 'polite');       /* it counts down the distance there, and nobody could get a word in */ write(this.hintText, h);
  }
}

// The volume, wherever it is offered.
export function volume(app) {
  const i = el('input', { type: 'range', min: 0, max: 1.2, step: 0.02, 'aria-label': 'Volume' }); i.sync = () => { i.value = settings.volume; i.style.setProperty('--v', `${settings.volume / 1.2 * 100}%`); i.setAttribute('aria-valuetext', `${Math.round(settings.volume * 100)}%`); }; i.sync();
  i.addEventListener('input', () => { settings.volume = +i.value; i.sync(); saveSettings(); app.applySettings(); }); return i;
}

// The ESC button on top of the gas. While it holds the throttle back its light flickers, as in a car, and a short step in still shows for a moment.
class Esc {
  constructor(b, on) { this.b = b; this.word = el('span'); b.innerHTML = icon.esc; b.append(this.word); b.onclick = on; this.from = this.seen = -1e9; }
  set(on) { this.on = !!on; if (!on) { this.seen = -1e9; this.light(0); } flag(this.b, 'aria-pressed', this.on); write(this.word, on ? 'ESC on' : 'ESC off'); }
  light(t, busy, calm) { if (busy && this.on) { if (t - this.seen > 350) this.from = t; this.seen = t; } const lit = t - this.seen < 350 && (calm || (t - this.from) % 220 < 120); if (lit !== this.lit) { this.lit = lit; this.b.classList.toggle('lit', lit); } }
}

// A drilled metal pedal. Hold it, and slide up to press harder. It leans away as it goes down, and the glow in the holes is the heat you are making.
class Pedal {
  constructor(b, rows, on) {
    this.b = new Board(b.querySelector('canvas')); this.rows = rows; this.v = 0; this.g = 0; this.was = ''; let id = null, box = null; const at = (e) => clamp((box.bottom - e.clientY) / box.height * 1.5 + 0.08, 0.12, 1);
    b.addEventListener('pointerdown', (e) => { if (e.button > 0 || id !== null) return; e.preventDefault(); id = e.pointerId; b.setPointerCapture(id); box = b.getBoundingClientRect(); on(at(e), e.pointerType === 'touch'); }); b.addEventListener('pointermove', (e) => { if (e.pointerId === id) on(at(e)); });
    const up = (e) => { if (e.pointerId === id) { id = null; on(0); } }; b.addEventListener('pointerup', up); b.addEventListener('pointercancel', up); b.addEventListener('contextmenu', (e) => e.preventDefault());
    b.addEventListener('keydown', (e) => { if (e.key === ' ') { e.preventDefault(); if (!e.repeat) on(1); } }); b.addEventListener('keyup', (e) => { if (e.key === ' ') on(0); }); b.addEventListener('blur', () => { if (id === null) on(0); });
  }
  draw(dt, v, glow) {
    this.v = mix(this.v, v, ease(dt, 26)); this.g = mix(this.g, clamp(glow), ease(dt, 14)); const key = `${(this.v * 120 + 0.5) | 0},${(this.g * 60 + 0.5) | 0}`; if (key === this.was && !this.b.fresh) return; const x = this.b.open(); if (!x) return; this.was = key;
    const w = this.b.w, h = this.b.h, p = this.v, g = this.g, far = p * w * 0.07, drop = p * h * 0.05, r = 16; x.beginPath(); x.moveTo(far + r, drop + 1); x.lineTo(w - far - r, drop + 1); x.quadraticCurveTo(w - far - 1, drop + 1, w - far - 1, drop + r); x.lineTo(w - 1, h - r); x.quadraticCurveTo(w - 1, h - 1, w - r, h - 1); x.lineTo(r, h - 1); x.quadraticCurveTo(1, h - 1, 1, h - r); x.lineTo(far + 1, drop + r); x.quadraticCurveTo(far + 1, drop + 1, far + r, drop + 1); x.closePath();
    const c = (a, b) => Math.round(mix(a, b, p)); x.fillStyle = `rgb(${c(34, 25)},${c(43, 32)},${c(47, 35)})`; x.fill(); x.strokeStyle = p > 0.02 ? '#4a5a60' : '#364348'; x.lineWidth = 1.5; x.stroke();
    const cols = w > 90 ? 4 : 3, rows = Math.min(this.rows, Math.max(3, Math.floor(h / 30))), top = drop + h * 0.12, bottom = h - 54, big = 5.2 * clamp(w / 118, 0.85, 1.1); x.lineWidth = 1; for (let row = 0; row < rows; row++) { const t = row / (rows - 1), y = top + (bottom - top) * t, inset = far * (1 - y / h); for (let q = 0; q < cols; q++) { const X = inset + w * 0.07 + (w * 0.86 - 2 * inset) * (q + 0.5 + (row % 2 ? 0.2 : -0.2)) / cols, R = big * (1 - p * 0.12 * (1 - t)); x.beginPath(); x.arc(X, y, R, 0, 7); x.fillStyle = '#0f1315'; x.fill(); if (g > 0.02) { x.globalAlpha = Math.min(1, g * 1.4); x.fillStyle = heatCss(0.25 + g * 0.7, 1); x.beginPath(); x.arc(X, y, R * 0.86, 0, 7); x.fill(); x.globalAlpha = 1; } x.strokeStyle = 'rgba(74,90,96,.7)'; x.beginPath(); x.arc(X, y, R, 0, 7); x.stroke(); } }
  }
}
