// Manifold: ties the sound, the picture and the controls together.
import { Sound, S, FLAG, bench } from './audio.js';
import { Stage } from './stage.js';
import { Deck, MICS, PACES } from './deck.js';
import { Garage, groupsFor, presetsFor, sameParts } from './garage.js';
import { Quiz } from './quiz.js';
import { layoutName, pick } from './picker.js';
import { openSettings } from './settings.js';
import { Tour } from './tour.js';
import { settings, saveSettings, loadBuild, saveBuild, stockBuild, ownBuild, diff, last, toured, link, fromLink } from './state.js';
import { $, el, flag, place, saveFile, sheet, toast, write } from './ui.js';
import { Rhythm } from './rhythm.js';
import { trace } from './debug.js';

const app = {
  shell: window.__SHELL__ || '', version: 'dev', settings, sound: new Sound(), rhythm: new Rhythm(), started: false, on: false, ped: { gas: 0, brake: 0 }, keys: new Set(), pace: 1, demo: false, lever: settings.automatic ? 1 : 0, snapAt: 0, sections: '',
  async boot() {
    const [list, wasm, ver] = await Promise.all([fetch('engines.json').then((r) => { if (!r.ok) throw new Error('The list of engines did not load'); return r.json(); }), fetch('engine.wasm').then((r) => { if (!r.ok) throw new Error('The simulation did not load'); return r.arrayBuffer(); }), fetch('version.json').then((r) => r.json()).catch(() => ({ version: 'dev' })), document.fonts?.load('600 20px "Barlow Condensed"').catch(() => 0)]);       // without its letters it still runs
    this.engines = list; this.wasm = wasm; this.version = ver.version; this.bench = await bench(wasm).catch(() => null); this.core = this.bench?.core;
    const shared = fromLink(location.hash, list); this.engine = shared?.engine || list.find((e) => e.id === last.get()) || list.find((e) => e.id === 'vw-cc') || list[0]; this.build = shared?.build || loadBuild(this.engine);
    this.sheet = $('#sheet'); this.stage = new Stage($('#scene')); this.garage = new Garage(this); this.quiz = new Quiz(this); this.deck = new Deck(this); this.tour = new Tour(this);
    document.body.classList.remove('loading'); this.wire(); this.layout(); this.show(); this.applySettings(); this.sound.onSnap = (s) => this.heard(s); this.sound.onInside = (m) => { this.whose = m[29]; this.tour.hear(m); }; this.sound.onDead = () => this.died(); this.t = performance.now(); requestAnimationFrame((t) => this.frame(t));
    const go = $('#go'); go.disabled = false; go.classList.remove('crank'); $('#go b').textContent = 'Start'; $('#w-err').textContent = ''; go.onclick = () => this.begin(); if (shared) $('#w-text').textContent = `Someone sent you a ${this.engine.name}. Hear what they did to it.`; go.focus({ preventScroll: true }); $('#w-tour').hidden = !this.tour.able; $('#w-tour').onclick = () => this.tour.open(); if (!toured.get() && !location.hash) this.tour.open();
    if (this.stage.r.none) $('#w-err').textContent = 'This browser cannot draw the engine, because WebGL 2 is off or missing. You can still hear and drive it.';
    this.offline(); trace('app', 'ready', `${list.length} engines, version ${this.version}`);
  },
  // The first tap or key: browsers keep a page silent until then.
  async begin(quiet) {
    if (this.started || this.starting) return this.starting; const go = $('#go'), word = $('#go b'); go.disabled = true; go.classList.add('crank'); word.textContent = 'Turning'; let done; this.starting = new Promise((ok) => { done = ok; });
    try { await this.sound.start(this.wasm.slice(0)); } catch (e) { trace('error', 'sound did not start', String(e.message)); $('#w-err').textContent = 'The sound could not start. Check the connection and the speakers, then try again or use another browser.'; go.disabled = false; go.classList.remove('crank'); word.textContent = 'Retry'; this.starting = null; const { onSnap, onInside, onDead, ctx } = this.sound; ctx?.close().catch(() => {}); this.sound = Object.assign(new Sound(), { onSnap, onInside, onDead }); done(); return; }
    this.started = true; document.body.classList.add('live'); $('#welcome').remove(); this.sound.sent = {}; this.applySettings(); if (!quiet) this.play('cold'); this.awake(); this.layout(); done(); if (location.hash === '#quiz' && !quiet) this.tab('quiz');
  },
  // The simulation ran into an error and is gone. Nobody has seen it happen by itself, so there is no clever way back, but nobody should sit there wondering.
  died() { sheet('The sound stopped', el('div', {}, el('p', { class: 'says' }, 'The simulation ran into an error. Your builds and settings are kept.'), el('button', { class: 'main', onclick: () => location.reload() }, 'Start again')), 'narrow note'); },
  get index() { return this.engines.indexOf(this.engine); },
  get changes() { return diff(this.engine, this.build).n; },

  // ---- which engine, which build ----------------------------------------------------
  choose(id) { const e = this.engines.find((x) => x.id === id); if (!e) return; this.engine = e; this.build = loadBuild(e); last.set(id); if (location.hash) history.replaceState(null, '', location.pathname + location.search); this.show(); this.play('cold'); if (this.garage.open) this.garage.show(); trace('engine', 'chosen', id); },
  play(start) { if (!this.started) return; this.revved = false; this.deck.order.clear(); if (this.lever === 2) this.lever = 0; this.sound.select(this.index, this.engine, this.build, start); this.sound.set('automatic', this.lever === 1 && !this.quiz.on); this.sound.set('driver', this.driver()); this.deck.tell(); },
  driver() { const q = this.quiz.on; return settings.mic === 3 && !q ? 2 : this.demo || (q && this.quiz.phase === 'ask' && !this.qrev) ? 1 : q || !this.lever ? 0 : 3; },       // 1 the demo, 2 past the roadside, 0 you in neutral, 3 you in the gear it is in
  step(d) { const n = this.engines.length; this.choose(this.engines[(this.index + d + n) % n].id); },
  show() {
    const e = this.engine, seen = new Set(), order = e.cyl.map((c) => c.num).filter((n) => !seen.has(n) && seen.add(n)); this.title(); $('#blurb').textContent = e.note; this.deck.n.about.replaceChildren(el('b', {}, e.name), ` ${e.note}`); const fires = order.length > 1 ? order.join('-') : '', chart = this.deck.in.order; write(this.deck.note.order, fires); flag(this.deck.n.inst, 'data-long', order.length > 5); chart.title = (fires && `Firing order ${fires}. `) + (this.chartSays ??= chart.title);
    this.stage.words = place($('#blurb')); document.title = `${e.short} - Manifold`; const s = this.bench?.(this.index, e, this.build); this.sections = s ? this.pipeKey(s) : ''; this.stage.load3d(e, s ? this.pipes(s) : [], this.build.parts, s?.[S.cross]); this.tuned(); this.presets(); this.deck.strip.set(this.stage.sections, groupsFor(e, this.build.parts)); this.deck.tell();
  },
  title() { const e = this.engine, long = this.free >= 1540; write($('#car'), long ? e.name : e.short); $('#name').title = `${e.name}. Choose another engine (C)`; write($('#code'), [e.code, layoutName(e), long && e.years].filter(Boolean).join(' \u00b7 ')); },
  // The pipes in a snapshot, and a word that is different when they are.
  pipes(s) { const out = []; for (let k = 0, o = S.section; k < s[S.sections]; k++, o += 4) out.push({ len: s[o], dia: s[o + 1], part: s[o + 2], valved: s[o + 3] }); return out; },
  pipeKey(s) { let key = `${s[S.cross]} ${Object.values((this.stock || this.build).parts)}`; for (let k = 0, o = S.section; k < s[S.sections]; k++, o += 4) key += `|${s[o].toFixed(3)},${s[o + 1].toFixed(3)},${s[o + 2]}`; return key; },
  presets() { const p = this.build.parts; this.deck.presets(...presetsFor(this.engine).map((q) => el('button', { class: 'chip', 'aria-pressed': String(sameParts(q.parts, p)), onclick: () => { Object.assign(this.build.parts, q.parts); this.built('parts'); if (this.garage.open) this.garage.draw(); } }, q.name))); },
  tuned(b = this.build) { const st = this.stage; st.redline = b.tune.redline; st.boost = b.tune.boost; st.vents = !!st.spec?.vents || b.tune.bov !== st.spec?.tune.bov; st.want = null; },
  built(what) { const b = this.build; saveBuild(this.engine, b); if (what !== 'tune') { this.sound.parts(b.parts); this.presets(); } if (what !== 'parts') this.sound.tune(b.tune); this.tuned(); this.deck.tell(); trace('build', what, JSON.stringify(b.parts)); },
  compare(on) { if (!!on === !!this.stock) return; this.stock = on ? stockBuild(this.engine) : null; const b = this.stock || this.build; this.sound.parts(b.parts); this.sound.tune(b.tune); this.tuned(b); },
  async share() { const u = location.href.split('#')[0] + link(this.engine, this.build), url = this.shell ? `https://github.com/au12/Manifold ${link(this.engine, this.build)}` : u; try { if (navigator.share && matchMedia('(pointer: coarse)').matches) await navigator.share({ title: 'Manifold', url }); else { await navigator.clipboard.writeText(url); toast('Link copied'); } } catch (e) { if (e.name !== 'AbortError') { history.replaceState(null, '', link(this.engine, this.build)); toast('Copy the link from the address bar'); } } },

  // ---- what the simulation says ---------------------------------------------------------
  heard(s) {
    if (this.tour.on) { this.snap = s; this.snapAt = performance.now(); this.on = !!(s[S.flags] & FLAG.running); return; }
    this.snap = s; this.snapAt = performance.now(); const st = this.stage, T = this.deck.order, kinds = T.take(s), n = kinds[0] + kinds[1] + kinds[2]; this.on = !!(s[S.flags] & FLAG.running); if (s[S.throttle] > 0.5) this.revved = true;
    if (n) { st.fuel += ((kinds[0] + kinds[1] * 0.3) / n - st.fuel) * 0.4; st.late += (kinds[1] / n - st.late) * 0.5; } else if (s[S.rpm] < 30) st.fuel *= 0.9;
    if (kinds[3] || (kinds[1] > 1 && Math.random() < 0.35)) { const t = this.build.tune; st.pop(kinds[3] ? T.bank : Math.random() < 0.5 ? 0 : 1, (0.5 + Math.random()) * t.popLoud * (kinds[3] ? 1 : 0.5) * (this.build.parts.cat === 0 && this.engine.exhaust.cats ? 0.45 : 1)); if (settings.haptics && kinds[3] && this.touch) navigator.vibrate?.(9); }
    const key = this.pipeKey(s); if (key !== this.sections && !st.secret) { const first = !this.sections, sec = this.pipes(s), p = { ...(this.stock || this.build).parts }, g = groupsFor(this.engine, p); this.sections = key; st.fit(sec, p, s[S.cross], first); this.deck.strip.set(sec, g); this.garage.strip?.set(sec, g); }
    if (s[S.flags] & FLAG.tooFast) toast('Too fast for that gear: it would over-rev the engine');
  },

  // ---- controls ----------------------------------------------------------------------------
  wire() {
    const on = (id, f) => { $(id).onclick = f; }; on('#prev', () => this.step(-1)); on('#next', () => this.step(1)); on('#name', () => pick(this)); on('#b-settings', () => openSettings(this)); on('#tab-quiz', () => this.tab('quiz'));
    on('#start', () => this.ignition()); on('#up', () => this.shift(1)); on('#down', () => this.shift(-1)); on('#b-garage', () => (this.garage.open ? this.garage.hide() : this.garage.show())); on('#b-view', () => { const v = ['engine', 'exhaust', 'apart']; this.view(v[(v.indexOf(this.stage.view) + 1) % 3]); });
    on('#b-mic', () => this.deck.open('listen')); on('#b-pace', () => { if (this.pace < 1) { this.setPace(1); if (this.deck.card === 'slow') this.deck.shut(); } else { this.setPace(this.slowly()); if (this.deck.card !== 'slow') this.deck.open('slow'); } }); on('#b-demo', () => this.setDemo(!this.demo)); on('#b-record', () => this.record());
    const letGo = () => { this.keys.clear(); this.ped.gas = this.ped.brake = this.tour.gas = 0; if (this.quiz.on) this.quiz.key({ code: 'KeyW' }, false); };
    addEventListener('keydown', (e) => this.key(e)); addEventListener('keyup', (e) => { if (e.key === 'Meta') letGo(); this.keys.delete(e.code); if (this.tour.on) this.tour.key(e, false); if (this.quiz.on) this.quiz.key(e, false); }); addEventListener('blur', letGo); this.fingers();       // a Mac does not say when a letter is let go while Command is down
    // A button pressed with the mouse or a finger gives the keys back, or the space bar would press it again instead of working the clutch. One reached with Tab keeps them.
    addEventListener('click', (e) => { if (e.detail && !$('dialog[open]')) document.activeElement?.blur(); }, true); addEventListener('pointerup', (e) => { if (e.target.type === 'range') setTimeout(() => e.target.blur()); });
    addEventListener('resize', () => this.layout()); addEventListener('hashchange', () => { const s = fromLink(location.hash, this.engines); if (s) { this.tour.close(); if (this.quiz.on) this.tab('drive'); this.engine = s.engine; this.build = s.build; this.show(); this.play('cold'); if (this.garage.open) this.garage.draw(); } });
    document.addEventListener('visibilitychange', () => { if (document.hidden) { this.sound.set('throttle', 0); if (this.sound.ctx) this.sound.ctx.suspend(); } else { this.sound.resume(); this.awake(); this.t = performance.now(); } });
    for (const n of ['pointerdown', 'keydown']) addEventListener(n, () => { if (this.started) this.sound.resume(); }, { passive: true }); addEventListener('beforeinstallprompt', (e) => { e.preventDefault(); this.install = e; }); $('#sheet').addEventListener('click', (e) => { if (e.target === e.currentTarget) e.currentTarget.close(); });
  },
  // Browsers make a click only for a finger that is alone on the screen. With a thumb on the gas, the button under another finger is pressed here, if it is still there when the finger is lifted.
  fingers() {
    const down = new Map(); let mine = null;
    addEventListener('pointerdown', (e) => { mine = null; if (e.pointerType !== 'touch') return; if (e.isPrimary) down.clear(); down.set(e.pointerId, { b: e.target.closest('button') }); if (down.size > 1) for (const f of down.values()) f.many = true; }, true);
    addEventListener('pointercancel', (e) => down.delete(e.pointerId), true);
    addEventListener('pointerup', (e) => { const f = down.get(e.pointerId); down.delete(e.pointerId); if (f?.many && f.b?.contains(document.elementFromPoint(e.clientX, e.clientY))) { mine = f.b; f.b.click(); } }, true);
    addEventListener('click', (e) => { if (e.isTrusted && e.detail && mine?.contains(e.target)) { mine = null; e.preventDefault(); e.stopImmediatePropagation(); } }, true);       // should a browser make one after all, it doesn't count twice
  },
  key(e) {
    if (e.ctrlKey || e.metaKey || e.altKey || $('dialog[open]')) return; const t = e.target, c = e.code; if (t.matches?.('input, select, textarea') && !(t.type === 'range' && !c.startsWith('Arrow'))) return; if (t.matches?.('button, a, summary') && (c === 'Enter' || c === 'Space')) return;
    if (this.tour.on) { this.tour.key(e, true); return; } if (this.quiz.on) { this.quiz.key(e, true); return; } if (['ArrowUp', 'ArrowDown', 'Space'].includes(c)) e.preventDefault(); if (e.repeat) return;
    const act = { KeyC: () => { e.preventDefault(); pick(this); }, BracketLeft: () => this.step(-1), BracketRight: () => this.step(1), Digit1: () => this.view('engine'), Digit2: () => this.view('exhaust'), Digit3: () => this.view('apart'), Enter: () => this.ignition() }, drive = { KeyE: () => this.shift(1), KeyQ: () => this.shift(-1), ArrowRight: () => this.shift(1), ArrowLeft: () => this.shift(-1), KeyN: () => this.setLever(0), KeyG: () => this.setLever(this.lever === 1 ? 2 : 1), KeyX: () => $('#b-garage').click(), KeyP: () => this.setPace(this.pace === 0.1 ? 0.02 : this.pace < 1 ? 1 : this.slowly()), KeyM: () => this.setMic((settings.mic + 1) % 4, true), KeyT: () => this.setTunnel(!settings.tunnel, true), KeyA: () => this.setDemo(!this.demo), KeyF: () => this.setEsc(!settings.traction), KeyR: () => this.record(), Escape: () => (this.deck.card ? this.deck.shut() : this.garage.hide()) };
    if (act[c]) act[c](); else if (this.started) { this.keys.add(c); if (['KeyW', 'ArrowUp', 'KeyS', 'ArrowDown', 'Space'].includes(c)) this.takeOver(); drive[c]?.(); }
  },
  pad() {
    const p = navigator.getGamepads ? [...navigator.getGamepads()].find(Boolean) : null; if (!p) return null; const b = (i) => p.buttons[i]?.value || 0, hit = (i) => { const d = b(i) > 0.5, was = this.padWas?.[i]; (this.padWas ||= {})[i] = d; return d && !was; };
    // In the quiz the trigger revs the engine and nothing else answers. What is held there is not pressed anew when it closes.
    if (this.quiz.on) { for (const i of [0, 1, 3, 4, 5]) hit(i); const v = ['ask', 'told'].includes(this.quiz.phase) && b(7) > 0.05 ? b(7) : 0; if (v !== (this.padRev || 0)) { this.padRev = v; this.quizRev(v); this.quiz.rev?.show(v); } return null; }
    if (hit(5)) this.shift(1); if (hit(4)) this.shift(-1); if (hit(0)) this.ignition(); if (hit(1)) this.setEsc(!settings.traction); if (hit(3)) $('#b-pace').click(); const o = { gas: b(7), brake: b(6), clutch: b(2) }; if (o.gas > 0.05 || o.brake > 0.05) this.takeOver(); return o;
  },
  press(name, v, touch) { this.ped[name] = v; if (touch !== undefined) this.touch = touch; if (v > 0) this.takeOver(); },
  takeOver(hand) { if (this.demo) this.setDemo(false, hand); if (settings.mic === 3 && !this.quiz.on) { this.setMic(0); toast('You have the pedals. Listening from outside again'); } },
  setDemo(v, hand) { const was = this.demo; this.demo = v; if (v && settings.mic === 3) this.setMic(0); this.sound.set('driver', this.driver()); if (was && !v && !hand && this.lever === 2 && !this.snap?.[S.gear]) this.sound.send({ shift: 1 }); if (v && !this.on) this.sound.send({ start: true }); this.deck.tell(); },
  ignition() { if (!this.started) return this.begin(); this.sound.resume(); if (this.on && this.demo) this.setDemo(false); this.sound.send({ ignition: true }); },
  // N revs freely, D shifts by itself, M leaves it to you.
  setLever(v) { if (!this.engine.gears) return; this.lever = v; this.takeOver(true); settings.automatic = v === 1; saveSettings(); this.sound.set('automatic', v === 1); if (!v) this.sound.send({ neutral: true }); else if (v === 2 && !this.snap?.[S.gear]) this.sound.send({ shift: 1 }); this.toldD ||= v === 1; this.deck.tell(); },
  shift(d) { if (this.lever !== 2) { this.lever = 2; this.sound.set('automatic', false); this.deck.tell(); } this.takeOver(true); this.sound.send({ shift: d }); this.revved = true; },
  view(v) { this.stage.look(v); this.deck.tell(); },
  setEsc(v) { if (!this.engine.gears) return; settings.traction = v; saveSettings(); this.applySettings(); toast(v ? 'ESC on: the tires keep their grip' : 'ESC off: flat out, the tires can spin'); },
  setMic(v, say) { const was = settings.mic; settings.mic = v; saveSettings(); this.applySettings(); if (v === 3 && was !== 3) { this.demo = false; toast('Standing by the road. The car drives past by itself'); } else if (say) toast(`Listening: ${MICS[v][0].toLowerCase()}`); this.deck.refresh?.(); this.deck.tell(); },
  setTunnel(v, say) { settings.tunnel = v; saveSettings(); this.applySettings(); if (say) toast(v ? 'In a tunnel' : 'Out of the tunnel'); this.deck.refresh?.(); this.deck.tell(); },
  // The first step of slow motion: a tenth, and a fiftieth at high revs, where a tenth would still be a blur.
  slowly() { return this.snap?.[S.rpm] > 2500 ? 0.02 : 0.1; },
  setPace(p) { this.pace = p; this.applySettings(); this.deck.refresh?.(); this.deck.tell(); },
  async record() {
    if (!this.started) return; const b = $('#b-record'); if (!this.recording) { this.recording = performance.now(); this.sound.record(); flag(b, 'aria-pressed', true); return; }
    this.recording = 0; flag(b, 'aria-pressed', false); write(this.deck.words.record, 'Record'); const w = await this.sound.stopRecording(), name = `manifold-${this.engine.id}-${new Date().toISOString().slice(0, 19).replaceAll(':', '')}.wav`;
    const save = async () => { if (await saveFile(w, name)) toast('Recording saved'); else toast('Recording not saved', ['Save it', save]); }; await save();
  },
  applySettings() {
    const s = settings, d = this.sound, q = this.quiz.on; d.set('volume', q && this.quiz.phase !== 'ask' && this.quiz.phase !== 'told' ? 0 : s.volume); d.set('mic', q ? 0 : s.mic); d.set('tunnel', s.tunnel && !q); d.set('traction', s.traction); d.set('automatic', this.lever === 1 && !q); d.set('pace', q ? 1 : this.pace); d.set('driver', this.driver());
    this.stage.calm = !s.shake || matchMedia('(prefers-reduced-motion: reduce)').matches; this.stage.lamp = s.slowed; this.stage.fixed = s.detail === 'high' ? 1 : s.detail === 'low' ? 0.5 : 0; this.deck.tell();
  },
  async awake() { if (!settings.awake || document.hidden || this.lock) return; try { this.lock = await navigator.wakeLock?.request('screen'); this.lock?.addEventListener('release', () => { this.lock = null; }); } catch { /* battery saver */ } },

  // The Mac's menu. It doesn't reach through the quiz, the walk or an open window, except to end a recording and to leave the quiz.
  menu(what) {
    if (!this.t || (!(what === 'record' && this.recording) && (this.tour.on || $('dialog[open]') || (this.quiz.on && what !== 'quiz')))) return;
    ({ start: () => this.ignition(), next: () => this.step(1), previous: () => this.step(-1), engines: () => pick(this), build: () => { if (this.started) $('#b-garage').click(); }, quiz: () => this.tab(this.quiz.on ? 'drive' : 'quiz'), record: () => this.record(), settings: () => openSettings(this) })[what]?.();
  },

  // ---- where everything stands. The page is measured here and nowhere else -----------------------------------------------
  layout() {
    if (!this.deck) return; const W = innerWidth, H = innerHeight, B = document.body, css = getComputedStyle(B), inset = (k) => parseFloat(css.getPropertyValue(k)) || 0, left = inset('--l'), wide = W - left - inset('--r');        // a phone on its side has its camera at one end
    const flat = H < 520 && W > H, open = this.garage.open, side = flat || (W >= 760 && W > H), panel = open && side ? (flat ? 360 : 420) : 0, free = this.free = wide - panel, fit = flat ? 'flat' : free < 850 ? 'tall' : free < 1180 ? 'mid' : free < 1700 ? 'wide' : 'vast', bare = open && (!side || flat || free < 640);
    this.small = W <= 640 || H <= 520; B.style.setProperty('--panel', `${panel}px`); B.style.setProperty('--free', `${free}px`); B.classList.toggle('side', side); B.classList.toggle('small', this.small); B.classList.toggle('short', H < 720); B.classList.toggle('tiny', fit === 'tall' && H - inset('--t') - inset('--b') < 680); B.classList.toggle('tight', flat && wide < 836); B.classList.toggle('tighter', flat && wide < 662); B.classList.toggle('bare', bare); this.deck.arrange(fit); this.title(); this.garage.toggleFoot();
    // Slow motion never moves the engine: you may have zoomed in on something. While its card is open the engine keeps the place it has without it.
    const slow = this.deck.card === 'slow', now = [W, H, left, free, fit, bare, this.started, this.quiz.on].join(); if (!slow || this.kept?.now !== now) { if (slow) this.deck.veil(true); this.kept = { now, at: this.room(W, H, left, free, fit, bare) }; if (slow) this.deck.veil(false); }
    this.stage.words = place($('#blurb')); this.stage.size(W, H, devicePixelRatio || 1, this.area ? this.area() : this.kept.at); this.tour.size();
  },
  // The part of the window nothing stands on: the engine goes there.
  room(W, H, x, free, fit, bare) {
    const B = document.body.classList;
    const box = (s) => place($(s)), top = box('#bar')?.bottom || 0; if (this.quiz.on) return this.quiz.room(W, H); if (bare && B.contains('side')) return { x, y: top, w: free, h: H - top - 10 };
    if (fit === 'flat' && !this.started) return { x, y: top, w: free * 0.56, h: H - top - 10 };
    // Listen opens above the tools and leaves the engine little room below the dials, so it comes up to where they were.
    if (fit === 'flat' && this.deck.card) { const c = box('#card'), mid = (c.left + c.right) / 2, w = 2 * Math.min(mid - Math.max(box('#next')?.right || 0, box('#name')?.right || 0), box('#more').left - mid) - 16; return { x: mid - w / 2, y: 4, w, h: c.top - 10 }; }
    if (fit === 'flat') { const a = box(settings.lefty ? '#right' : '#left'), z = box(settings.lefty ? '#left' : '#right'); return { x: a.right + 6, y: top, w: z.left - a.right - 12, h: box('#tools').top - top - 26 }; }
    const low = box(!this.started ? '#welcome' : bare ? '#drawer' : '#deck'), y = top + 4; return { x, y, w: free, h: Math.max(120, (low?.top ?? H) - y - 6) };
  },

  // ---- quiz ------------------------------------------------------------------------------------------
  async tab(k) {
    if ((k === 'quiz') === this.quiz.on) return; if (k !== 'quiz') return this.quiz.close(); if (!this.started) await this.begin(true); if (!this.started) return;
    this.garage.hide(); this.deck.shut(); this.setDemo(false); this.pace = 1; this.quiz.open(); this.applySettings(); this.layout();
  },
  mystery(e) { this.qrev = false; this.engineWas ||= this.engine; this.deck.order.clear(); this.sound.sent.driver = -1; this.sound.select(this.engines.indexOf(e), e, ownBuild(e), 'warm'); this.applySettings(); this.sound.set('driver', 0); this.sound.set('driver', 1); },
  quizRev(v) { this.qrev = this.qrev || v > 0; this.sound.set('driver', this.driver()); this.sound.set('throttle', v); },
  tell(e) { this.engine = e; this.build = ownBuild(e); this.show(); this.view('engine'); this.layout(); },
  quizOver() { this.engine = this.engineWas || this.engine; this.engineWas = null; this.build = loadBuild(this.engine); this.qrev = false; this.show(); this.applySettings(); this.play('warm'); this.layout(); },

  // ---- every frame ---------------------------------------------------------------------------------------
  frame(t) {
    requestAnimationFrame((q) => this.frame(q)); if (t <= this.t) return; this.t = t; const s = this.snap, K = this.keys, g = this.tour.on ? null : this.pad(), d = this.sound;
    if (this.started && !this.quiz.on && !this.tour.on) { const gas = Math.max(this.ped.gas, K.has('KeyW') || K.has('ArrowUp') ? 1 : 0, g?.gas || 0), brake = Math.max(this.ped.brake, K.has('KeyS') || K.has('ArrowDown') ? 1 : 0, g?.brake || 0); d.set('throttle', gas); d.set('brake', brake); d.set('clutch', Math.max(K.has('Space') ? 1 : 0, g?.clutch || 0)); }
    const dt = Math.min(0.1, this.rhythm.beat(t / 1000, this.tour.on || this.stage.lively > 0)); if (!dt) return; if (this.tour.on) { this.tour.frame(dt); return; }
    if (!(this.sheet.open && this.small)) { if (this.rhythm.heavy) this.stage.lighter(); this.stage.frame(dt, s, this.quiz.on ? 1 : this.pace, (performance.now() - this.snapAt) / 1000); flag($('#blurb'), 'data-off', !!this.stage.crowded || this.stage.turn.to < 0.8); }      // on a small screen a dialog covers all of it
    if (this.quiz.on) this.quiz.frame(dt, s); else if (this.started) { this.deck.frame(dt, t, s); this.garage.frame(dt, s); }
  },

  // ---- offline -------------------------------------------------------------------------------------------------
  async offline() {
    if (this.shell || !('serviceWorker' in navigator) || !window.isSecureContext) return; const sw = navigator.serviceWorker, say = (w) => { this.update = w; toast('A new version is ready', ['Restart', () => this.reload()]); }; let kept = !!sw.controller;
    // Another version has taken over: here, or because another tab was restarted. What is still to be loaded comes from it, so this page has to follow. The very first time it only means that the app is now kept on the device.
    sw.addEventListener('controllerchange', () => { if (!kept) kept = true; else if (this.leaving || !this.started) location.reload(); else say(sw.controller); });
    try { const r = await sw.register('sw.js'); r.addEventListener('updatefound', () => { const w = r.installing; w?.addEventListener('statechange', () => { if (w.state === 'installed' && sw.controller) say(w); }); }); if (r.waiting && kept) this.update = r.waiting; navigator.storage?.persist?.(); } catch (e) { trace('error', 'offline copy', String(e.message)); }
  },
  reload() { this.leaving = true; if (this.update?.state === 'installed') this.update.postMessage('now'); else location.reload(); },
};
window.manifold = app;
app.boot().catch((e) => { trace('error', 'start', String(e.stack || e)); document.body.classList.add('loading'); window.failed?.(); $('#go').focus({ preventScroll: true }); });       // see boot.js
