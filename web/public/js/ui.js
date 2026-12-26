// Small helpers for building the interface.
import { clamp, heatCss } from './math.js';

export const $ = (s, r = document) => r.querySelector(s);
export function el(tag, props = {}, ...kids) {
  const n = document.createElement(tag);
  for (const [k, v] of Object.entries(props)) { if (v === undefined || v === null || v === false) continue; if (k.startsWith('on')) n.addEventListener(k.slice(2), v); else if (k === 'html') n.innerHTML = v; else if (k === 'class') n.className = v; else if (k in n && k !== 'list' && k !== 'role') n[k] = v; else n.setAttribute(k, v); }
  n.append(...kids.flat().filter((x) => x !== null && x !== undefined && x !== false)); return n;
}
// Change the page only where something is different: a write that changes nothing still costs the browser time.
export const write = (n, t) => { if (n.said !== t) { n.said = t; n.textContent = t; } };
export const flag = (n, k, v) => { v = String(v); if (n.getAttribute(k) !== v) n.setAttribute(k, v); };

// Where something will stand once it has moved in: unlike the browser's own rectangle this does not follow an animation.
export function place(n) { if (!n?.offsetWidth) return null; const w = n.offsetWidth, h = n.offsetHeight; let left = 0, top = 0; for (; n; n = n.offsetParent) { left += n.offsetLeft; top += n.offsetTop; } return { left, top, right: left + w, bottom: top + h }; }

