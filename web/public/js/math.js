export const add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
export const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
export const mul = (a, k) => [a[0] * k, a[1] * k, a[2] * k];
export const mad = (a, b, k) => [a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k];
export const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
export const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
export const len = (a) => Math.hypot(a[0], a[1], a[2]);
export const norm = (a) => { const l = len(a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };
export const mix = (a, b, t) => a + (b - a) * t;
export const mix3 = (a, b, t) => [mix(a[0], b[0], t), mix(a[1], b[1], t), mix(a[2], b[2], t)];
export const clamp = (x, a = 0, b = 1) => (x < a ? a : x > b ? b : x);
export const smooth = (x) => { x = clamp(x); return x * x * (3 - 2 * x); };
export const RAD = Math.PI / 180;
// The outline round a cloud of [x, y] points, counter-clockwise.
export function hull(points) {
  const p = [...points].sort((a, b) => a[0] - b[0] || a[1] - b[1]), half = (l) => { const o = []; for (const q of l) { while (o.length > 1 && (o.at(-1)[0] - o.at(-2)[0]) * (q[1] - o.at(-2)[1]) - (o.at(-1)[1] - o.at(-2)[1]) * (q[0] - o.at(-2)[0]) <= 1e-12) o.pop(); o.push(q); } o.pop(); return o; };
  return [...half(p), ...half(p.reverse())];
}

// A matrix from three axes and an origin, column by column.
export function frame(o, x, y, z, m = new Float32Array(16)) {
  m[0] = x[0]; m[1] = x[1]; m[2] = x[2]; m[3] = 0; m[4] = y[0]; m[5] = y[1]; m[6] = y[2]; m[7] = 0;
  m[8] = z[0]; m[9] = z[1]; m[10] = z[2]; m[11] = 0; m[12] = o[0]; m[13] = o[1]; m[14] = o[2]; m[15] = 1; return m;
}
export function times(a, b, m = new Float32Array(16)) {
  for (let c = 0; c < 4; c++) for (let r = 0; r < 4; r++) m[c * 4 + r] = a[r] * b[c * 4] + a[4 + r] * b[c * 4 + 1] + a[8 + r] * b[c * 4 + 2] + a[12 + r] * b[c * 4 + 3];
  return m;
}
export const apply = (m, p) => { const w = m[3] * p[0] + m[7] * p[1] + m[11] * p[2] + m[15]; return [(m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12]) / w, (m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13]) / w, (m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14]) / w, w]; };

// What hot iron looks like: 0 black, 0.35 dull red, 0.6 orange, 0.8 yellow, 1 white.
const HEAT = [[0, 0, 0], [0.16, 0.02, 0.01], [0.52, 0.09, 0.03], [0.86, 0.24, 0.06], [1, 0.48, 0.13], [1, 0.74, 0.34], [1, 0.95, 0.82]];
export function heat(t) { t = clamp(t) * 6; const i = Math.min(5, Math.floor(t)); return mix3(HEAT[i], HEAT[i + 1], t - i); }
// The same times k, into a colour that is already there.
export function heatInto(c, t, k) { t = clamp(t) * 6; const i = Math.min(5, Math.floor(t)), a = HEAT[i], b = HEAT[i + 1]; for (let j = 0; j < 3; j++) c[j] = (a[j] + (b[j] - a[j]) * (t - i)) * k; }
export const css = (c, a = 1) => `rgba(${Math.round(c[0] * 255)},${Math.round(c[1] * 255)},${Math.round(c[2] * 255)},${a})`;
export const heatCss = (t, a) => css(heat(t), a);
