// The list of engines, to look through or to search.
import { el, icon, portrait, sheet } from './ui.js';
import { built, comes, power, stars } from './state.js';

const layoutName = (e) => { const n = e.kind === 'rotary' ? e.cyl.length / 3 : e.cyl.length; return e.kind === 'rotary' ? `${['', 'Single', 'Twin', 'Three', 'Four'][n]}-rotor` : e.layout === 'radial' ? `Radial ${n}` : n === 1 ? 'Single' : e.layout === 'inline' ? `Inline ${n}` : e.layout === 'flat' ? `Flat ${n}` : e.narrow ? `W${n}` : e.bankAngle < 30 ? `VR${n}` : `V${n}`; };
export { layoutName };
export const words = (e) => `${e.name} ${e.short} ${e.code} ${e.blurb} ${comes(e) ? 'modded' : ''} ${e.family} ${layoutName(e)} ${layoutName(e).replace(' ', '').replace('Inline', 'i').replace('Flat', 'f')} ${e.blown === 'none' ? 'na naturally aspirated' : e.blown === 'turbo' ? 'turbo' : 'supercharged blower'} ${e.diesel ? 'diesel' : ''} ${e.kind}`.toLowerCase();

// How many there are, and from the smallest to the largest: that is the order they stand in.
const range = (es) => { const l = es.filter((e) => e.liters).map((e) => e.liters.toFixed(1)), a = l[0], b = l[l.length - 1]; return `${es.length} engine${es.length > 1 ? 's' : ''}${!a ? '' : a === b ? ` \u00b7 ${a} L` : ` \u00b7 ${a} to ${b} L`}`; };

export function pick(app) {
  const find = el('input', { class: 'find', type: 'search', placeholder: `Search ${app.engines.length} engines${innerWidth < 600 ? '' : ': V8, turbo, Honda, diesel'}`, 'aria-label': 'Search engines', autocomplete: 'off', spellcheck: false, enterKeyHint: 'go' }), chips = el('div', { class: 'chips' }), list = el('div', { class: 'cars' }), changed = new Set(built(app.engines)); let at = -1, shown = [], family = '';
  const choose = (e) => { d.close(); if (app.quiz.on) app.tab('drive'); app.choose(e.id); }, mark = (k) => { shown[at]?.n.classList.remove('at'); at = k; const n = shown[at]?.n; n?.classList.add('at'); n?.scrollIntoView({ block: 'nearest' }); };
  const card = (e) => {
    const n = el('div', { class: 'car', 'aria-current': e.id === app.engine.id ? 'true' : undefined }), star = el('button', { class: 'star', html: icon.star }), say = (on) => { star.setAttribute('aria-pressed', String(on)); star.title = on ? 'Not a favorite any more' : 'Add to favorites'; star.setAttribute('aria-label', `${star.title}: ${e.short}`); }; say(stars.has(e.id)); star.onclick = () => { say(stars.flip(e.id)); if (family === '*') draw(); };
    n.append(portrait(e), ...(comes(e) ? [el('span', { class: 'was mod' }, 'Modded')] : changed.has(e.id) ? [el('span', { class: 'was', title: 'Changed from stock', html: icon.wrench })] : []), el('button', { class: 'open', title: `${e.name}: ${e.blurb}`, onclick: () => choose(e) }, el('b', {}, e.short), el('em', {}, [e.liters && `${e.liters.toFixed(1)} L`, layoutName(e), e.hp && `${power(e).toLocaleString('en-US')} hp`].filter(Boolean).map((t) => t.replace(/ /g, '\u00a0')).join(' \u00b7 '))), star); return n;
  };
  const draw = () => {
    const q = find.value.toLowerCase().split(/[\s,]+/).filter(Boolean), fam = new Map(), hits = app.engines.filter((e) => q.every((w) => words(e).includes(w))), own = (e) => !family || (family === '*' ? stars.has(e.id) : e.family === family); shown = []; at = -1;
    if (q.length && hits.length && !hits.some(own)) { family = ''; [...chips.children].forEach((b, i) => b.setAttribute('aria-pressed', String(!i))); chips.scrollLeft = 0; }        // none in this family, but there is one: look through them all
    for (const e of hits.filter(own)) { if (!fam.has(e.family)) fam.set(e.family, []); fam.get(e.family).push(e); }
    list.replaceChildren(...[...fam].map(([name, es]) => el('section', {}, el('h3', {}, name, el('small', {}, range(es))), el('div', { class: 'grid' }, ...es.map((e) => { const n = card(e); shown.push({ n, e }); return n; }))))); if (!fam.size) list.replaceChildren(el('div', { class: 'none' }, el('h3', {}, family === '*' && !q.length ? 'No favorites yet' : 'No engine matches'), el('p', {}, family === '*' && !q.length ? 'Press the star on an engine to keep it here.' : 'Try a maker, a layout like V8, a code like 2JZ, or a word like turbo.')));
    if (q.length) mark(0); const body = list.closest('.body'); if (body) body.scrollTop = 0;
  };
  const tabs = [['', 'All'], ['*', 'Favorites'], ...[...new Set(app.engines.map((e) => e.family))].map((f) => [f, f])]; chips.append(...tabs.map(([k, t]) => el('button', { class: 'chip', 'aria-pressed': String(k === ''), onclick: (q) => { family = k; for (const b of chips.children) b.setAttribute('aria-pressed', String(b === q.currentTarget)); draw(); } }, t)));
  find.addEventListener('input', draw); find.addEventListener('keydown', (k) => {
    if (k.key === 'Enter' && shown[Math.max(0, at)]) { k.preventDefault(); choose(shown[Math.max(0, at)].e); return; } const across = Math.max(1, getComputedStyle(list.querySelector('.grid') || list).gridTemplateColumns.split(' ').length), d = { ArrowDown: across, ArrowUp: -across, ArrowRight: find.value ? 0 : 1, ArrowLeft: find.value ? 0 : -1 }[k.key]; if (!d || !shown.length) return; k.preventDefault(); const from = at < 0 ? shown.findIndex((s) => s.e === app.engine) : at; mark(from < 0 ? 0 : Math.max(0, Math.min(shown.length - 1, from + d)));      // from the engine you have
  });
  const lucky = el('button', { class: 'tile wide', title: 'Any engine', onclick: () => choose(app.engines[Math.floor(Math.random() * app.engines.length)]) }, el('i', { html: icon.shuffle }), el('span', {}, 'Surprise me'));
  const d = sheet([el('label', { class: 'search' }, el('i', { html: icon.search }), find), lucky], el('div', {}, chips, list), 'picker'); draw(); if (matchMedia('(pointer: fine)').matches) find.focus(); else d.focus(); const now = d.querySelector('.car[aria-current]'), body = d.querySelector('.body'); if (!now) return;
  const b = body.getBoundingClientRect(), n = now.getBoundingClientRect(), top = chips.getBoundingClientRect().bottom, room = b.bottom - top; body.scrollTop += n.top - top - Math.max(12, (room - n.height) / 2);      // in the middle of what the row of families leaves
}