const P = (d) => `<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${d}</svg>`;
const cog = Array.from({ length: 8 }, (_, k) => { const a = k / 8 * Math.PI * 2, p = (r, o) => `${(12 + Math.cos(a + o) * r).toFixed(2)} ${(12 + Math.sin(a + o) * r).toFixed(2)}`; return `${k ? 'L' : 'M'}${p(6.9, -0.26)}L${p(9.3, -0.17)}L${p(9.3, 0.17)}L${p(6.9, 0.26)}`; }).join('');
export const icon = {
  left: P('<path d="m15 5-7 7 7 7"/>'), right: P('<path d="m9 5 7 7-7 7"/>'), down: P('<path d="m6 9 6 6 6-6"/>'), close: P('<path d="M6 6l12 12M18 6 6 18"/>'), updown: P('<path d="m8 9 4-4 4 4M8 15l4 4 4-4"/>'), check: P('<path d="m5 12.500 4.500 4.500L19 7.500"/>'),
  cog: P(`<path d="${cog}z"/><circle cx="12" cy="12" r="2.800"/>`), wrench: P('<path d="M20.200 7.400a5.100 5.100 0 0 1-6.700 4.900l-6.700 6.700a2 2 0 0 1-2.800-2.800l6.700-6.700a5.100 5.100 0 0 1 6.300-6.500l-2.900 2.900.500 2.700 2.700.500z"/>'),
  engine: P('<path d="M12 3.200l7.600 4.400v8.800L12 20.800l-7.600-4.400V7.600zM4.400 7.600 12 12l7.600-4.400M12 12v8.800"/>'), exhaust: P('<rect x="6.500" y="8" width="9.500" height="8" rx="2.800"/><path d="M2.500 12h4M16 12h3M21 9.700v4.600"/>'), apart: P('<path d="m12 3.200 7 3.100-7 3.100-7-3.100zM5 12l7 3.100 7-3.100M5 17.300l7 3.100 7-3.100"/>'),
  mic: P('<rect x="9" y="3.200" width="6" height="11" rx="3"/><path d="M5.600 11.500a6.400 6.400 0 0 0 12.800 0M12 18v3"/>'), slow: P('<circle cx="12" cy="12" r="8.700" stroke-dasharray="3.400 3.430"/><path d="m10.200 8.800 5.200 3.200-5.200 3.200z"/>'), wheel: P('<circle cx="12" cy="12" r="8.700"/><circle cx="12" cy="12.300" r="2.100"/><path d="M3.700 10.200c3.300-1 5.700-.700 6.500.900M20.300 10.200c-3.300-1-5.700-.700-6.500.900M12 14.400v6.200"/>'),
  esc: P('<path d="M4.500 12.400v-3l1.900-4.600C6.800 3.700 7.500 3.200 8.500 3.200h7c1 0 1.700.500 2.100 1.600l1.900 4.600v3a1 1 0 0 1-1 1h-13a1 1 0 0 1-1-1zM5.200 8.200h13.600M8 10.800h.01M16 10.800h.01M9 16.400c-2.900 1.500 1.700 2.800-1.200 4.600M17.400 16.400c-2.900 1.500 1.700 2.800-1.200 4.600"/>'),
  record: P('<circle cx="12" cy="12" r="6.800"/>'), stop: P('<circle cx="12" cy="12" r="8.700"/><path d="M9.300 9.300h5.400v5.400H9.300z" fill="currentColor"/>'), ear: P('<path d="M8 9.500a4.900 4.900 0 0 1 9.800 0c0 3.300-3 4.200-3.500 6.500-.500 2.500-1.600 4.200-3.700 4.200a3.100 3.100 0 0 1-3.100-3.100M10.700 9.800a2.200 2.200 0 0 1 4.400 0c0 1.700-2 1.900-2 3.600M5.300 4.200a8.600 8.600 0 0 0-.600 9"/>'),
  sound: P('<path d="M4 9.500v5h3.500L12 18.500v-13L7.500 9.500zM15.500 9a4.200 4.200 0 0 1 0 6M18 6.500a7.800 7.800 0 0 1 0 11"/>'), gauge: P('<path d="M4 17a8.700 8.700 0 1 1 16 0M12 14.500l4-5"/>'), eye: P('<path d="M2.500 12S6 5.500 12 5.500 21.500 12 21.500 12 18 18.500 12 18.500 2.500 12 2.500 12z"/><circle cx="12" cy="12" r="2.800"/>'), tunnel: P('<path d="M3.500 20V12a8.500 8.500 0 0 1 17 0v8M8 20v-7a4 4 0 0 1 8 0v7M2.500 20h19"/>'),
  search: P('<circle cx="11" cy="11" r="6.500"/><path d="m16 16 4.500 4.500"/>'), shuffle: P('<path d="M4 7h3.500c5 0 4.500 10 9.500 10h3M4 17h3.500c1.700 0 2.700-1.100 3.500-2.600M13.500 9.200C14.300 8 15.300 7 17 7h3M17.500 4.500 20 7l-2.500 2.500M17.500 14.500 20 17l-2.500 2.500"/>'), star: P('<path d="m12 3.800 2.500 5.200 5.700.800-4.100 4 1 5.700-5.100-2.700-5.100 2.700 1-5.700-4.100-4 5.700-.800z"/>'),
  reset: P('<path d="M4 5v5h5M4.600 14a8 8 0 1 0 1.400-7.500L4 10"/>'), link: P('<path d="M10 14a4 4 0 0 0 5.700 0l3-3A4 4 0 0 0 13 5.300l-1 1M14 10a4 4 0 0 0-5.700 0l-3 3a4 4 0 0 0 5.700 5.700l1-1"/>'), bulb: P('<path d="M9 18h6M10 21h4M12 3a6 6 0 0 0-3.500 10.900c.600.500 1 1.200 1 2.100h5c0-.900.400-1.600 1-2.100A6 6 0 0 0 12 3z"/>'),
  today: P('<rect x="4" y="5.500" width="16" height="15" rx="2.500"/><path d="M4 10h16M8.500 3v4M15.500 3v4M10.500 17l2-4h-3"/>'), note: P('<circle cx="8" cy="17.500" r="2.800"/><path d="M10.800 17.500V5.500l7 2v4.200l-7-2"/>'), wave: P('<path d="M3 12h1.500M7 8v8M10.500 4.500v15M14 8.500v7M17.500 6v12M20.500 11v2"/>'), endless: P('<path d="M7.500 8.500a3.500 3.500 0 1 0 0 7c3.500 0 5.500-7 9-7a3.500 3.500 0 1 1 0 7c-3.500 0-5.500-7-9-7z"/>'),
  spool: P('<circle cx="12" cy="12" r="8.700"/><path d="M12 12c0-3.500 1.500-5.500 4-6.500M12 12c3.500 0 5.500 1.500 6.500 4M12 12c0 3.500-1.500 5.500-4 6.500M12 12c-3.500 0-5.500-1.500-6.500-4"/>'),
  save: P('<path d="M12 4v11M7 11l5 5 5-5M5 20h14"/>'), key: P('<rect x="3" y="6" width="18" height="12" rx="2"/><path d="M7 10h.01M11 10h.01M15 10h.01M8 14h8"/>'), help: P('<circle cx="12" cy="12" r="9"/><path d="M9.500 9.500a2.500 2.500 0 1 1 3.500 2.300c-.700.300-1 .900-1 1.700M12 16.800h.01"/>'), info: P('<circle cx="12" cy="12" r="9"/><path d="M12 11v5.500M12 7.500h.01"/>'), list: P('<path d="M8 6h12M8 12h12M8 18h12M4 6h.01M4 12h.01M4 18h.01"/>'), phone: P('<rect x="7" y="2.500" width="10" height="19" rx="2.500"/><path d="M11 18.500h2"/>'), warn: P('<circle cx="12" cy="12" r="9"/><path d="M12 7v6M12 16.500h.01"/>'), code: P('<path d="m8 7-5 5 5 5M16 7l5 5-5 5"/>'),
};
// A row opens with the chosen one in its middle. After that it stays where you left it, and moves only when another is chosen that isn't wholly in view, and no further than it must.
export function bring(row, b, opens, edge = 16) { if (!b) return; const left = b.offsetLeft - (b.offsetParent === row.offsetParent ? row.offsetLeft : 0), right = left + b.offsetWidth - row.clientWidth; row.scrollLeft = opens ? (left + right) / 2 : clamp(row.scrollLeft, right + edge, left - edge); }
// A row that may be longer than its place. It fades out where there is more, a mouse wheel moves it along, and so does an arrow at that end.
export function rail(row) {
  const box = el('div', { class: 'rail' }), go = (d) => row.scrollBy({ left: d * row.clientWidth * 0.75, behavior: 'smooth' }), arrow = (k, d) => el('button', { class: `nudge ${k}`, tabIndex: -1, 'aria-hidden': 'true', html: icon[k], onclick: () => go(d) });
  const tell = () => { const past = row.scrollLeft, rest = row.scrollWidth - row.clientWidth - past; flag(box, 'data-more', (past > 4 ? 'left ' : '') + (rest > 4 ? 'right' : '')); };
  row.replaceWith(box); box.append(row, arrow('left', -1), arrow('right', 1)); row.addEventListener('scroll', tell, { passive: true }); new ResizeObserver(tell).observe(row);
  row.addEventListener('wheel', (e) => { if (row.scrollWidth <= row.clientWidth || Math.abs(e.deltaX) > Math.abs(e.deltaY)) return; e.preventDefault(); row.scrollLeft += e.deltaY; }, { passive: false });
  // Fill it again: the same words stay where they are.
  let said; return (...kids) => { const words = kids.map((k) => k.textContent).join(), at = row.scrollLeft, opens = words !== said; said = words; row.replaceChildren(...kids); row.scrollLeft = opens ? 0 : at; bring(row, row.querySelector('[aria-pressed=true]'), opens, 46); tell(); };
}

