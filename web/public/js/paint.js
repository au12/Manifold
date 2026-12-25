// Flat shapes with a colour at every corner: the floor under the engine, and the sparks over it. They are drawn into
// the engine's own picture, so the browser has one canvas to show instead of two. After Painter in apps/phone/stage.hpp.
const VERT = `#version 300 es
layout(location=0) in vec2 at; layout(location=1) in vec2 uv; layout(location=2) in vec4 ink; out vec2 t; out vec4 c;
void main(){ t = uv; c = ink; gl_Position = vec4(at, 0., 1.); }`;
const FRAG = `#version 300 es
precision highp float; precision highp sampler2D; uniform sampler2D letters; in vec2 t; in vec4 c; out vec4 o;
void main(){ o = c * texture(letters, t).a; }`;
const STEP = 16, AW = 1024, AH = 128;                       // bytes in a corner; the sheet with the digits on it

// A colour as one number, multiplied by its alpha. r, g, b from 0 to 255, a from 0 to 1.
const byte = (v) => (v < 0 ? 0 : v > 255 ? 255 : v + 0.5) & 255;
export const rgba = (r, g, b, a = 1) => { a = a < 0 ? 0 : a > 1 ? 1 : a; return (byte(r * a) | byte(g * a) << 8 | byte(b * a) << 16 | byte(255 * a) << 24) >>> 0; };
export const tint = (c, a = 1) => rgba(c[0] * 255, c[1] * 255, c[2] * 255, a);
export const fade = (i, k) => { k = k < 0 ? 0 : k > 1 ? 1 : k; return (((i & 255) * k + 0.5) & 255 | ((i >>> 8 & 255) * k + 0.5 & 255) << 8 | ((i >>> 16 & 255) * k + 0.5 & 255) << 16 | ((i >>> 24) * k + 0.5 & 255) << 24) >>> 0; };
const half = (a, b, k = 0.5) => { const q = 1 - k; return (((a & 255) * q + (b & 255) * k + 0.5) & 255 | ((a >>> 8 & 255) * q + (b >>> 8 & 255) * k + 0.5 & 255) << 8 | ((a >>> 16 & 255) * q + (b >>> 16 & 255) * k + 0.5 & 255) << 16 | ((a >>> 24) * q + (b >>> 24) * k + 0.5 & 255) << 24) >>> 0; };

const css = (c) => { const a = (c >>> 24) || 1; return `rgba(${(c & 255) * 255 / a | 0},${(c >>> 8 & 255) * 255 / a | 0},${(c >>> 16 & 255) * 255 / a | 0},${(c >>> 24) / 255})`; };

// The ten digits, drawn once. Shared by every painter on the page.
let sheet = null;
function digits() {
  if (sheet) return sheet; const c = document.createElement('canvas'); c.width = AW; c.height = AH; const x = c.getContext('2d'), size = 104; x.fillStyle = '#fff'; x.fillRect(0, 0, 16, AH); x.font = `600 ${size}px "Barlow Condensed"`; x.textBaseline = 'alphabetic';
  const cap = x.measureText('0').actualBoundingBoxAscent || size * 0.7, at = []; let X = 32; for (let k = 0; k < 10; k++) { const w = x.measureText(String(k)).width; x.fillText(String(k), X, 12 + cap); at.push([X, w]); X += Math.ceil(w) + 16; }
  return (sheet = { c, at, size, cap });
}

