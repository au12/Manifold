// The shaders of web/public/js/gl.js in Metal's language, line for line. tests/phone.test.mjs checks that the numbers
// in them are still the web's. Compiled when the app starts, so building the app doesn't need Apple's shader compiler.
#pragma once
static const char *const MSL = R"msl(
#include <metal_stdlib>
using namespace metal;
struct Vert { packed_float3 p; packed_float3 n; float u; };
struct Eye { float4x4 vp; float4 eye, sun; };
struct Part { float4x4 model; float4 color, emit, hot, how; float wave[8]; };     // hot: from, to, id, rough. how: waveOn, cold, soft
struct Mid { float4 at [[position]]; float3 vn, vw; float vu; };
constexpr sampler smooth_(filter::linear, address::clamp_to_edge), exact(filter::nearest, address::clamp_to_edge);

vertex Mid VS(uint i [[vertex_id]], const device Vert *v [[buffer(0)]], constant Eye &e [[buffer(1)]], constant Part &d [[buffer(2)]]) {
  Mid o; float4 w = d.model * float4(float3(v[i].p),1.); o.vw = w.xyz; o.vn = float3x3(d.model[0].xyz, d.model[1].xyz, d.model[2].xyz) * float3(v[i].n); o.vu = v[i].u; o.at = e.vp * w; o.at.z = (o.at.z + o.at.w) * .5; return o; }

//FS
struct Three { float4 c [[color(0)]]; float4 n [[color(1)]]; float4 e [[color(2)]]; };
static float3 heat(float t){ t = clamp(t,0.,1.);
  float3 c = mix(float3(0.), float3(.52,.09,.03), smoothstep(.0,.34,t)); c = mix(c, float3(.95,.34,.08), smoothstep(.30,.58,t));
  c = mix(c, float3(1.,.70,.28), smoothstep(.55,.80,t)); return mix(c, float3(1.,.96,.86), smoothstep(.78,1.,t)); }
static float w(constant float *wave, float u){ float f = clamp(u,0.,.9999)*8.-.5; int i = int(floor(f)); float t = f-float(i); return mix(wave[clamp(i,0,7)], wave[clamp(i+1,0,7)], t); }
fragment Three FS(Mid in [[stage_in]], constant Eye &q [[buffer(1)]], constant Part &d [[buffer(2)]]) {
  float3 sun = q.sun.xyz; float2 hot = d.hot.xy; float vu = in.vu, rough = d.hot.w;
  float3 V = normalize(q.eye.xyz - in.vw), n = normalize(in.vn); if (dot(n,V) < 0.) n = -n;
  float l = dot(n, normalize(sun)) * .5 + .5, s = smoothstep(.18,.34,l)*.34 + smoothstep(.52,.70,l)*.36 + smoothstep(.86,.95,l)*.30;
  float spec = pow(max(dot(reflect(-normalize(sun),n),V),0.), mix(60.,14.,rough)) * mix(.55,.08,rough);
  float3 c = d.color.xyz * (.34 + .74 * s) + spec * float3(1.,.98,.94) * .5;
  c += float3(.10,.13,.15) * pow(1.-max(dot(n,V),0.),3.);
  float3 e = d.emit.xyz; float h = mix(hot.x,hot.y,clamp(vu,0.,1.));
  c *= 1. - .80 * smoothstep(.12,.55,h); if (h > .2) e += heat(h*.86) * smoothstep(.2,.62,h) * h * (.72 + .45*s);
  if (d.how.x > .5) { float a = w(d.wave,vu), k = max(a,0.) / (1. + .55*max(a,0.)); float r = clamp(-a,0.,1.);
    e += d.how.y > .5 ? float3(.40,.72,.86) * k * .8 : heat(.40 + .5*k) * k * 1.3; e += float3(.10,.24,.34) * r * .8; }
  Three o; o.c = float4(c, 1.); o.n = float4(n * .5 + .5, d.hot.z); o.e = float4(e, 1.); return o; }

//SHELL
struct Two { float4 n [[color(0)]]; float4 f [[color(1)]]; };
fragment Two SHELL(Mid in [[stage_in]], constant Eye &q [[buffer(1)]], constant Part &d [[buffer(2)]]) {
  float3 V = normalize(q.eye.xyz - in.vw), n = normalize(in.vn); float f = 1. - abs(dot(n,V)); if (dot(n,V) < 0.) n = -n; Two o; o.n = float4(n*.5+.5, d.hot.z); o.f = float4(float3(.55,.66,.70) * (.035 + .16*f*f), 1.); return o; }

//GLOW
fragment float4 GLOW(Mid in [[stage_in]], constant Eye &q [[buffer(1)]], constant Part &d [[buffer(2)]]) {
  float soft = d.how.z; float3 V = normalize(q.eye.xyz - in.vw); float f = abs(dot(normalize(in.vn),V)); if (soft > 1.5) f = min(1., f / max(.2, length(cross(normalize(d.model[1].xyz), V)))); return float4(d.color.xyz * mix(1., pow(f,1.6), soft) * (soft > 1.5 ? (1.-clamp(in.vu,0.,1.)) : 1.), 1.); }