// A few words that go away by themselves, with one thing to press if there is one: ['Undo', what it does].
let timer; export function toast(t, act) { const n = $('#toast'), d = $('dialog[open]'), off = () => n.classList.remove('on'); (d || document.body).append(n); n.replaceChildren(t, ...(act ? [el('button', { onclick: () => { off(); act[1](); } }, act[0])] : [])); n.classList.add('on'); clearTimeout(timer); timer = setTimeout(off, act ? 6000 : 2600); }
export const fmt = (x, d = 0) => Number(x).toLocaleString('en-US', { minimumFractionDigits: d, maximumFractionDigits: d }).replace(/^-(?=[0.]+$)/, '');      // and never "-0"

// A canvas to draw on that is told its size when it changes, so that no frame has to ask the browser for it.
let eyes;
export class Board {
  constructor(c) { this.c = c; this.x = c.getContext('2d'); this.w = this.h = 0; this.fresh = true; c.board = this; (eyes ||= new ResizeObserver((all) => { for (const e of all) { const b = e.target.board; b.w = e.contentRect.width; b.h = e.contentRect.height; b.fresh = true; } })).observe(c); }
  // Its context, cleared and counting in CSS pixels, or null while it is not on the screen.
  open(keep) {
    const { x, c } = this; if (this.w < 8 || this.h < 8 || this.hidden) return null; const d = Math.min(devicePixelRatio || 1, 2), W = Math.round(this.w * d), H = Math.round(this.h * d);
    if (c.width !== W || c.height !== H) { c.width = W; c.height = H; this.fresh = true; } x.setTransform(W / this.w, 0, 0, H / this.h, 0, 0); if (!keep) { x.clearRect(0, 0, this.w, this.h); this.fresh = false; } return x;
  }
}

