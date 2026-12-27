// What you chose, kept on this device: settings, favorites, a build per engine, quiz scores. And links that carry a build.
const get = (k, d) => { try { return JSON.parse(localStorage.getItem(k)) ?? d; } catch { return d; } };
const put = (k, v) => { try { localStorage.setItem(k, JSON.stringify(v)); } catch { /* not allowed here; it still works until you close it */ } };

const US = /-(US|GB|LR|MM)$/i.test(navigator.language || '');
export const settings = { units: US ? 'mph' : 'kmh', volume: 0.8, mic: 0, tunnel: false, traction: true, automatic: false, detail: 'auto', awake: true, haptics: true, shake: true, slowed: false, lefty: false, places: {}, ...get('fo.settings', {}) };
export const saveSettings = () => put('fo.settings', settings);

export const STOCK = { manifold: 0, cat: 0, mid: 0, muffler: 0, exit: 0, valve: 0, metal: 0, pipe: 1, tip: 1, intake: 0 };
const builds = get('fo.builds', {});
export const stockBuild = (e) => ({ parts: { ...STOCK }, tune: { ...e.tune } });
// The kit a car comes with, if it isn't stock in the list, its build with that kit on, and the power it makes.
export const comes = (e) => e.kits.find((k) => k.hp);
export const ownBuild = (e) => { const k = comes(e), b = stockBuild(e); if (k) { Object.assign(b.parts, k.parts); Object.assign(b.tune, k.tune); } return b; };
export const power = (e) => comes(e)?.hp || e.hp;
export const loadBuild = (e) => { const b = builds[e.id]; if (!b) return ownBuild(e); return { parts: { ...STOCK, ...b?.parts }, tune: { ...e.tune, ...b?.tune } }; };
export function saveBuild(e, b) { const d = diff(e, b), now = get('fo.builds', {}), as = JSON.stringify(d) === JSON.stringify(diff(e, ownBuild(e))); for (const all of [builds, now]) if (!as) all[e.id] = { parts: d.parts, tune: d.tune }; else delete all[e.id]; put('fo.builds', now); }        // another tab may have saved other engines since
export function diff(e, b) {
  const parts = {}, tune = {}; let n = 0;
  for (const k in STOCK) if (b.parts[k] !== STOCK[k]) { parts[k] = b.parts[k]; n++; }
  for (const k in e.tune) if (Math.abs(b.tune[k] - e.tune[k]) > 1e-6) { tune[k] = +Number(b.tune[k]).toPrecision(5); n++; }
  return { parts, tune, n };
}
export const built = (engines) => engines.filter((e) => diff(e, loadBuild(e)).n).map((e) => e.id);
export function forgetBuilds(engines) { for (const k in builds) delete builds[k]; for (const e of engines) if (comes(e)) builds[e.id] = { parts: {}, tune: {} }; put('fo.builds', builds); }        // stock is a change on a car that comes modded
const starred = new Set([get('fo.stars', [])].flat());
export const stars = { has: (id) => starred.has(id), flip: (id) => { if (!starred.delete(id)) starred.add(id); put('fo.stars', [...starred]); return starred.has(id); } };
export const toured = { get: () => get('fo.toured', false), set: () => put('fo.toured', true), at: () => { const n = get('fo.tour', 0); return Number.isInteger(n) && n > 1 && n < 16 ? n : 0; }, leave: (n) => put('fo.tour', n) };        // whether the walk through the simulation has opened by itself, and the page to go on with
export const last = { get: () => get('fo.last', null), set: (id) => put('fo.last', id) };

export function link(e, b) {
  const d = diff(e, b), q = new URLSearchParams({ e: e.id }); for (const k in d.parts) q.set(k, d.parts[k]); for (const k in d.tune) q.set(k, d.tune[k]);
  return `#${q}`;
}
export function fromLink(hash, engines) {
  const q = new URLSearchParams(hash.replace(/^#/, '')), e = engines.find((x) => x.id === q.get('e')); if (!e) return null;
  const b = stockBuild(e), whole = { manifold: 2, cat: 2, mid: 3, muffler: 3, exit: 2, valve: 2, metal: 2, intake: 1 };
  for (const [k, v] of q) { const n = Number(v); if (!Number.isFinite(n)) continue; if (k in whole) b.parts[k] = Math.max(0, Math.min(whole[k], Math.round(n))); else if (k === 'pipe' || k === 'tip') b.parts[k] = Math.max(0.6, Math.min(1.6, n)); else if (k in RANGE) { const [lo, hi] = RANGE[k](e); b.tune[k] = Math.max(lo, Math.min(hi, n)); } else if (k in e.tune && k !== 'e') b.tune[k] = Math.max(0, Math.min(k === 'bov' ? 3 : 2, Math.round(n))); }
  return { engine: e, build: b };
}
// How far each tune slider goes, for this engine.
export const RANGE = {
  idle: (e) => [e.tune.idle * 0.75, e.tune.idle * (e.hitMiss ? 1.15 : 1.8)], redline: (e) => [e.tune.redline * (e.hitMiss ? 0.85 : 0.6), e.tune.redline * 1.25], boost: (e) => [e.uniflow ? e.tune.boost * 0.5 : 0, Math.max(e.uniflow ? 0 : 1, e.tune.boost * 1.8, ...e.kits.map((k) => (k.tune.boost || 0) * 1.15))], spool: () => [0.2, 2.2], whistle: () => [0, 2.5],
  crackle: () => [0, 1.6], popLoud: () => [0, 2.5], popSharp: (e) => (e.flap ? [0.25, 1.3] : [0.35, 2.5]), popWindow: () => [0.3, 8], popFrom: () => [0.05, 0.8], brap: () => [0, 1], launch: () => [0.05, 0.95], lope: () => [0, 1], flywheel: () => [0.4, 2], finalDrive: () => [0.7, 1.5],
};

export const quizBest = { get: (k) => get('fo.quiz', {})[k] || 0, set: (k, v) => { const q = get('fo.quiz', {}); if (v > (q[k] || 0)) { q[k] = v; put('fo.quiz', q); return true; } return false; } };
export const daily = { get: () => get('fo.daily', null), set: (v) => put('fo.daily', v) };
