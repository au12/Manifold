// The iPhone's shaders are the web's, translated by hand. Here both are turned into C++ (metal.hpp has the few things that need meaning), compiled
// side by side and run on the same made-up points. Finds a slip in Metal's language, and a wrong number or sign, without a Mac.
import { execFile } from 'node:child_process';
import { readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { promisify } from 'node:util';

const here = fileURLToPath(new URL('.', import.meta.url)), run = promisify(execFile);
// What both languages share: parts of a vector, and numbers that are floats.
const plain = (t) => t.replace(/\/\/.*/g, '').replace(/(\w+)\.([xy])z = ([^;]+);/g, '{ const float2 q_ = $3; $1.$2 = q_.x; $1.z = q_.y; }').replace(/\.(xyz|yzx|rgb|xz|xy|yz|zy|zw)\b/g, '.$1_()').replace(/(?<![\w.])(\d*\.\d+|\d+\.(?!\d)|\d+e-?\d+)/g, '$1f');
const web = (t, moving) => plain(t.replace(/#version.*\n/, '').replace(/#ifdef MOVING\n([^]*?)#endif\n/g, moving ? '$1' : '').replace(/\n  HERE\n/, '\n  vec2 p = uv, h = vec2(px.x,0.), v = vec2(0.,px.y);\n').replace(/#define .*\n/g, '').replace(/precision [^;]*;/g, '').replace(/layout\([^)]*\)/g, '').replace(/\b(?:in)?out float (\w+)/g, 'float &$1').replace(/\b(in|out|uniform) /g, '')
  .replace(/texelFetch\((\w+), ivec2\(gl_FragCoord\.xy\), 0\)\.r/g, '$1.depth').replace(/gl_FragCoord\.w/g, 'fragW').replace(/\b(?:GET|texture)\((\w+),/g, '$1.at(').replace(/textureLod\((\w+),([^;]*?),0\.\)/g, '$1.at($2)').replace(/void main\(\)/, 'void go()').replace(/discard;/g, 'return;').replace(/sampler2D /g, 'Picture ').replace(/\bmat4 /g, 'float4x4 ').replace(/\bi?vec([234])/g, 'float$1').replace(/\batan\(/g, 'atan2('));
const metal = (t) => plain(t.replace(/\[\[[^\]]*\]\]/g, '').replace(/\bconstant bool /g, 'bool ').replace(/#define GET.*/, '#define GET(t,p) t.at(p)').replace(/\b(fragment|static|thread) /g, '').replace(/\bconstant /g, 'const ').replace(/texture2d<float>/g, 'Picture').replace(/depth2d<float>/g, 'Depths').replace(/uint2\(in\.at\.xy\)/g, '0'));

export async function compareShaders(SHADERS, msl, out, cxx = 'c++', points = 100000) {
  const names = ['FS', 'SHELL', 'GLOW', 'GAS', 'BLUR', 'FINAL', 'MOVING', 'MOMENT', 'MERGE', 'SMOOTH', 'COPY'], body = msl.slice(msl.indexOf('//FS\n'), msl.indexOf('//INK\n')).replace(/\nvertex .*/g, '');
  writeFileSync(join(out, 'shaders.cpp'), `#include "metal.hpp"
${names.map((n) => `namespace web_${n} { float fragW; ${/HERE/.test(SHADERS[n] || SHADERS.FINAL) ? 'float2 px;' : ''} ${web(SHADERS[n] || SHADERS.FINAL, n === 'MOVING')} }`).join('\n')}
namespace phone { enum { smooth_, exact }; struct Eye { float4x4 vp; float4 eye, sun; }; struct Part { float4x4 model; float4 color, hot, how; float wave[8]; float4 g[8]; }; struct Mid { float4 at; float3 vn, vw; float vu; };
${metal(body)} }
static uint32_t dice = 2463534242u;
static float u(float a = 0, float b = 1) { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return a + (b - a) * static_cast<float>(dice >> 8) / 16777216.f; }
static float3 u3(float a, float b) { const float x = u(a, b), y = u(a, b), z = u(a, b); return {x, y, z}; }
static float4 u4(float a, float b) { const float3 v = u3(a, b); return {v, u(a, b)}; }
int main() {
  float worst[${names.length}] = {}; int lit[${names.length}] = {}; const auto same = [&](int k, float4 a, float4 b) { float most = 0; for (int i = 0; i < 4; ++i) { const float d = std::fabs(a[i] - b[i]); worst[k] = d <= worst[k] ? worst[k] : std::isfinite(d) ? d : 1e9f; most = std::max(most, std::fabs(a[i])); } lit[k] += most > 0.01f; };
  for (int n = 0; n < ${points}; ++n) {
    phone::Eye q; phone::Part d; phone::Mid in; const float3 eye(u(-3, 3), u(0, 3), u(3, 6)); q.eye = float4(eye, 0); q.sun = u4(-1, 1); q.sun.y = 1;
    d.model[0] = {u(.3f, .5f), u(-.1f, .1f), 0, 0}; d.model[1] = {u(-.1f, .1f), u(.3f, 1), 0, 0}; d.model[2] = {0, u(-.1f, .1f), u(.3f, .5f), 0}; d.model[3] = {u(-.2f, .2f), u(-.6f, 0), u(-.2f, .2f), 1};
    { const float r = std::sqrt(u()), a = u(0, 6.28f); in.vw = (d.model[0] * (r * std::cos(a)) + d.model[1] * u() + d.model[2] * (r * std::sin(a)) + d.model[3]).xyz_(); } in.vn = u3(-1, 1); in.vu = u(); const float away = length(in.vw - eye); in.at = {8, 8, .5f, 1 / away};
    d.color = u4(0, 1); d.hot = u4(0, 1); d.how = {n % 3 ? 1.f : 0.f, n % 2 ? 1.f : 0.f, n % 5 < 2 ? 2.f : u(), 0}; for (float &w : d.wave) w = u(-1, 2);
    phone::Part near = d; near.g[0] = {u(0, 2), u(0, 2), u(0, 2), n % 3 ? u(1, 40) : 0}; near.g[1] = {u(-.4f, .4f), u(-.4f, .4f), u(-.4f, .4f), u()}; near.g[2] = {n % 2 ? u(0, .88f) : 0, 0, 0, 0};
    // a cylinder, a port, a rotor's chamber or a spark, at speed or not, with some of its air or fire missing
    const int kind = n % 4; const float a = u(0, 6.28f); d.g[0] = {u() < .3f ? 0 : u(), u() < .3f ? 9 : u(0, 4), u(0, 6), u(0, 4)}; d.g[1] = {u() < .3f ? 0 : u(), u(), u(0, 2), kind == 2 || u() < .7f ? u(0, .8f) : -7}; d.g[2] = {u(0, 4), u(0, 5), u() < .5f ? 0 : u(), u(0, 4)};
    for (int k : {3, 4}) d.g[k] = {u(-.5f, .5f), .42f, u(-.6f, .6f), u(-.4f, .4f)}; d.g[5] = {u(-.3f, .3f), -.1f, u(-.3f, .3f), u(0, 90)}; d.g[6] = {static_cast<float>(kind), n % 5 < 2 ? 14.f : n % 5 < 4 ? 6.f : 3.f, n % 7 ? u() : 0, kind == 1 ? 6 : u(.2f, 4)}; if (kind) d.g[7] = {u(-.12f, .12f), u(-.12f, .12f), std::cos(a), std::sin(a)}; else d.g[7] = {u(0, 90), n % 8 ? 0.f : 1.f, u(), 0};
    Depths solid; solid.depth = (60 - 6 / (away * u(.85f, 1.4f))) / 59.9f;
    { namespace w = web_FS; w::vn = in.vn; w::vw = in.vw; w::vu = in.vu; w::eye = eye; w::sun = q.sun.xyz_(); w::color = d.color.xyz_(); w::hot = d.hot.xy_(); w::id = d.hot.z; w::rough = d.hot.w; w::waveOn = d.how.x; w::cold = d.how.y; std::copy(d.wave, d.wave + 8, w::wave); std::copy(near.g, near.g + 3, w::lamp); w::go(); const phone::Three t = phone::FS(in, q, near); same(0, w::oC, t.c); same(0, w::oN, t.n); same(0, w::oE, t.e); }
    { namespace w = web_SHELL; w::vn = in.vn; w::vw = in.vw; w::eye = eye; w::id = d.hot.z; w::go(); const phone::Two t = phone::SHELL(in, q, d); same(1, w::oN, t.n); same(1, w::oF, t.f); }
    { namespace w = web_GLOW; w::vn = in.vn; w::vw = in.vw; w::vu = in.vu; w::eye = eye; w::model = d.model; w::color = d.color.xyz_(); w::soft = d.how.z; w::go(); same(2, w::o, phone::GLOW(in, q, d).e); }
    { namespace w = web_GAS; w::vn = in.vn; w::vw = in.vw; w::vu = in.vu; w::eye = eye; w::model = d.model; std::copy(d.g, d.g + 8, w::g); w::tD = solid; w::fragW = in.at.w; w::o = float4(0.f); w::go(); same(3, w::o, phone::GAS(in, q, d, solid)); }
    Picture p[10]; for (int k = 0; k < 10; ++k) { p[k].seed = k + (k > 6) * 2; if (k == 2 || k > 3) p[k].bright = n % 2 ? 1.f : 0.02f; } Depths front, back; front.seed = 7; back.seed = 8; phone::Flat f; f.uv = {u(), u()}; const float2 px(u(0, .05f), u(0, .05f)); const phone::Last z{px, u(), u(), u()}; const phone::Turn y{px, z.ink, u(), u(1, 9)};
    { namespace w = web_BLUR; w::uv = f.uv; w::t = p[0]; w::d = px; w::go(); same(4, w::o, phone::BLUR(f, p[0], px)); }
#define LAST(W, AT) { namespace w = W; w::uv = f.uv; w::px = px; w::ink = z.ink; w::ghost = z.ghost; w::reveal = z.reveal; w::tC = p[0]; w::tN = p[1]; w::tE = p[2]; w::tD = front; w::sN = p[3]; w::sF = p[4]; w::sD = back; w::b1 = p[5]; w::b2 = p[6]; w::mC = p[7]; w::mE = p[8]; w::mI = p[9]; w::go(); phone::moving = AT == 6; same(AT, w::o, phone::FINAL(f, z, p[0], p[1], p[2], front, p[3], p[4], back, p[5], p[6], p[7], p[8], p[9])); }
    LAST(web_FINAL, 5) LAST(web_MOVING, 6)
    { namespace w = web_MOMENT; w::uv = f.uv; w::px = px; w::share = y.share; w::flash = y.flash; w::tC = p[0]; w::tN = p[1]; w::tE = p[2]; w::tD = front; w::sD = back; w::go(); const phone::Sum t = phone::MOMENT(f, y, p[0], p[1], p[2], front, back); same(7, w::o, t.o); same(7, w::l, t.l); same(7, w::i, t.i); }
    { namespace w = web_MERGE; w::uv = f.uv; w::mC = p[7]; w::mE = p[8]; w::go(); same(8, w::o, phone::MERGE(f, p[7], p[8])); }
    { namespace w = web_SMOOTH; const float2 one(1 / 24.f, 1 / 24.f); w::uv = f.uv; w::px = one; w::t = p[n % 7]; w::go(); same(9, w::o, phone::SMOOTH(f, p[n % 7], one)); }
    { namespace w = web_COPY; w::uv = f.uv; w::t = p[0]; w::go(); same(10, w::o, phone::COPY(f, p[0])); }
  }
  for (int k = 0; k < ${names.length}; ++k) std::printf("%d %g\\n", lit[k], worst[k]);
}
`);
  await run(cxx, ['-std=c++17', '-O1', '-w', '-I', here, join(out, 'shaders.cpp'), '-o', join(out, 'shaders')]); const { stdout } = await run(join(out, 'shaders')); return stdout.trim().split('\n').map((l, k) => { const [lit, worst] = l.split(' ').map(Number); return { name: names[k], lit, worst }; });
}
if (process.argv[1] === fileURLToPath(import.meta.url)) { globalThis.addEventListener ||= () => {}; const { SHADERS } = await import('../web/public/js/gl.js'); console.table(await compareShaders(SHADERS, readFileSync(join(here, '../apps/ios/Manifold/Sources/Shaders.h'), 'utf8'), join(here, '../build/phone'))); }