// ---- controls ---------------------------------------------------------------------------------------------------------
export function slider({ label, hint, min, max, step, value, base, show, on, done }) {
  const out = el('output'), i = el('input', { type: 'range', min, max, step: step || (max - min) / 200, 'aria-label': label });
  const draw = (to) => { value = i.value = to; i.style.setProperty('--v', `${(to - min) / (max - min) * 100}%`); out.textContent = show(to); i.setAttribute('aria-valuetext', out.textContent); out.classList.toggle('changed', base !== undefined && Math.abs(to - base) > (max - min) / 190); };      // the number in use, not the step next to it that the browser puts the knob on
  let drag = false; i.addEventListener('pointerdown', () => { drag = true; }); i.addEventListener('keydown', () => { drag = false; });
  draw(value); i.addEventListener('input', () => { draw(drag && base !== undefined && Math.abs(+i.value - base) < (max - min) * 0.018 ? base : +i.value); on(value); }); if (done) i.addEventListener('change', () => done(value)); if (base !== undefined) i.addEventListener('dblclick', () => { draw(base); on(base); });   // dragged, it holds for a moment at the factory's value, so you can always find the way back. The arrow keys would never get away from there
  const box = el('div', { class: 'slide' }, el('label', {}, label), out, i, hint && el('small', {}, hint)); if (base !== undefined) i.style.setProperty('--base', String((base - min) / (max - min))); box.sync = (v) => draw(document.activeElement !== i || Math.abs(value - v) > (max - min) / 100 ? v : value); return box;
}
export function toggle({ label, hint, value, on }) { const b = el('button', { class: 'switch', role: 'switch', 'aria-checked': String(!!value), onclick: () => { const v = b.getAttribute('aria-checked') !== 'true'; b.setAttribute('aria-checked', String(v)); on(v); } }, el('b', {}, label), hint && el('small', {}, hint), el('i')); return b; }
// Radio buttons, as cards or as words: one stop for the Tab key, and the arrows go from one to the next. They don't reach the page, where they are the gas and the gears.
const mark = (all, k) => all.forEach((b, i) => { b.setAttribute('aria-checked', String(i === k)); b.tabIndex = i === Math.max(0, k) ? 0 : -1; });
const roam = (e, all) => { const d = { ArrowRight: 1, ArrowDown: 1, ArrowLeft: -1, ArrowUp: -1 }[e.key]; if (!d) return; e.preventDefault(); e.stopPropagation(); const b = all[(all.indexOf(e.currentTarget) + d + all.length) % all.length]; b.focus(); b.click(); };
export function choice({ options, value, on, label }) {
  const all = options.map((o) => el('button', { role: 'radio', onclick: () => { box.set(o.value); on(o.value); }, onkeydown: (e) => roam(e, all) }, el('b', {}, o.name), o.text && el('span', {}, o.text))), box = el('div', { class: 'pick', role: 'radiogroup', 'aria-label': label }, ...all);
  box.set = (v) => mark(all, options.findIndex((o) => o.value === v)); box.set(value); return box;
}
// A few words side by side, one of them chosen. The light slides to the one you pick.
export function segs(list, value, on, label) {
  const box = el('div', { class: 'seg', role: 'radiogroup', 'aria-label': label || '' }, el('i', { class: 'light' }));
  const set = (v) => { const k = list.findIndex(([q]) => q === v); box.style.setProperty('--n', list.length); box.style.setProperty('--k', Math.max(0, k)); box.classList.toggle('unlit', k < 0); mark(all, k); };
  const all = list.map(([v, name, title]) => el('button', { role: 'radio', title, onclick: () => { set(v); on(v); }, onkeydown: (e) => roam(e, all) }, name)); box.append(...all);
  box.set = set; set(value); return box;
}
// When this finger is lifted, wherever that is: what it held may have been drawn anew or be gone by then, because another finger can press something meanwhile.
const lifted = (id, f) => { const up = (e) => { if (e.pointerId !== id) return; removeEventListener('pointerup', up); removeEventListener('pointercancel', up); f(); }; addEventListener('pointerup', up); addEventListener('pointercancel', up); };
// Something you hold down: with a finger, the mouse, or the space bar.
export function held(b, on) {
  let id = null; const let0 = () => { if (id === null) return; id = null; b.classList.remove('held'); on(false); }, go = (k) => { id = k; b.classList.add('held'); on(true); };
  b.addEventListener('pointerdown', (e) => { if (e.button > 0 || id !== null) return; e.preventDefault(); b.setPointerCapture(e.pointerId); b.focus({ preventScroll: true }); go(e.pointerId); lifted(e.pointerId, () => { if (e.pointerId === id) let0(); }); });
  b.addEventListener('keydown', (e) => { if (e.key === ' ' || e.key === 'Enter') { e.preventDefault(); if (!e.repeat && id === null) go('key'); } }); b.addEventListener('keyup', () => { if (id === 'key') let0(); }); b.addEventListener('blur', let0); b.addEventListener('contextmenu', (e) => e.preventDefault()); return b;
}
// A pedal lying on its side, for the places without the real one. Further right is harder.
export function revBar(text, on, key) {
  const c = el('canvas'), b = el('button', { class: 'revbar', 'aria-label': text }, c, el('span', {}, text, key && el('kbd', {}, key))), board = new Board(c); let id = null, v = 0, shown = -1;
  const draw = () => { const x = board.fresh || v !== shown ? board.open() : null; if (!x) return; shown = v; const { w, h } = board, n = Math.max(8, Math.floor(w / 13)), step = w / n; for (let i = 0; i < n; i++) for (let r = 0; r < 3; r++) { const lit = (i + 0.5) / n < v; x.fillStyle = lit ? heatCss(0.3 + 0.65 * i / n, 1) : 'rgba(15,19,21,.6)'; x.beginPath(); x.arc((i + 0.5) * step + (r === 1 ? step * 0.25 : -step * 0.25), h * (0.25 + r * 0.25), 3, 0, 7); x.fill(); } };
  const set = (q) => { v = q; b.classList.toggle('held', q > 0); on(q); draw(); }, at = (e) => { const r = b.getBoundingClientRect(); return clamp((e.clientX - r.left) / r.width * 1.12, 0.12, 1); };
  b.addEventListener('pointerdown', (e) => { if (e.button > 0) return; e.preventDefault(); id = e.pointerId; b.setPointerCapture(id); set(at(e)); lifted(id, () => { if (e.pointerId === id) { id = null; set(0); } }); }); b.addEventListener('pointermove', (e) => { if (e.pointerId === id) set(at(e)); }); b.addEventListener('contextmenu', (e) => e.preventDefault());
  b.addEventListener('keydown', (e) => { if (e.key === ' ') { e.preventDefault(); if (!e.repeat) set(1); } }); b.addEventListener('keyup', (e) => { if (e.key === ' ') set(0); }); b.addEventListener('blur', () => { if (v && id === null) set(0); }); new ResizeObserver(() => requestAnimationFrame(draw)).observe(b); b.show = (q) => { v = q; b.classList.toggle('held', q > 0); draw(); }; return b;
}