export class Painter {
  constructor() { this.room = 0; this.grow(6000); this.n = 0; this.px = 1; }
  grow(n) { const old = this.f, was = this.n; this.room = n; this.buf = new ArrayBuffer(n * STEP); this.f = new Float32Array(this.buf); this.h = new Uint16Array(this.buf); this.i = new Uint32Array(this.buf); if (old && was) this.f.set(old.subarray(0, was * STEP / 4)); }
  // Sizes are in CSS pixels; px is one device pixel in them.
  begin(W, H, px) { if (this.flat) this.flat.over.length = 0; this.n = 0; this.sx = 2 / W; this.sy = -2 / H; this.px = px; this.W = W; this.H = H; }
  put(x, y, ink, u = 512, v = 32768) { if (this.n === this.room) this.grow(this.room * 2); const k = this.n++ * 4; this.f[k] = x * this.sx - 1; this.f[k + 1] = y * this.sy + 1; this.h[k * 2 + 4] = u; this.h[k * 2 + 5] = v; this.i[k + 3] = ink; }
  tri(ax, ay, bx, by, cx, cy, i, j, k) { this.put(ax, ay, i); this.put(bx, by, j); this.put(cx, cy, k); }
  quad(ax, ay, bx, by, cx, cy, dx, dy, i, j, k, l) { this.tri(ax, ay, bx, by, cx, cy, i, j, k); this.tri(ax, ay, cx, cy, dx, dy, i, k, l); }
  // A line, soft by one device pixel on both sides.
  line(ax, ay, bx, by, w, i, j = i) {
    const dx = bx - ax, dy = by - ay, l = Math.hypot(dx, dy); if (l < 1e-6) return; const nx = -dy / l, ny = dx / l, { px } = this, h = Math.max(w, px) / 2, o = h + px / 2, m = Math.max(0, h - px / 2); if (w < px) { i = fade(i, w / px); j = fade(j, w / px); }
    this.quad(ax - nx * o, ay - ny * o, bx - nx * o, by - ny * o, bx - nx * m, by - ny * m, ax - nx * m, ay - ny * m, 0, 0, j, i);
    this.quad(ax - nx * m, ay - ny * m, bx - nx * m, by - ny * m, bx + nx * m, by + ny * m, ax + nx * m, ay + ny * m, i, j, j, i);
    this.quad(ax + nx * m, ay + ny * m, bx + nx * m, by + ny * m, bx + nx * o, by + ny * o, ax + nx * o, ay + ny * o, i, j, 0, 0);
  }
  // A strip between two rows of n points [x, y, x, y, ...], every step with a colour of its own.
  band(P, Q, C, n) {
    for (let k = 0; k + 1 < n; k++) { const a = k * 2, b = a + 2; this.quad(P[a], P[a + 1], P[b], P[b + 1], Q[b], Q[b + 1], Q[a], Q[a + 1], C[k], C[k + 1], C[k + 1], C[k]); this.edge(P, Q, a, b, C[k], C[k + 1]); this.edge(Q, P, a, b, C[k], C[k + 1]); }
  }
  edge(P, Q, a, b, i, j) { const { px } = this, ux = P[a] - Q[a], uy = P[a + 1] - Q[a + 1], l = px / Math.max(1e-6, Math.hypot(ux, uy)), vx = P[b] - Q[b], vy = P[b + 1] - Q[b + 1], m = px / Math.max(1e-6, Math.hypot(vx, vy)); this.quad(P[a], P[a + 1], P[b], P[b + 1], P[b] + vx * m, P[b + 1] + vy * m, P[a] + ux * l, P[a + 1] + uy * l, i, j, 0, 0); }
  // Light pooling in an ellipse, from the middle out through three colours to nothing.
  pool(cx, cy, rx, ry, inner, mid, out) {
    if (this.flat) { this.flat.under = (x) => { const g = x.createRadialGradient(0, 0, 0, 0, 0, 1); g.addColorStop(0, css(inner)); g.addColorStop(0.55, css(mid)); g.addColorStop(1, 'transparent'); x.save(); x.translate(cx, cy); x.scale(rx, ry); x.fillStyle = g; x.fillRect(-1, -1, 2, 2); x.restore(); }; return; }
    const n = 48, a = half(inner, mid, 0.42), far = half(mid, out, 0.62), R = [0, 0.26, 0.55, 0.78, 1], I = [inner, a, mid, far, 0]; let ox = 1, oy = 0;
    for (let k = 1; k <= n; k++) { const t = k / n * Math.PI * 2, nx = Math.cos(t), ny = Math.sin(t); for (let q = 0; q < 4; q++) { const r = R[q], s = R[q + 1]; this.quad(cx + ox * rx * r, cy + oy * ry * r, cx + nx * rx * r, cy + ny * ry * r, cx + nx * rx * s, cy + ny * ry * s, cx + ox * rx * s, cy + oy * ry * s, I[q], I[q], I[q + 1], I[q + 1]); } ox = nx; oy = ny; }
  }
  // A whole number, centred on a point.
  number(n, x, y, size, ink) {
    if (this.flat) { this.flat.over.push([n, x, y, size, ink]); return; }
    const { at, size: S, cap } = digits(), t = String(n), k = size / S; let w = 0; for (let q = 0; q < t.length; q++) w += at[t.charCodeAt(q) - 48][1]; let X = x - w * k / 2; const y0 = y - (cap / 2 + 6) * k, y1 = y + (cap / 2 + 6) * k, U = 65535 / AW, V = 65535 / AH, v0 = 6 * V, v1 = (18 + cap) * V;
    for (let q = 0; q < t.length; q++) { const [u, wide] = at[t.charCodeAt(q) - 48], x0 = X - 6 * k, x1 = X + (wide + 6) * k, u0 = (u - 6) * U, u1 = (u + wide + 6) * U; this.put(x0, y0, ink, u0, v0); this.put(x1, y0, ink, u1, v0); this.put(x1, y1, ink, u1, v1); this.put(x0, y0, ink, u0, v0); this.put(x1, y1, ink, u1, v1); this.put(x0, y1, ink, u0, v1); X += wide * k; }
  }

