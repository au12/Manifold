// Small helpers for building the interface.
export const $ = (s, r = document) => r.querySelector(s);
export function el(tag, props = {}, ...kids) {
  const n = document.createElement(tag);
  for (const [k, v] of Object.entries(props)) { if (v === undefined || v === null || v === false) continue; if (k.startsWith('on')) n.addEventListener(k.slice(2), v); else if (k === 'html') n.innerHTML = v; else if (k === 'class') n.className = v; else if (k in n && k !== 'list' && k !== 'role') n[k] = v; else n.setAttribute(k, v); }
  n.append(...kids.flat().filter((x) => x !== null && x !== undefined && x !== false)); return n;
}
const P = (d) => `<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${d}</svg>`;
export const icon = {
  left: P('<path d="m15 5-7 7 7 7"/>'), right: P('<path d="m9 5 7 7-7 7"/>'), close: P('<path d="M6 6l12 12M18 6 6 18"/>'), updown: P('<path d="m8 9 4-4 4 4M8 15l4 4 4-4"/>'),
  gear: P('<path d="M4 7h9M17 7h3M4 17h3M11 17h9"/><circle cx="15" cy="7" r="2.2"/><circle cx="9" cy="17" r="2.2"/>'),
  sound: P('<path d="M4 9.500v5h3.500L12 18.500v-13L7.500 9.500zM15.500 9a4.200 4.200 0 0 1 0 6M18 6.500a7.800 7.800 0 0 1 0 11"/>'), speed: P('<path d="M4 17a8.500 8.500 0 1 1 16 0M12 14l4-5"/>'), eye: P('<path d="M2.500 12S6 5.500 12 5.500 21.500 12 21.500 12 18 18.500 12 18.500 2.500 12 2.500 12z"/><circle cx="12" cy="12" r="2.800"/>'),
  down: P('<path d="M12 4v11M7 11l5 5 5-5M5 20h14"/>'), key: P('<rect x="3" y="6" width="18" height="12" rx="2"/><path d="M7 10h.01M11 10h.01M15 10h.01M8 14h8"/>'), help: P('<circle cx="12" cy="12" r="9"/><path d="M9.500 9.500a2.500 2.500 0 1 1 3.500 2.300c-.700.300-1 .900-1 1.700M12 16.800h.01"/>'), info: P('<circle cx="12" cy="12" r="9"/><path d="M12 11v5.500M12 7.500h.01"/>'), list: P('<path d="M8 6h12M8 12h12M8 18h12M4 6h.01M4 12h.01M4 18h.01"/>'), sun: P('<path d="M9 18h6M10 21h4M12 3a6 6 0 0 0-3.500 10.900c.600.500 1 1.200 1 2.100h5c0-.900.400-1.600 1-2.100A6 6 0 0 0 12 3z"/>'), phone: P('<rect x="7" y="2.500" width="10" height="19" rx="2.500"/><path d="M11 18.500h2"/>'), reset: P('<path d="M4 5v5h5M4.600 14a8 8 0 1 0 1.400-7.500L4 10"/>'),
};
let timer; export function toast(t) { const n = $('#toast'), d = $('dialog[open]'); (d || document.body).append(n); n.textContent = t; n.classList.add('on'); clearTimeout(timer); timer = setTimeout(() => n.classList.remove('on'), 2600); }
export const fmt = (x, d = 0) => Number(x).toLocaleString('en-US', { minimumFractionDigits: d, maximumFractionDigits: d });
export function paint(c) { const d = Math.min(devicePixelRatio || 1, 2), w = c.clientWidth, h = c.clientHeight; if (!w || !h) return null; if (c.width !== Math.round(w * d) || c.height !== Math.round(h * d)) { c.width = Math.round(w * d); c.height = Math.round(h * d); } const x = c.getContext('2d'); x.setTransform(d, 0, 0, d, 0, 0); x.clearRect(0, 0, w, h); return [x, w, h]; }
// Digits that do not jump about: every character gets a cell of its own.
export function digits(n, text) { if (n.dataset.t === text) return; n.dataset.t = text; n.replaceChildren(...[...text].map((c) => el('span', { class: c === ',' ? 'c' : '' }, c))); }
export function slider({ label, hint, min, max, step, value, base, show, on }) {
  const out = el('output'), i = el('input', { type: 'range', min, max, step: step || (max - min) / 200, 'aria-label': label });
  const draw = () => { const v = +i.value; i.style.setProperty('--v', `${(v - min) / (max - min) * 100}%`); out.textContent = show(v); out.classList.toggle('changed', base !== undefined && Math.abs(v - base) > (max - min) / 190); };
  i.value = value; draw(); i.addEventListener('input', () => { draw(); on(+i.value); }); if (base !== undefined) i.addEventListener('dblclick', () => { i.value = base; draw(); on(base); });
  return el('div', { class: 'slide' }, el('label', {}, label), out, i, hint && el('small', {}, hint));
}
export function toggle({ label, hint, value, on }) { const b = el('button', { class: 'switch', role: 'switch', 'aria-checked': String(!!value), onclick: () => { const v = b.getAttribute('aria-checked') !== 'true'; b.setAttribute('aria-checked', String(v)); on(v); } }, el('b', {}, label), hint && el('small', {}, hint), el('i')); return b; }
export function choice({ options, value, on, label }) { const box = el('div', { class: 'pick', role: 'radiogroup', 'aria-label': label }); for (const o of options) box.append(el('button', { role: 'radio', 'aria-checked': String(o.value === value), disabled: o.off, onclick: () => { for (const b of box.children) b.setAttribute('aria-checked', 'false'); box.children[options.indexOf(o)].setAttribute('aria-checked', 'true'); on(o.value); } }, el('b', {}, o.name), o.text && el('span', {}, o.text))); return box; }
export function sheet(title, body, narrow, foot) { const d = $('#sheet'); if ($('#toast', d)) document.body.append($('#toast')); d.className = narrow ? 'narrow' : ''; d.replaceChildren(el('div', { class: 'head' }, ...[title].flat().map((t) => (typeof t === 'string' ? el('h2', {}, t) : t)), el('button', { class: 'sq', 'aria-label': 'Close', html: icon.close, onclick: () => d.close() })), el('div', { class: 'body' }, body), ...(foot ? [foot] : [])); if (!d.open) d.showModal(); return d; }
export async function saveFile(blob, name) {
  const mac = window.webkit?.messageHandlers?.save;
  if (mac) { const b = new Uint8Array(await blob.arrayBuffer()); let s = ''; for (let i = 0; i < b.length; i += 32768) s += String.fromCharCode(...b.subarray(i, i + 32768)); mac.postMessage({ name, data: btoa(s) }); return; }
  const a = el('a', { href: URL.createObjectURL(blob), download: name }); document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 20000);
}