//QUAD
struct Flat { float4 at [[position]]; float2 uv; };
vertex Flat QUAD(uint i [[vertex_id]], constant float2 &part [[buffer(0)]]) { float2 p = float2(float((i<<1)&2), float(i&2)); Flat o; o.uv = float2(p.x, 1.-p.y) * part; o.at = float4(p*2.-1.,0.,1.); return o; }

//BLUR
fragment float4 BLUR(Flat in [[stage_in]], texture2d<float> t [[texture(0)]], constant float2 &d [[buffer(0)]]) {
  float2 uv = in.uv; float3 c = t.sample(smooth_,uv).rgb*.227; c += (t.sample(smooth_,uv+d*1.385).rgb+t.sample(smooth_,uv-d*1.385).rgb)*.316; c += (t.sample(smooth_,uv+d*3.231).rgb+t.sample(smooth_,uv-d*3.231).rgb)*.0703; return float4(c,1.); }

//FINAL
struct Last { float2 px; float ink, ghost, reveal; };
#define GET(t,p) t.sample(smooth_,p,level(0.))
static float near(depth2d<float> d, float2 p){ return 60. - d.sample(exact,p,level(0)) * 59.9; }
static float edge(texture2d<float> n, depth2d<float> d, float2 p, float2 h, float2 v, thread float &fill, thread float &w){
  float4 a = GET(n,p), r = GET(n,p+h) - a, t = GET(n,p+v) - a, l = GET(n,p-h) - a, b = GET(n,p-v) - a; fill = step(.002,a.a);
  if (max(max(abs(r.a),abs(t.a)),max(abs(l.a),abs(b.a))) >= .002) return 1.; if (a.a < .002) return 0.;
  if (w == 0.) w = near(d,p); float4 z = abs(1. - w / float4(near(d,p+h),near(d,p+v),near(d,p-h),near(d,p-v)));
  float bend = sqrt(max(max(dot(r.rgb,r.rgb),dot(t.rgb,t.rgb)),max(dot(l.rgb,l.rgb),dot(b.rgb,b.rgb))));
  return max(smoothstep(.275,.475,bend) * .8, smoothstep(.016667,.033333,max(max(z.x,z.y),max(z.z,z.w)))); }
fragment float4 FINAL(Flat in [[stage_in]], constant Last &q [[buffer(0)]], texture2d<float> tC [[texture(0)]], texture2d<float> tN [[texture(1)]], texture2d<float> tE [[texture(2)]], depth2d<float> tD [[texture(3)]],
    texture2d<float> sN [[texture(4)]], texture2d<float> sF [[texture(5)]], depth2d<float> sD [[texture(6)]], texture2d<float> b1 [[texture(7)]], texture2d<float> b2 [[texture(8)]]) {
  float2 uv = in.uv, px = q.px; float ink = q.ink, ghost = q.ghost;
  float2 p = uv, h = float2(px.x,0.), v = float2(0.,px.y);
  float f, g = 0., s = 0., w = 0., y = 0., e = edge(tN,tD,p,h,v,f,w) * ink, a = max(f,e); float3 c = float3(0.), em = GET(tE,p).rgb, bl = b1.sample(smooth_,uv,level(0.)).rgb * .55 + b2.sample(smooth_,uv,level(0.)).rgb * .85;
  if (f > 0.) { c = GET(tC,p).rgb; if (w == 0.) w = near(tD,p); y = near(sD,p); }
  c = mix(c, float3(.8556,.8464,.8096), e) + em;
  if (f == 0. || 6. / y <= 6. / w + .015) s = edge(sN,sD,p,h,v,g,y) * ghost;
  c = mix(c, float3(.74,.80,.82), s * .55); a = max(a, s * .5); if (g > 0.) { float3 fl = GET(sF,p).rgb * ghost; c += fl; a = max(a, max(fl.r,fl.b)); }
  c += bl; a = max(a, max(max(bl.r,max(bl.g,bl.b)), max(em.r,max(em.g,em.b))));
  c = c / (1. + .18*max(c.r,max(c.g,c.b)));
  return float4(c, min(a,1.)) * q.reveal; }

//INK
struct Dot { float4 at [[position]]; float4 k; };
struct Corner { packed_float2 p; packed_uchar4 c; };
vertex Dot INKV(uint i [[vertex_id]], const device Corner *v [[buffer(0)]]) { Dot o; o.at = float4(float2(v[i].p),0.,1.); o.k = float4(uchar4(v[i].c)) / 255.; return o; }
fragment float4 INK(Dot in [[stage_in]]) { return in.k; }
)msl";
