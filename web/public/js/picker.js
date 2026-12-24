// The engine list.
import { el, sheet, icon } from './ui.js';

const layoutName = (e) => { const n = e.kind === 'rotary' ? e.cyl.length / 3 : e.cyl.length; return e.kind === 'rotary' ? `${['', 'Single', 'Twin', 'Three', 'Four'][n]}-rotor` : e.layout === 'radial' ? `Radial ${n}` : n === 1 ? 'Single' : e.layout === 'inline' ? `Inline ${n}` : e.layout === 'flat' ? `Flat ${n}` : e.bankAngle < 30 ? `VR${n}` : `V${n}`; };
export { layoutName };
export const words = (e) => `${e.name} ${e.short} ${e.code} ${e.blurb} ${e.family} ${layoutName(e)} ${layoutName(e).replace(' ', '').replace('Inline', 'i').replace('Flat', 'f')} ${e.blown === 'none' ? 'na naturally aspirated' : e.blown === 'turbo' ? 'turbo' : 'supercharged blower'} ${e.diesel ? 'diesel' : ''} ${e.kind}`.toLowerCase();

export function pick(app) {
  const find = el('input', { class: 'find', type: 'search', placeholder: 'V8, turbo, Honda, diesel', 'aria-label': 'Search engines', autocomplete: 'off', enterKeyHint: 'go' }), list = el('div', { class: 'cars' }); let at = -1, shown = [];
  const choose = (e) => { d.close(); app.choose(e.id); };
  const draw = () => {
    const q = find.value.toLowerCase().split(/\s+/).filter(Boolean), fam = new Map(); shown = []; at = q.length ? 0 : -1;
    for (const e of app.engines) if (q.every((w) => words(e).includes(w))) { if (!fam.has(e.family)) fam.set(e.family, []); fam.get(e.family).push(e); }
    list.replaceChildren(...[...fam].map(([name, es]) => el('section', {}, el('h3', {}, name), ...es.map((e) => { const b = el('button', { 'aria-current': String(e.id === app.engine.id), onclick: () => choose(e) }, el('b', {}, e.short), el('em', {}, layoutName(e)), el('span', {}, e.blurb)); shown.push([b, e]); return b; }))));
    if (!fam.size) list.replaceChildren(el('p', { class: 'sub' }, 'No engine matches. Try a maker, a layout like V8, or a word like turbo.')); if (at === 0) shown[0]?.[0].classList.add('at');
  };
  find.addEventListener('input', draw);
  find.addEventListener('keydown', (k) => { if (k.key === 'Enter' && shown[Math.max(0, at)]) { k.preventDefault(); choose(shown[Math.max(0, at)][1]); } if (k.key === 'ArrowDown' || k.key === 'ArrowUp') { k.preventDefault(); shown[at]?.[0].classList.remove('at'); at = (at + (k.key === 'ArrowDown' ? 1 : -1) + shown.length) % shown.length; shown[at]?.[0].classList.add('at'); shown[at]?.[0].scrollIntoView({ block: 'nearest' }); } });
  const lucky = el('button', { class: 'plain', onclick: () => choose(app.engines[Math.floor(Math.random() * app.engines.length)]) }, 'Surprise me');
  const d = sheet([find, lucky], list); draw(); if (matchMedia('(pointer: fine)').matches) find.focus(); else d.focus(); d.querySelector('[aria-current=true]')?.scrollIntoView({ block: 'center' });
}
