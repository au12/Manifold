// Guess the engine: you hear one, you pick from six.
import { $, el, icon, place, revBar, toast, write } from './ui.js';
import { Fingerprint } from './panels.js';
import { layoutName } from './picker.js';
import { quizBest, daily, ownBuild, power } from './state.js';
import { S } from './audio.js';

const rng = (s) => () => { s |= 0; s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
const shuffle = (a, r) => { a = [...a]; for (let i = a.length - 1; i > 0; i--) { const j = Math.floor(r() * (i + 1)); [a[i], a[j]] = [a[j], a[i]]; } return a; };
export const today = (d = new Date()) => `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, '0')}-${String(d.getDate()).padStart(2, '0')}`;
const seedOf = (s) => { let h = 2166136261; for (const c of s) h = Math.imul(h ^ c.charCodeAt(0), 16777619); return h; };

// How alike two engines sound, roughly: same layout, same breathing, same kind of revs.
export function alike(a, b) { let s = 0; if (layoutName(a) === layoutName(b)) s += 4; else if (a.cyl.length === b.cyl.length && a.kind === b.kind) s += 2; if (a.family === b.family) s += 2; if (a.blown === b.blown) s += 1; if (a.diesel === b.diesel) s += 1; s -= Math.abs(Math.log(a.redline / b.redline)) * 2; return s; }
export function makeRound(engines, count, hard, r) {
  const list = shuffle(engines, r).slice(0, count);
  return list.map((answer) => {
    const others = engines.filter((e) => e !== answer).map((e) => [alike(answer, e) + r() * 2.5, e]).sort((a, b) => b[0] - a[0]).map((q) => q[1]);
    let wrong;
    if (hard) wrong = others.slice(0, 5); else { wrong = [others[Math.floor(r() * 4)]]; const seen = new Set([layoutName(answer), layoutName(wrong[0])]); for (const e of shuffle(others.slice(6), r)) { if (wrong.length === 5) break; if (seen.has(layoutName(e)) && seen.size < 6) continue; seen.add(layoutName(e)); wrong.push(e); } for (const e of others) { if (wrong.length === 5) break; if (!wrong.includes(e)) wrong.push(e); } }
    return { answer, options: shuffle([answer, ...wrong], r) };
  });
}
const MODES = { daily: ['today', 'Today\'s five', 'The same five for everyone, new every day'], easy: ['note', 'Easy ten', 'Engines that sound nothing alike'], hard: ['wave', 'Hard ten', 'Close relatives, every time'], endless: ['endless', 'Endless', 'Hard, until you miss one'] };
const said = (marks) => ({ role: 'img', 'aria-label': [['y', 'right'], ['h', 'with a hint'], ['n', 'wrong']].map(([m, word]) => [marks.filter((q) => q === m).length, word]).filter(([n]) => n).map((q) => q.join(' ')).join(', ') || 'None answered yet' });
const facts = (e) => [e.liters && `${e.liters.toFixed(1)} L`, layoutName(e), e.hp && `${power(e).toLocaleString('en-US')} hp`, e.years].filter(Boolean).join(' \u00b7 ');

export class Quiz {
  constructor(app) { this.app = app; this.box = $('#quiz'); this.on = false; this.phase = 'menu'; }
  open() { this.on = true; this.from = document.activeElement; document.body.classList.add('quiz'); this.box.hidden = false; this.app.stage.secret = true; this.menu(); }
  close() { this.on = false; this.phase = 'menu'; document.body.classList.remove('quiz'); this.box.hidden = true; const st = this.app.stage; st.secret = false; st.revealTo = 1; this.app.quizOver(); if (this.from !== document.body) this.from.focus({ preventScroll: true }); }
  // Where the engine stands once it is no secret any more: above the card that names it.
  room(W, H) { const c = place($('.told', this.box)), top = place($('.qtop', this.box))?.bottom || 60; if (c && H < 520 && W > H) return { x: 0, y: top, w: c.left - 8, h: H - top - 10 }; return c && c.top > top + 90 ? { x: 0, y: top, w: W, h: c.top - top - 8 } : { x: 0, y: top, w: W, h: Math.max(140, H * 0.4) }; }
  // Whoever works it by key is taken to what is new, and a screen reader says it.
  put(phase, ...kids) { const key = document.activeElement !== document.body; this.phase = phase; this.box.className = phase; this.box.replaceChildren(...kids); this.app.stage.revealTo = phase === 'told' ? 1 : 0; this.app.stage.secret = phase !== 'told'; this.app.applySettings(); if (key) ($('.ask, .big', this.box) || $('h2', this.box)).focus({ preventScroll: true }); }
  top(title, back, ...end) { return el('div', { class: 'qtop' }, el('button', { class: 'tile', 'aria-label': this.phase === 'menu' ? 'Back to the engine' : 'Leave this round', title: 'Back (Esc)', html: this.phase === 'menu' ? icon.close : icon.left, onclick: back }), el('h2', { tabIndex: -1 }, title), ...end); }

  menu() {
    this.phase = 'menu'; const d = daily.get(), done = d && d.day === today();
    this.put('menu', this.top('Guess the engine', () => this.app.tab('drive')), el('div', { class: 'card' }, el('p', {}, 'You hear an engine and see the shape of its sound. Rev it, listen to how evenly it fires, and pick one of six. Headphones help.'),
      ...Object.entries(MODES).map(([k, [ic, name, text]]) => { const best = quizBest.get(k); return el('button', { class: 'mode', onclick: () => (k === 'daily' && done ? this.result(d, true) : this.begin(k)) }, el('span', { class: 'ic', html: icon[ic] }), el('span', {}, el('b', {}, name), el('small', {}, k === 'daily' && done ? `Played today: ${d.right} of 5, ${d.score} points. A new set tomorrow` : text)), best > 0 && el('em', {}, `Best ${best}`)); })));
  }
  begin(mode) {
    this.mode = mode; const r = mode === 'daily' ? rng(seedOf(`firing-order ${today()}`)) : Math.random; this.round = mode === 'daily' ? makeRound(this.app.engines, 5, false, r) : makeRound(this.app.engines, mode === 'endless' ? this.app.engines.length : 10, mode !== 'easy', r);
    this.i = -1; this.score = 0; this.marks = []; this.next();
  }
  next() {
    this.i++; if (this.i >= this.round.length || (this.mode === 'endless' && this.marks.at(-1) === 'n')) return this.result({ day: today(), right: this.marks.filter((m) => m !== 'n').length, score: this.score, marks: this.marks, of: this.marks.length });
    const q = this.q = this.round[this.i]; this.hinted = 0; this.phase = 'ask'; this.t0 = performance.now(); this.print = new Fingerprint(el('canvas', { id: 'finger' }));
    this.buttons = q.options.map((e, k) => el('button', { onclick: () => this.answer(e) }, el('kbd', {}, String(k + 1)), el('b', {}, e.name)));
    this.rev = revBar('Hold to rev', (v) => this.app.quizRev(v), 'W'); this.hintText = el('p', { class: 'ask', tabIndex: -1 }, 'Which engine is this?');
    this.put('ask', this.head(), el('div', { class: 'print' }, this.print.b.c), el('div', { class: 'card' }, this.hintText, el('div', { class: 'opts' }, ...this.buttons), el('div', { class: 'qtools' }, this.rev, el('button', { class: 'plain', title: 'From cold, once more', onclick: () => this.app.mystery(q.answer) }, 'Play it again'), this.hintB = el('button', { class: 'plain', title: 'For half the points', onclick: () => this.hint() }, 'Hint'))));
    this.app.mystery(q.answer); this.app.layout();
  }
  head() { const n = this.round.length, dots = this.mode === 'endless' ? null : el('div', { class: 'dots', ...said(this.marks) }, ...this.round.map((_, i) => el('i', { class: this.marks[i] || (i === this.i ? 'at' : '') }))); return this.top(this.mode === 'endless' ? `In a row: ${this.marks.length}` : `${this.i + 1} of ${n}`, () => this.menu(), dots, el('span', { class: 'score' }, el('b', {}, this.score.toLocaleString('en-US')), el('span', {}, ' points'))); }
  hint() { const e = this.q.answer; this.hinted = 1; this.hintB.disabled = true; write(this.hintText, `${layoutName(e)}, ${e.blown === 'none' ? 'no turbo' : e.blown === 'turbo' ? 'turbocharged' : 'supercharged'}${e.diesel ? ', diesel' : ''}, revs to ${ownBuild(e).tune.redline.toLocaleString('en-US')}. Half the points now.`); }
  answer(e) {
    if (this.phase !== 'ask') return; const a = this.q.answer, ok = e === a, secs = (performance.now() - this.t0) / 1000, pts = ok ? Math.round((100 + Math.max(0, 50 - secs * 2)) / (this.hinted ? 2 : 1)) : 0; this.score += pts; this.marks.push(ok ? (this.hinted ? 'h' : 'y') : 'n');
    const over = this.i === this.round.length - 1 || (this.mode === 'endless' && !ok), go = el('button', { class: 'main', onclick: () => this.next() }, over ? 'See the result' : 'Next engine'), i = this.i; this.rev = revBar('Hold to rev', (v) => this.app.quizRev(v), 'W');
    this.put('told', this.head(i), el('div', { class: 'card told' }, el('p', { class: ok ? 'yes' : 'no' }, ok ? `${pts > 130 ? 'Right, and quick' : 'Right'}. ${pts} points${this.hinted ? ', halved for the hint' : ''}` : `Not this time. You said ${e.short}`), el('h2', {}, a.name), el('small', {}, facts(a)), el('p', { class: 'fact' }, a.note), el('div', { class: 'qtools' }, this.rev, el('button', { class: 'plain', onclick: () => { this.close(); this.app.choose(a.id); } }, 'Drive this one'), go)));
    this.app.tell(a); go.focus({ preventScroll: true });
  }
  result(d, seen) {
    const of = d.of || d.marks.length, mode = seen ? 'daily' : this.mode; let record = false; if (!seen) { if (mode === 'daily') daily.set(d); else record = quizBest.set(mode, d.score); }
    const say = d.right === of ? 'Every single one.' : d.right / of >= 0.7 ? 'You have good ears.' : d.right / of >= 0.4 ? 'Not bad at all.' : 'They get easier the more you listen.', name = { daily: `Manifold, ${d.day}`, easy: 'Manifold, easy ten', hard: 'Manifold, hard ten', endless: 'Manifold, endless' }[mode];
    const text = `${name}: ${d.right} of ${of}, ${d.score} points\n${d.marks.map((m) => ({ y: '🟩', h: '🟨', n: '🟥' }[m])).join('')}`, copy = async () => { try { await navigator.clipboard.writeText(text); toast('Result copied'); } catch { toast('This browser does not allow copying here'); } }; this.phase = 'end';
    this.put('end', this.top(MODES[mode][1], () => this.menu()), el('div', { class: 'card' }, el('h2', { class: 'big', tabIndex: -1 }, `${d.right} of ${of}`), el('p', { class: record ? 'yes' : 'pts' }, `${d.score.toLocaleString('en-US')} points${record ? ', your best yet' : ''}`), el('p', {}, say), el('div', { class: 'marks', ...said(d.marks) }, ...d.marks.map((m) => el('i', { class: m }))), el('div', { class: 'stack' }, el('button', { class: 'main', onclick: copy }, 'Copy result'), el('button', { class: 'plain', onclick: () => (mode === 'daily' ? this.menu() : this.begin(mode)) }, mode === 'daily' ? 'Play another round' : 'Play again'), el('button', { class: 'plain', onclick: () => this.app.tab('drive') }, 'Back to the engine'))));
  }
  frame(dt, s) { if (!s) return; if (this.phase === 'ask') this.print.draw(this.app.sound, this.q.answer, s[S.rpm], dt); }
  // Every key of the page comes here while the quiz is open.
  key(e, down) {
    if (e.code === 'KeyW' || e.code === 'ArrowUp') { e.preventDefault?.(); if (!e.repeat && (this.phase === 'ask' || this.phase === 'told')) { this.app.quizRev(down ? 1 : 0); this.rev.show(down ? 1 : 0); } return; }
    if (!down || e.repeat) return; if (this.phase === 'ask' && /^[1-6]$/.test(e.key)) this.buttons[e.key - 1].click(); else if (e.key === 'Escape') { if (this.phase === 'menu') this.app.tab('drive'); else this.menu(); } else if (e.key === 'Enter' && this.phase === 'told') $('.main', this.box).click();
  }
}
