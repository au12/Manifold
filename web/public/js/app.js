// Firing Order: ties the sound, the picture and the controls together.
import { Sound, S, FLAG } from './audio.js';
import { Stage } from './stage.js';
import { Trace, Spectrum, Strip, drawPV, noteOf } from './panels.js';
import { Garage, groupsFor, presetsFor, sameParts } from './garage.js';
import { Quiz } from './quiz.js';
import { pick } from './picker.js';
import { openSettings } from './settings.js';
import { settings, saveSettings, loadBuild, saveBuild, stockBuild, last, link, fromLink } from './state.js';
import { $, el, icon, toast, digits, fmt, saveFile } from './ui.js';
import { clamp } from './math.js';
import { trace } from './debug.js';

const MICS = ['Outside', 'Engine bay', 'Cabin', 'Roadside'], PACES = [1, 0.1, 0.02], PACENAME = ['Slow motion', 'Slow motion: 10x', 'Slow motion: 50x'];
const app = {
  shell: window.__SHELL__ || '', version: 'dev', settings, sound: new Sound(), started: false, ped: { gas: 0, brake: 0, clutch: 0 }, keys: new Set(), pace: 1, demo: false, snapAt: 0, sections: '',
  async boot() {
    const [list, wasm, ver] = await Promise.all([fetch('engines.json').then((r) => r.json()), fetch('engine.wasm').then((r) => { if (!r.ok) throw new Error('The simulation did not load'); return r.arrayBuffer(); }), fetch('version.json').then((r) => r.json()).catch(() => ({ version: 'dev' })), document.fonts?.load('600 20px "Barlow Condensed"')]);
    this.engines = list; this.wasm = wasm; this.version = ver.version;
    const shared = fromLink(location.hash, list); this.engine = shared?.engine || list.find((e) => e.id === last.get()) || list[0]; this.build = shared?.build || loadBuild(this.engine);
    this.stage = new Stage($('#scene'), $('#floor')); this.trace = new Trace($('#c-trace')); this.fft = new Spectrum($('#c-fft')); this.garage = new Garage(this); this.quiz = new Quiz(this); this.strip = new Strip($('#c-strip'), $('#parts'), (k) => this.garage.show(k));
    this.wire(); this.applySettings(); this.show(); this.layout(); this.sound.onSnap = (s) => this.heard(s);
    this.t = performance.now(); requestAnimationFrame((t) => this.frame(t));
    const go = $('#go'); go.disabled = false; go.textContent = 'Start the engine'; go.onclick = () => this.begin(); if (shared) $('#w-text').textContent = `Someone sent you a ${this.engine.name}. Hear what they did to it.`; go.focus({ preventScroll: true });
    if (this.stage.r.none) $('#w-err').textContent = 'This browser cannot draw the engine, because WebGL 2 is off or missing. You can still hear and drive it.';
    this.offline(); trace('app', 'ready', `${list.length} engines, version ${this.version}`);
  },
  async begin() {
    if (this.starting) return; this.starting = true; const go = $('#go'); go.disabled = true; go.textContent = 'Turning it over';
    try { await this.sound.start(this.wasm.slice(0)); } catch (e) { trace('error', 'sound did not start', String(e.message)); $('#w-err').textContent = `The sound could not start: ${e.message}. Try another browser, or update this one.`; go.disabled = false; go.textContent = 'Try again'; this.starting = false; this.sound = Object.assign(new Sound(), { onSnap: this.sound.onSnap }); return; }
    this.started = true; $('#app').hidden = false; $('#welcome').classList.add('gone'); setTimeout(() => $('#welcome').remove(), 700); this.sound.sent = {}; this.applySettings(); this.sound.select(this.index, this.engine, this.build, 'cold'); this.awake(); this.layout(); if (location.hash === '#quiz') this.tab('quiz');
  },
  get index() { return this.engines.indexOf(this.engine); },

  // ---- which engine, which build ----------------------------------------------------
  choose(id) { const e = this.engines.find((x) => x.id === id); if (!e) return; this.engine = e; this.build = loadBuild(e); last.set(id); if (location.hash) history.replaceState(null, '', location.pathname + location.search); this.show(); this.play('cold'); if (this.garage.open) this.garage.draw(); trace('engine', 'chosen', id); },
  play(start) { if (!this.started) return; this.gone = true; this.trace.ev = []; this.trace.n = undefined; this.sound.select(this.index, this.engine, this.build, start); this.sound.set('driver', this.demoMode()); this.revved = false; },
  demoMode() { return settings.mic === 3 && !this.quiz.on ? 2 : this.demo || (this.quiz.on && this.quiz.phase === 'ask' && !this.qrev) ? 1 : 0; },
  step(d) { const n = this.engines.length; this.choose(this.engines[(this.index + d + n) % n].id); },
  show() {
    const e = this.engine; $('#car').textContent = e.name; $('#code').textContent = `${e.code}, ${e.years}`; $('#blurb').textContent = e.note; const seen = new Set(), ord = e.cyl.map((c) => c.num).filter((n) => !seen.has(n) && seen.add(n)); $('#order').textContent = ord.length > 1 ? ord.join('-') : '';
    document.title = `${e.short} - Firing Order`; this.stage.load3d(e, this.guess(), this.build.parts); this.sections = ''; this.presets(); this.strip.set(this.stage.sections, groupsFor(e, this.build.parts)); this.stage.redline = this.build.tune.redline; $('#hint').textContent = '';
  },
  guess() { return (this.engine.exhaust.fixed ? [[0.4, 0.06, 1], [0.3, 0.06, 6]] : [[0.25, 0.063, 1], [0.13, 0.113, 3], [0.6, 0.063, 0], [1.5, 0.063, 0], [0.2, 0.15, 5], [0.5, 0.06, 0], [0.11, 0.075, 6]]).map(([len, dia, part]) => ({ len, dia, part, valved: 0 })); },
  presets() { const p = this.build.parts; $('#presets').replaceChildren(...presetsFor(this.engine).map((q) => el('button', { class: 'chip', 'aria-pressed': String(sameParts(q.parts, p)), onclick: () => { Object.assign(p, q.parts); this.built('parts'); if (this.garage.open) this.garage.draw(); } }, q.name))); },
  built(what) { const b = this.build; saveBuild(this.engine, b); if (what !== 'tune') { this.sound.parts(b.parts); this.presets(); } if (what !== 'parts') this.sound.tune(b.tune); this.stage.redline = b.tune.redline; trace('build', what, JSON.stringify(b.parts)); },
  compare(on) { const b = on ? stockBuild(this.engine) : this.build; this.sound.parts(b.parts); this.sound.tune(b.tune); this.stage.redline = b.tune.redline; },
  async share() { const u = location.href.split('#')[0] + link(this.engine, this.build), url = this.shell ? `https://github.com/au12/firing-order ${link(this.engine, this.build)}` : u; try { if (navigator.share && matchMedia('(pointer: coarse)').matches) await navigator.share({ title: 'Firing Order', url }); else { await navigator.clipboard.writeText(url); toast('Link copied'); } } catch (e) { if (e.name !== 'AbortError') { history.replaceState(null, '', link(this.engine, this.build)); toast('Copy the link from the address bar'); } } },

  // ---- what the simulation says ---------------------------------------------------------
  heard(s) {
    this.snap = s; this.snapAt = performance.now(); const kinds = this.trace.take(s, this.pace), n = kinds[0] + kinds[1] + kinds[2], st = this.stage;
    if (n) { st.fuel += ((kinds[0] + kinds[1] * 0.3) / n - st.fuel) * 0.4; st.late += (kinds[1] / n - st.late) * 0.5; } else if (s[S.rpm] < 30) st.fuel *= 0.9;
    if (kinds[3] || (kinds[1] > 1 && Math.random() < 0.35)) { const t = this.build.tune; st.model?.pop(Math.random() < 0.5 ? 0 : 1, (0.5 + Math.random()) * t.popLoud * (kinds[3] ? 1 : 0.5) * (this.build.parts.cat === 0 && this.engine.exhaust.cats ? 0.45 : 1)); if (settings.haptics && kinds[3] && this.touch) navigator.vibrate?.(9); }
    const m = s[S.sections]; let key = `${s[S.cross]}`; for (let k = 0; k < m; k++) key += `|${s[S.section + k * 4].toFixed(3)},${s[S.section + k * 4 + 1].toFixed(3)},${s[S.section + k * 4 + 2]}`;
    if (key !== this.sections) { const first = !this.sections, sec = []; for (let k = 0; k < m; k++) { const o = S.section + k * 4; sec.push({ len: s[o], dia: s[o + 1], part: s[o + 2], valved: s[o + 3] }); } this.sections = key; const p = { ...this.build.parts }; st.fit(sec, p, s[S.cross], first); this.strip.set(sec, groupsFor(this.engine, p)); }
    if (s[S.flags] & FLAG.tooFast) toast('Too fast for that gear: it would over-rev the engine');
  },

  // ---- controls ----------------------------------------------------------------------------
  wire() {
    $('#prev').innerHTML = icon.left; $('#next').innerHTML = icon.right; $('#b-settings').innerHTML = icon.gear; $('#prev').onclick = () => this.step(-1); $('#next').onclick = () => this.step(1); $('#name').onclick = $('#all').onclick = () => pick(this); $('#b-settings').onclick = () => openSettings(this); $('#b-garage').onclick = () => (this.garage.open ? this.garage.hide() : this.garage.show());
    $('#home').onclick = (e) => { e.preventDefault(); this.tab('drive'); this.stage.look('engine'); }; $('#tab-drive').onclick = () => this.tab('drive'); $('#tab-quiz').onclick = () => this.tab('quiz');
    for (const b of document.querySelectorAll('[data-view]')) b.onclick = () => this.view(b.dataset.view);
    $('#start').onclick = () => this.ignition(); $('#up').onclick = () => this.shift(1); $('#down').onclick = () => this.shift(-1); $('#b-demo').onclick = () => this.setDemo(!this.demo); $('#b-auto').onclick = () => { settings.automatic = !settings.automatic; saveSettings(); this.applySettings(); toast(settings.automatic ? 'Automatic: just use the pedals' : 'Manual: shift with + and \u2212'); };
    $('#b-mic').onclick = () => { settings.mic = (settings.mic + 1) % 4; saveSettings(); this.applySettings(); if (settings.mic === 3) toast('Standing by the road. The car drives past by itself'); }; $('#b-tunnel').onclick = () => { settings.tunnel = !settings.tunnel; saveSettings(); this.applySettings(); }; $('#b-pace').onclick = () => { this.pace = PACES[(PACES.indexOf(this.pace) + 1) % PACES.length]; this.applySettings(); if (this.pace < 1) toast('The simulation itself is slower: watch the pressure waves run down the pipes'); }; $('#b-record').onclick = () => this.record();
    const pedal = (id, name) => { const b = $(id), at = (e) => { const r = b.getBoundingClientRect(); return clamp((r.bottom - e.clientY) / r.height * 1.75 + 0.1, 0.12, 1); }; let held = null; b.addEventListener('pointerdown', (e) => { e.preventDefault(); held = e.pointerId; b.setPointerCapture(held); this.touch = e.pointerType === 'touch'; this.ped[name] = at(e); this.takeOver(); }); b.addEventListener('pointermove', (e) => { if (e.pointerId === held) this.ped[name] = at(e); }); const up = (e) => { if (e.pointerId === held) { held = null; this.ped[name] = 0; } }; b.addEventListener('pointerup', up); b.addEventListener('pointercancel', up); b.addEventListener('contextmenu', (e) => e.preventDefault()); b.addEventListener('keydown', (e) => { if (e.key === ' ') { e.preventDefault(); this.ped[name] = 1; this.takeOver(); } }); b.addEventListener('keyup', () => { this.ped[name] = 0; }); };
    pedal('#gas', 'gas'); pedal('#brake', 'brake');
    addEventListener('keydown', (e) => this.key(e)); addEventListener('keyup', (e) => { this.keys.delete(e.code); if (this.quiz.on && (e.code === 'KeyW' || e.code === 'ArrowUp')) this.quiz.rev?.(false); }); addEventListener('blur', () => { this.keys.clear(); this.ped = { gas: 0, brake: 0, clutch: 0 }; });
    addEventListener('resize', () => this.layout()); addEventListener('hashchange', () => { const s = fromLink(location.hash, this.engines); if (s) { this.engine = s.engine; this.build = s.build; this.show(); this.play('cold'); } });
    document.addEventListener('visibilitychange', () => { if (document.hidden) { this.sound.set('throttle', 0); if (this.sound.ctx) this.sound.ctx.suspend(); } else { this.sound.resume(); this.awake(); this.t = performance.now(); } });
    for (const n of ['pointerdown', 'keydown']) addEventListener(n, () => { if (this.started) this.sound.resume(); }, { passive: true }); addEventListener('beforeinstallprompt', (e) => { e.preventDefault(); this.install = e; }); $('#sheet').addEventListener('click', (e) => { if (e.target === e.currentTarget) e.currentTarget.close(); });
  },
  key(e) {
    if (e.ctrlKey || e.metaKey || e.altKey || !this.started || $('dialog[open]')) return; const t = e.target, inForm = t.matches?.('input, select, textarea'); if (inForm && !(t.type === 'range' && !e.code.startsWith('Arrow'))) return;
    const c = e.code, onButton = t.matches?.('button, a, summary') && (c === 'Enter' || c === 'Space'); if (onButton) return;
    if (this.quiz.on) { if (this.quiz.key(e.key)) return; if ((c === 'KeyW' || c === 'ArrowUp') && !e.repeat && this.quiz.phase === 'ask') this.quiz.rev?.(true); if (c === 'Escape') this.tab('drive'); return; }
    if (['ArrowUp', 'ArrowDown', 'Space'].includes(c)) e.preventDefault(); if (e.repeat) return; this.keys.add(c); if (['KeyW', 'ArrowUp', 'KeyS', 'ArrowDown', 'Space'].includes(c)) this.takeOver();
    const act = { KeyE: () => this.shift(1), KeyQ: () => this.shift(-1), ArrowRight: () => this.shift(1), ArrowLeft: () => this.shift(-1), KeyN: () => this.sound.send({ neutral: true }), Enter: () => this.ignition(), BracketLeft: () => this.step(-1), BracketRight: () => this.step(1), KeyC: () => { e.preventDefault(); pick(this); }, KeyX: () => $('#b-garage').click(), Digit1: () => this.view('engine'), Digit2: () => this.view('exhaust'), Digit3: () => this.view('apart'), KeyP: () => $('#b-pace').click(), KeyM: () => $('#b-mic').click(), KeyT: () => $('#b-tunnel').click(), KeyA: () => $('#b-demo').click(), KeyG: () => $('#b-auto').click(), KeyR: () => this.record(), Escape: () => this.garage.hide() }[c]; act?.();
  },
  pad() {
    const p = [...(navigator.getGamepads?.() || [])].find(Boolean); if (!p) return null; const b = (i) => p.buttons[i]?.value || 0, hit = (i) => { const d = b(i) > 0.5, was = this.padWas?.[i]; (this.padWas ||= {})[i] = d; return d && !was; };
    if (hit(5)) this.shift(1); if (hit(4)) this.shift(-1); if (hit(0)) this.ignition(); if (hit(3)) $('#b-pace').click(); const o = { gas: b(7), brake: b(6), clutch: b(2) }; if (o.gas > 0.05 || o.brake > 0.05) this.takeOver(); return o;
  },
  takeOver() { if (this.demo) this.setDemo(false); if (settings.mic === 3 && !this.quiz.on) { settings.mic = 0; saveSettings(); this.applySettings(); toast('You have the pedals. Microphone back outside'); } },
  setDemo(v) { this.demo = v; $('#b-demo').setAttribute('aria-pressed', String(v)); this.sound.set('driver', this.demoMode()); if (v && !this.on) this.sound.send({ ignition: true }); },
  ignition() { this.sound.resume(); this.sound.send({ ignition: true }); if (this.on && this.demo) this.setDemo(false); },
  shift(d) { if (this.demo) this.setDemo(false); this.sound.send({ shift: d }); this.revved = true; },
  view(v) { this.stage.look(v); for (const b of document.querySelectorAll('[data-view]')) b.setAttribute('aria-pressed', String(b.dataset.view === v)); },
  async record() { const b = $('#b-record'); if (!this.recording) { this.recording = performance.now(); this.sound.record(); b.setAttribute('aria-pressed', 'true'); } else { this.recording = 0; b.setAttribute('aria-pressed', 'false'); b.textContent = 'Record'; const w = await this.sound.stopRecording(); await saveFile(w, `firing-order-${this.engine.id}-${new Date().toISOString().slice(0, 19).replaceAll(':', '')}.wav`); toast('Recording saved'); } },
  applySettings() {
    const s = settings, d = this.sound; d.set('volume', s.volume); d.set('mic', this.quiz?.on ? 0 : s.mic); d.set('tunnel', s.tunnel && !this.quiz?.on); d.set('traction', s.traction); d.set('automatic', s.automatic); d.set('pace', this.quiz?.on ? 1 : this.pace); if (this.quiz) d.set('driver', this.demoMode());
    $('#b-mic').textContent = `Mic: ${MICS[s.mic]}`; $('#b-tunnel').setAttribute('aria-pressed', String(!!s.tunnel)); $('#b-auto').setAttribute('aria-pressed', String(!!s.automatic)); const p = $('#b-pace'); p.textContent = PACENAME[PACES.indexOf(this.pace)]; p.setAttribute('aria-pressed', String(this.pace < 1)); $('#speed i').textContent = s.units === 'mph' ? 'mph' : 'km/h';
    this.stage.calm = !s.shake || matchMedia('(prefers-reduced-motion: reduce)').matches; this.stage.fixed = s.detail === 'high' ? 1 : s.detail === 'low' ? 0.55 : 0; if (this.stage.fixed) this.stage.quality = this.stage.fixed;
  },
  async awake() { if (!settings.awake || document.hidden || this.lock) return; try { this.lock = await navigator.wakeLock?.request('screen'); this.lock?.addEventListener('release', () => { this.lock = null; }); } catch { /* battery saver */ } },
  layout() {
    const small = matchMedia('(max-width: 820px) and (orientation: portrait), (max-width: 560px), (max-height: 500px) and (orientation: landscape)').matches, home = small ? $('.tools') : $('.switches');
    for (const id of ['#b-auto', '#b-demo']) { const b = $(id); if (b.parentNode !== home) { b.classList.toggle('tool', small); home.prepend(b); } }
    this.stage.area = this.area(); this.stage.resize(); this.strip.w = 0; },
  area() {
    const W = innerWidth, H = innerHeight, r = (s) => { const n = $(s); if (!n || !n.offsetParent && getComputedStyle(n).position !== 'fixed') return null; const q = n.getBoundingClientRect(); return q.width ? q : null; }; if (!this.started) return { x: 0, y: 0, w: W, h: H * 0.72 }; if (this.quiz.on) return { x: 0, y: 40, w: W, h: H * 0.62 };
    const c = r('#cluster'), phone = matchMedia('(max-width: 820px) and (orientation: portrait), (max-width: 560px)').matches, side = matchMedia('(max-height: 500px) and (orientation: landscape)').matches, L = r('#left'), D = this.garage.open ? $('#drawer').getBoundingClientRect() : null;
    if (phone) { const top = (L?.bottom || 90) + (D ? 10 : 74), bottom = D ? D.top : (c?.top || H * 0.6); return { x: 0, y: top, w: W, h: Math.max(120, bottom - top) }; } if (side) return { x: W * 0.16, y: 36, w: W * 0.60, h: H * 0.72 };
    const x = (L?.right || 0) + 10, right = D ? D.left : (r('#right')?.left || W) - 10; return { x, y: 104, w: right - x, h: (c?.top || H - 260) - 104 - 14 };
  },

  // ---- quiz ------------------------------------------------------------------------------------------
  tab(k) { if ((k === 'quiz') === this.quiz.on) return; this.garage.hide(); $('#tab-drive').setAttribute('aria-selected', String(k !== 'quiz')); $('#tab-quiz').setAttribute('aria-selected', String(k === 'quiz')); this.setDemo(false); if (k === 'quiz') { this.pace = 1; this.quiz.open(); this.applySettings(); } else this.quiz.close(); this.layout(); },
  hush() { this.sound.set('volume', 0); },
  mystery(e) { this.qrev = false; this.engineWas ||= this.engine; this.sound.set('volume', settings.volume); const b = stockBuild(e); this.trace.n = undefined; this.sound.sent.driver = -1; this.sound.select(this.engines.indexOf(e), e, b, 'warm'); this.sound.set('driver', 0); this.sound.set('driver', 1); },
  quizRev(v) { this.qrev = this.qrev || v; this.sound.set('driver', 0); this.sound.set('throttle', v ? 1 : 0); this.qthr = v ? 1 : 0; },
  tell(e) { this.engine = e; this.build = stockBuild(e); this.qthr = 0; this.show(); this.sections = ''; this.view('engine'); this.layout(); },
  quizOver() { this.engine = this.engineWas || this.engine; this.engineWas = null; this.build = loadBuild(this.engine); this.qthr = 0; this.qrev = false; this.applySettings(); this.sound.set('volume', settings.volume); this.show(); this.play('warm'); $('#tab-drive').setAttribute('aria-selected', 'true'); $('#tab-quiz').setAttribute('aria-selected', 'false'); this.layout(); },

  // ---- every frame ---------------------------------------------------------------------------------------
  frame(t) {
    requestAnimationFrame((q) => this.frame(q)); const dt = Math.min(0.1, (t - this.t) / 1000); this.t = t; if (dt <= 0) return; const s = this.snap, K = this.keys, g = this.pad(), ask = this.quiz.on && this.quiz.phase === 'ask';
    if (this.started && !this.quiz.on) { this.sound.set('throttle', Math.max(this.ped.gas, K.has('KeyW') || K.has('ArrowUp') ? 1 : 0, g?.gas || 0)); this.sound.set('brake', Math.max(this.ped.brake, K.has('KeyS') || K.has('ArrowDown') ? 1 : 0, g?.brake || 0)); this.sound.set('clutch', Math.max(K.has('Space') ? 1 : 0, g?.clutch || 0)); }
    if (!ask && this.stage.revealTo + this.stage.reveal > 0.02 || this.stage.secret === false) this.stage.frame(dt, s, this.pace, (performance.now() - this.snapAt) / 1000); else { this.stage.reveal = 0; this.stage.f.clearRect(0, 0, 9999, 9999); this.stage.r.gl.clear(16384); }
    if (this.quiz.on) { this.quiz.frame(s); return; } if (s && this.started) this.instruments(s, t);
  },
  instruments(s, t) {
    const e = this.engine, f = s[S.flags], on = this.on = !!(f & FLAG.running), rpm = s[S.rpm], mph = settings.units === 'mph', st = $('#start'), v = s[S.kmh] * (mph ? 0.621371 : 1); if (s[S.throttle] > 0.5) this.revved = true;
    if (t - (this.slowT || 0) > 70) { this.slowT = t; digits($('#rpm b'), fmt(rpm > 3000 ? Math.round(rpm / 10) * 10 : Math.round(rpm))); digits($('#speed b'), String(Math.round(v))); $('#gear b').textContent = e.propeller ? 'P' : s[S.gear] ? String(s[S.gear]) : 'N'; st.className = on ? 'on' : rpm > 20 && !this.gone ? 'crank' : 'ready'; if (on) this.gone = false; $('#start b').textContent = on ? 'Stop' : 'Start'; this.say(s, f, on, e); if (this.recording) $('#b-record').textContent = `Stop, ${((t - this.recording) / 1000).toFixed(0)} s`; }
    if (t - (this.numT || 0) > 160) { this.numT = t; this.numbers(s, e); }
    $('#gas .fill').style.transform = `scaleY(${s[S.pedal]})`; $('#brake .fill').style.transform = `scaleY(${s[S.brake]})`; this.trace.draw(e, s); this.strip.draw(e, s, this.stage.heat, this.stage.load, this.stage.deg, this.pace);
    this.odd = !this.odd; if (this.odd) { const pk = drawPV($('#c-pv'), e, s); if (pk) $('#peak').textContent = `peak ${pk.toFixed(0)} bar`; } else { const hz = this.fft.draw(this.sound, e, rpm * this.pace); $('#notehz').textContent = hz > 16 ? `fires at ${fmt(hz)} Hz, ${noteOf(hz)}` : ''; }
  },
  numbers(s, e) {
    const mph = settings.units === 'mph', rows = [['Power', fmt(Math.max(0, s[S.kw]) * 1.341 * e.scale), 'hp'], ['Torque', fmt(s[S.nm] * e.scale * (mph ? 0.7376 : 1)), mph ? 'lb-ft' : 'Nm'], e.blown === 'none' ? ['Manifold', (s[S.map] * 1.013).toFixed(2), 'bar'] : ['Boost', mph ? (s[S.boost] * 14.5).toFixed(1) : s[S.boost].toFixed(2), mph ? 'psi' : 'bar'], ['Exhaust gas', fmt(mph ? s[S.egt] * 1.8 + 32 : s[S.egt]), mph ? '\u00b0F' : '\u00b0C']];
    const box = $('#nums'); if (box.children.length !== rows.length) box.replaceChildren(...rows.map(() => el('div', {}, el('dt'), el('dd')))); rows.forEach(([a, b, c], i) => { const d = box.children[i]; if (d.dataset.a !== a) { d.dataset.a = a; d.firstChild.textContent = a; } if (d.dataset.b !== b + c) { d.dataset.b = b + c; d.lastChild.replaceChildren(b, el('small', {}, c)); } });
  },
  say(s, f, on, e) {
    let h = ''; const key = matchMedia('(pointer: fine)').matches, r = s[S.rpm];
    if (settings.mic === 3) { const d = s[S.distance], x = s[S.carX]; h = `<i class="road"><i style="left:${((x + 220) / 440 * 100).toFixed(1)}%"></i></i>${x < 0 ? 'Coming' : 'Going'}: ${settings.units === 'mph' ? `${fmt(d * 3.281)} ft` : `${fmt(d)} m`} away, pitch ${s[S.doppler] >= 1 ? '+' : '\u2212'}${Math.abs((s[S.doppler] - 1) * 100).toFixed(1)}%`; }
    else if (!on && r < 20) h = 'Press <b>Start</b> to turn it over'; else if (f & FLAG.launch) h = '<b>Launch control.</b> Let go of the brake'; else if (Math.abs(s[S.slip]) > 0.3 && s[S.kmh] > 1) h = s[S.slip] > 0 ? 'Wheelspin' : 'Wheels locking'; else if (f & FLAG.traction) h = 'Traction control'; else if (this.pace < 1) h = `${Math.round(1 / this.pace)} times slower than real. The glow in the pipes is the simulation's own pressure`;
    else if (on && !this.revved && !this.demo) h = key ? 'Hold <b>W</b> to rev it, <b>E</b> to shift up and drive' : 'Hold <b>Throttle</b>. Higher up is harder'; else if (f & FLAG.cam2 && e.camRpm) h = 'High-lift cam'; else if (this.stage.strobe > 1.6 && this.stage.view !== 'exhaust') h = `Drawn ${this.stage.strobe < 10 ? this.stage.strobe.toFixed(1) : Math.round(this.stage.strobe)} times slower so you can follow it`;
    if (this.hintNow !== h) { this.hintNow = h; $('#hint').innerHTML = h; }
  },
  // ---- offline -------------------------------------------------------------------------------------------------
  async offline() { if (this.shell || !('serviceWorker' in navigator) || !window.isSecureContext) return; try { const had = !!navigator.serviceWorker.controller, r = await navigator.serviceWorker.register('sw.js'); r.addEventListener('updatefound', () => { const w = r.installing; w?.addEventListener('statechange', () => { if (w.state === 'installed' && had) { this.update = w; toast('A new version is ready. Restart from Settings'); } }); }); if (r.waiting && had) this.update = r.waiting; navigator.storage?.persist?.(); } catch (e) { trace('error', 'offline copy', String(e.message)); } },
  reload() { navigator.serviceWorker.addEventListener('controllerchange', () => location.reload()); this.update?.postMessage('now'); },
};
window.firingOrder = app;
app.boot().catch((e) => { trace('error', 'start', String(e.stack || e)); $('#go').textContent = 'Could not load'; $('#w-err').textContent = `${e.message}. Check the connection and reload.`; });