  // Everything put down since begin(), in one go. gl expects a pass that blends colours multiplied by their alpha.
  draw(gl) {
    if (!this.n) return; if (this.gl !== gl) this.make(gl); if (!this.p) return;
    gl.useProgram(this.p); gl.bindVertexArray(this.vao); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, this.tex); gl.bindBuffer(gl.ARRAY_BUFFER, this.vbo);
    gl.bufferData(gl.ARRAY_BUFFER, this.f, gl.STREAM_DRAW, 0, this.n * STEP / 4); gl.drawArrays(gl.TRIANGLES, 0, this.n); gl.bindVertexArray(null);
  }
  lost() { this.gl = null; }                                                    // after the browser took the graphics away
  make(gl) {
    this.gl = gl; const sh = (t, src) => { const s = gl.createShader(t); gl.shaderSource(s, src); gl.compileShader(s); return s; }, p = gl.createProgram(); gl.attachShader(p, sh(gl.VERTEX_SHADER, VERT)); gl.attachShader(p, sh(gl.FRAGMENT_SHADER, FRAG)); gl.linkProgram(p); this.p = gl.getProgramParameter(p, gl.LINK_STATUS) ? p : null; if (!this.p) return;
    gl.useProgram(p); gl.uniform1i(gl.getUniformLocation(p, 'letters'), 0); this.vao = gl.createVertexArray(); this.vbo = gl.createBuffer(); gl.bindVertexArray(this.vao); gl.bindBuffer(gl.ARRAY_BUFFER, this.vbo);
    gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 2, gl.FLOAT, false, STEP, 0); gl.enableVertexAttribArray(1); gl.vertexAttribPointer(1, 2, gl.UNSIGNED_SHORT, true, STEP, 8); gl.enableVertexAttribArray(2); gl.vertexAttribPointer(2, 4, gl.UNSIGNED_BYTE, true, STEP, 12); gl.bindVertexArray(null);
    this.tex = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, this.tex); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, true); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, digits().c); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false); gl.generateMipmap(gl.TEXTURE_2D);
    for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v);
  }
  // Without WebGL (flat is { over: [] }): the same triangles on an ordinary canvas, each in one colour, with real light and letters.
  plain(x, scale) {
    const { f, i, n, sx, sy } = this; x.setTransform(scale, 0, 0, scale, 0, 0); this.flat.under?.(x); const px = (k) => (f[k * 4] + 1) / sx, py = (k) => (f[k * 4 + 1] - 1) / sy;
    for (let k = 0; k < n; k += 3) { const c = half(half(i[k * 4 + 3], i[k * 4 + 7]), i[k * 4 + 11], 1 / 3); if (c >>> 24 < 10) continue; x.fillStyle = css(c); x.beginPath(); x.moveTo(px(k), py(k)); x.lineTo(px(k + 1), py(k + 1)); x.lineTo(px(k + 2), py(k + 2)); x.fill(); }
    x.textAlign = 'center'; x.textBaseline = 'middle'; for (const [t, X, Y, size, ink] of this.flat.over) { x.font = `600 ${size}px "Barlow Condensed"`; x.fillStyle = css(ink); x.fillText(t, X, Y); }
  }
}