export function sheet(title, body, kind, foot) { const d = $('#sheet'), key = d.open && d.contains(document.activeElement); if ($('#toast', d)) document.body.append($('#toast')); d.className = kind || ''; d.replaceChildren(el('div', { class: 'head' }, ...[title].flat().map((t) => (typeof t === 'string' ? el('h2', { tabIndex: -1 }, t) : t)), el('button', { class: 'tile', 'aria-label': 'Close', html: icon.close, onclick: () => d.close() })), el('div', { class: 'body' }, body), ...(foot ? [foot] : [])); if (!d.open) d.showModal(); else if (key) $('.head h2', d)?.focus({ preventScroll: true }); return d; }
// Gives a file to the person, and says whether they took it. A browser doesn't tell; the Mac's own window does, by calling saved().
export async function saveFile(blob, name) {
  const mac = window.webkit?.messageHandlers?.save;
  if (mac) { const b = new Uint8Array(await blob.arrayBuffer()); let s = ''; for (let i = 0; i < b.length; i += 32768) s += String.fromCharCode(...b.subarray(i, i + 32768)); return new Promise((ok) => { window.saved = ok; mac.postMessage({ name, data: btoa(s) }); }); }
  const a = el('a', { href: URL.createObjectURL(blob), download: name }); document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 20000); return true;
}

// An engine's portrait: its own model, drawn once by tools/portraits.mjs when the app is built.
export const portrait = (e) => el('img', { class: 'portrait', src: `portraits/${e.id}.png`, width: 360, height: 240, alt: '', loading: 'lazy', decoding: 'async', draggable: false });
