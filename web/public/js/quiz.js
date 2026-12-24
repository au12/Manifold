// Guess the engine: you hear one, you pick from six.
import { el, $, toast } from './ui.js';
import { Fingerprint } from './panels.js';
import { layoutName } from './picker.js';
import { quizBest, daily, stockBuild } from './state.js';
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

export class Quiz {
  constructor(app) { this.app = app; this.box = $('#quiz'); this.on = false; this.phase = 'menu'; }
  open() { this.on = true; document.body.classList.add('quiz'); this.box.hidden = false; this.app.stage.revealTo = 0; this.app.stage.secret = true; this.menu(); }
  close() { this.on = false; document.body.classList.remove('quiz'); this.box.hidden = true; this.app.stage.secret = false; this.app.stage.revealTo = 1; this.app.stage.area = null; this.app.quizOver(); }
  menu() {
    this.phase = 'menu'; this.app.hush(); this.app.stage.revealTo = 0; this.box.classList.remove('reveal'); const d = daily.get(), done = d && d.day === today(), best = (k) => (quizBest.get(k) ? ` Your best: ${quizBest.get(k)}.` : '');
    const m = (name, text, on) => el('button', { onclick: on }, el('b', {}, name), el('span', {}, text));
    this.box.replaceChildren(el('div', { class: 'card' }, el('h2', {}, 'Guess the engine'), el('p', {}, 'You hear it, you can rev it, you cannot see it. Six names, one is right.'), el('div', { class: 'modes' },
      m('Today\'s five', done ? `Done: ${d.right} of 5, ${d.score} points. A new set tomorrow.` : 'The same five for everyone, new every day.', () => (done ? this.result(d, true) : this.begin('daily'))), m('Easy ten', `Very different engines.${best('easy')}`, () => this.begin('easy')), m('Hard ten', `Six of a kind, every time.${best('hard')}`, () => this.begin('hard')), m('Endless', `Hard, and one mistake ends it.${best('endless')}`, () => this.begin('endless')))));
  }
  begin(mode) {
    this.mode = mode; const r = mode === 'daily' ? rng(seedOf(`firing-order ${today()}`)) : Math.random; this.round = mode === 'daily' ? makeRound(this.app.engines, 5, false, r) : makeRound(this.app.engines, mode === 'endless' ? this.app.engines.length : 10, mode !== 'easy', r);
    this.i = -1; this.score = 0; this.marks = []; this.next();
  }
  next() {
    this.i++; if (this.i >= this.round.length || (this.mode === 'endless' && this.marks.at(-1) === 'n')) return this.result({ day: today(), right: this.marks.filter((m) => m !== 'n').length, score: this.score, marks: this.marks, of: this.marks.length });
    const q = this.round[this.i]; this.q = q; this.hinted = 0; this.phase = 'ask'; this.box.classList.remove('reveal'); this.app.stage.revealTo = 0; this.app.stage.secret = true; this.app.mystery(q.answer); this.t0 = performance.now();
    this.canvas = el('canvas', { id: 'finger' }); this.print = new Fingerprint(this.canvas); this.hintText = el('p', { style: 'min-height:1.5em' });
    this.buttons = q.options.map((e, k) => el('button', { onclick: () => this.answer(e) }, el('b', {}, e.name), el('span', {}, `${k + 1}. ${e.code}`)));
    const rev = el('button', { class: 'second' }, 'Hold to rev'); const hold = (v) => { rev.classList.toggle('held', v); this.app.quizRev(v); }; rev.addEventListener('pointerdown', () => hold(true)); for (const n of ['pointerup', 'pointerleave', 'pointercancel']) rev.addEventListener(n, () => { if (rev.classList.contains('held')) hold(false); }); this.rev = hold;
    this.bar = el('div', { class: 'qbar' }, el('span', {}, el('b', {}, `${this.i + 1}`), this.mode === 'endless' ? '' : ` of ${this.round.length}`), el('span', {}, el('b', {}, String(this.score)), ' points'));
    this.tools = el('div', { class: 'qtools' }, rev, el('button', { class: 'second', onclick: () => this.app.mystery(q.answer) }, 'Play it again'), this.hintB = el('button', { class: 'second', onclick: () => this.hint() }, 'Hint, for half the points'));
    this.box.replaceChildren(el('div', { class: 'card' }, this.bar, this.canvas, this.hintText, el('div', { class: 'opts' }, ...this.buttons), this.tools));
  }
  hint() { const e = this.q.answer; this.hinted = 1; this.hintB.disabled = true; this.hintText.textContent = `${layoutName(e)}, ${e.blown === 'none' ? 'no turbo' : e.blown === 'turbo' ? 'turbocharged' : 'supercharged'}${e.diesel ? ', diesel' : ''}, revs to ${e.redline.toLocaleString('en-US')}.`; }
  answer(e) {
    if (this.phase !== 'ask') return; this.phase = 'told'; const a = this.q.answer, ok = e === a, secs = (performance.now() - this.t0) / 1000, pts = ok ? Math.round((100 + Math.max(0, 50 - secs * 2)) / (this.hinted ? 2 : 1)) : 0; this.score += pts; this.marks.push(ok ? (this.hinted ? 'h' : 'y') : 'n');
    this.app.tell(a); this.app.stage.secret = false; this.app.stage.revealTo = 1; this.box.classList.add('reveal'); const last = this.i === this.round.length - 1 || (this.mode === 'endless' && !ok), go = el('button', { class: 'main', onclick: () => this.next() }, last ? 'See the result' : 'Next engine');
    this.box.replaceChildren(el('div', { class: 'card' }, el('h2', {}, ok ? `Right. ${a.name}` : `It was the ${a.name.replace(/^The /, '')}`), el('p', {}, ok ? `${pts} points${this.hinted ? ', halved for the hint' : ''}.` : `You said ${e.name}.`), el('p', { class: 'fact' }, a.note), el('div', { class: 'qtools' }, el('button', { class: 'second', onclick: () => { this.close(); this.app.choose(a.id); } }, 'Drive this one'), go))); go.focus({ preventScroll: true });
  }
  result(d, seen) {
    this.phase = 'end'; this.app.hush(); this.app.stage.revealTo = 0; this.box.classList.remove('reveal'); const of = d.of || d.marks.length; let record = false; if (!seen) { if (this.mode === 'daily') daily.set(d); else record = quizBest.set(this.mode, d.score); }
    const say = d.right === of ? 'Every single one.' : d.right / of >= 0.7 ? 'You have good ears.' : d.right / of >= 0.4 ? 'Not bad at all.' : 'They get easier the more you listen.', name = { daily: `Firing Order, ${d.day}`, easy: 'Firing Order, easy ten', hard: 'Firing Order, hard ten', endless: 'Firing Order, endless' }[seen ? 'daily' : this.mode];
    const text = `${name}: ${d.right} of ${of}, ${d.score} points\n${d.marks.map((m) => ({ y: '🟩', h: '🟨', n: '🟥' }[m])).join('')}`;
    this.box.replaceChildren(el('div', { class: 'card' }, el('h2', {}, `${d.right} of ${of}`), el('p', {}, `${d.score} points. ${record ? 'A new best. ' : ''}${say}`), el('div', { class: 'marks', 'aria-hidden': 'true' }, ...d.marks.map((m) => el('i', { class: m }))), el('div', { class: 'qtools' }, el('button', { class: 'second', onclick: async () => { try { await navigator.clipboard.writeText(text); toast('Result copied'); } catch { toast('This browser does not allow copying here'); } } }, 'Copy result'), el('button', { class: 'main', onclick: () => this.menu() }, 'Play again'))));
  }
  frame(snap) { if (this.on && this.phase === 'ask' && snap) this.print.draw(this.app.sound, this.q.answer, snap[S.rpm]); }
  key(k) { if (this.phase === 'ask' && /^[1-6]$/.test(k)) { this.buttons[k - 1].click(); return true; } return false; }
}
