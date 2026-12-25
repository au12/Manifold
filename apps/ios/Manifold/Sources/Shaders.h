// The shaders of web/public/js/gl.js in Metal's language, line for line. tests/phone.test.mjs checks that they still
// give the web's colours. Compiled when the app starts, so building the app doesn't need Apple's shader compiler.
#pragma once
static const char *const MSL = R"msl(
#include <metal_stdlib>
using namespace metal;
struct Vert { packed_float3 p; packed_float3 n; float u; };
struct Eye { float4x4 vp; float4 eye, sun; };
struct Part { float4x4 model; float4 color, hot, how; float wave[8]; float4 g[8]; };     // hot: from, to, id, rough. how: waveOn, cold, soft. g: gas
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
  float3 e = float3(0.); float h = mix(hot.x,hot.y,clamp(vu,0.,1.));
  c *= 1. - .80 * smoothstep(.12,.55,h); if (h > .2) e += heat(h*.86) * smoothstep(.2,.62,h) * h * (.72 + .45*s);
  if (d.how.x > .5) { float a = w(d.wave,vu), k = max(a,0.) / (1. + .55*max(a,0.)); float r = clamp(-a,0.,1.); if (d.how.y < .5) c *= 1. - .70*smoothstep(0.,.60,k);
    e += d.how.y > .5 ? float3(.40,.72,.86) * k * .8 : heat(.40 + .5*k) * k * 1.3; e += float3(.10,.24,.34) * r * .8; }
  Three o; o.c = float4(c, 1.); o.n = float4(n * .5 + .5, d.hot.z); o.e = float4(e, 0.); return o; }

//SHELL
struct Two { float4 n [[color(0)]]; float4 f [[color(1)]]; };
fragment Two SHELL(Mid in [[stage_in]], constant Eye &q [[buffer(1)]], constant Part &d [[buffer(2)]]) {
  float3 V = normalize(q.eye.xyz - in.vw), n = normalize(in.vn); float f = 1. - abs(dot(n,V)); if (dot(n,V) < 0.) n = -n; Two o; o.n = float4(n*.5+.5, d.hot.z); o.f = float4(float3(.55,.66,.70) * (.035 + .16*f*f), 1.); return o; }

//GLOW
struct Light { float4 e [[color(2)]]; };                                          // only the light of the three pictures the solid parts are drawn into
fragment Light GLOW(Mid in [[stage_in]], constant Eye &q [[buffer(1)]], constant Part &d [[buffer(2)]]) {
  float soft = d.how.z; float3 V = normalize(q.eye.xyz - in.vw); float f = abs(dot(normalize(in.vn),V)); if (soft > 1.5) f = min(1., f / max(.2, length(cross(normalize(d.model[1].xyz), V)))); Light o; o.e = float4(d.color.xyz * mix(1., pow(f,1.6), soft) * (soft > 1.5 ? (1.-clamp(in.vu,0.,1.)) : 1.), 1.); return o; }

//GAS
static float3 flame(float t){ t = clamp(t,0.,1.);
  float3 c = mix(float3(0.), float3(.34,.07,.03), smoothstep(0.,.30,t)); c = mix(c, float3(.86,.30,.11), smoothstep(.24,.54,t));
  c = mix(c, float3(1.,.60,.33), smoothstep(.50,.80,t)); return mix(c, float3(1.,.90,.72), smoothstep(.76,1.,t)); }
static float3 stir(float3 q, float a, float t){ float3 f = float3(1.7,1.9,2.3); for (int i = 0; i < 4; i++) { q += a * sin(q.yzx * f + float3(0.,2.1,4.2) + t); f *= 1.83; a *= .56; t *= 1.3; } return q; }
static float strand(float3 q){ return 1. - abs(sin(q.x*3.1+q.z*.7)+sin(q.y*2.7-q.z*.9+1.3))*.5; }
static float2 spin(float2 p, float a){ float c = cos(a), s = sin(a); return float2(p.x*c-p.y*s, p.x*s+p.y*c); }
static float3 way(float3 p, float4 v){ float3 d = p - v.xyz; if (v.w > 0.) d.x -= v.w*clamp(p.x/v.w*1.6,-1.,1.); else if (v.w < 0.) d.z += v.w*clamp(-p.z/v.w*1.6,-1.,1.); return d; }
static float2 turn(float2 v, float2 f){ return float2(dot(v,f), v.y*f.x-v.x*f.y); }
static float3 along(float3 d, float s){ return d/length(d)*2.6 + float3(.5,.9,.3)*(length(d)*.8 + s); }
fragment float4 GAS(Mid in [[stage_in]], constant Eye &from [[buffer(1)]], constant Part &part [[buffer(2)]], depth2d<float> tD [[texture(0)]]) {
  constant float4 *g = part.g; float3 vn = in.vn, vw = in.vw, eye = from.eye.xyz; float vu = in.vu; float2 to = g[7].zw;
  float4 air = g[0], fire = g[1], more = g[2], plug = g[5]; float kind = g[6].x, n = g[6].y, sharp = g[6].z, H = g[6].w; bool rotor = kind > 1.5;
  float far = 6. / (60. - 59.9 * tD.read(uint2(in.at.xy))) * in.at.w;
  float3 e = float3(0.);
  if (kind > .5 && kind < 1.5) {
    if (far < 1.) return float4(0); float3 a = normalize(vn), V = normalize(eye - vw); float f = pow(abs(dot(a,V)),1.3) * smoothstep(0.,.15,vu);
    float v = .5; if (sharp > .01) v = mix(.5, strand(stir(float3(a.x*1.2+a.y*.6, a.z*1.2-a.y*.5, vu*g[6].w) + float3(0.,0.,air.z) + plug.w, .30, 0.)), sharp);
    e = (float3(.30,.62,.86)*air.x*(.16+1.5*v*v*v) + flame(fire.y*(.70+.35*v))*fire.x*(.22+1.6*v*v*v)) * f;
  } else if (kind > 2.5) {
    float3 l = vw - eye, m = part.model[3].xyz - eye, a = normalize(l); float s = dot(m,l)/dot(l,l); if (s > 1. || far < s) return float4(0);
    m = (l*s - m) / length(part.model[0].xyz); l = normalize(part.model[1].xyz - a*dot(part.model[1].xyz,a) + 1e-5); float2 q = float2(dot(m,cross(l,a)), dot(m,l)); float r = length(q), f = 0.;
    for (float i = 0.; i < 6.; i++) { float h = plug.w*7.1 + i*2.4, j = .35 + .6*fract(sin(plug.w*12.9+i*78.2)*437.58); float2 b = spin(q, h); if (b.x > 0. && b.x < j) f += .011 / (.010 + abs(b.y - b.x*(.26*sin(b.x*12.+h*3.)+.12*sin(b.x*31.+h*5.)))) * (1.-b.x/j); }
    e = (float3(.74,.70,1.)*min(f,1.4) + float3(.95,.92,1.)*exp(-r*r*70.)*1.3 + float3(.32,.24,.95)*exp(-r*r*6.)*.40) * air.x * (1.-smoothstep(.7,1.,r));
  } else {
    float3 a = part.model[0].xyz, b = part.model[1].xyz, c = part.model[2].xyz, w = 1. / float3(dot(a,a),dot(b,b),dot(c,c)), h = eye - part.model[3].xyz, l = vw - eye, q = float3(dot(h,a),dot(h,b),dot(h,c))*w, d = float3(dot(l,a),dot(l,b),dot(l,c))*w;
    if (abs(d.y) < 1e-5) d.y = 1e-5; float A = dot(d.xz,d.xz), B = dot(q.xz,d.xz), D = B*B - A*(dot(q.xz,q.xz)-1.); if (D <= 0.) return float4(0); D = sqrt(D);
    float2 y = (float2(0.,1.)-q.y)/d.y; float t0 = max((-B-D)/A, min(y.x,y.y)), t1 = min((D-B)/A, max(y.x,y.y));
    if (rotor) { float2 v = turn(q.xz - g[7].xy, to), w = turn(d.xz, to); float3 a = float3(1.7321*v.x+v.y, 1.7321*v.x-v.y, v.x-.41), b = float3(1.7321*w.x+w.y, 1.7321*w.x-w.y, w.x), t = -a/b;
      for (int i = 0; i < 3; i++) if (b[i] > 0.) t0 = max(t0, t[i]); else t1 = min(t1, t[i]); }
    t0 = max(t0, 0.); t1 = min(t1, far); if (t1 <= t0) return float4(0); float L = length(float3(d.x,d.y*H,d.z))*(t1-t0)/n, thin = 1., sq = 1.5/sqrt(H), full = clamp((more.y-.6)/1.6,0.,1.);
    for (float i = 0.; i < n; i++) {
      float3 p = q + d*(t0+(i+.5)/n*(t1-t0)), em = float3(0.), turned = p; p.y = (p.y-1.)*H; float dim = 0., in_ = 1., core = .60+.46*exp(-1.6*dot(p.xz,p.xz));
      if (rotor) {
        p.y += H*.5; float2 v = turn(p.xz - g[7].xy, to); float s = v.y/1.4546, u = s*s/.0289, face = v.x - .8398*(.5+.235*cos(s*3.1416)-.05*exp(-u*u)), r = length(p.xz);
        in_ = smoothstep(0.,.02,face) * smoothstep(0.,.02,(7.21+(p.x*p.x-p.z*p.z)/(r*r))/8.21-r); if (in_ < .01) continue; turned = float3(v.y,face,p.y)*1.9;
      }
      if (air.x > .003 && sharp < .01) em += float3(.30,.62,.86)*air.x*.42; else if (air.x > .003) {
        float2 m = float2(p.y+H*.5, p.z); m = spin(m, air.w*exp(-dot(m,m)*.9)); float3 s = way(float3(p.x,m.x-H*.5,m.y), g[3]), k = stir((rotor ? turned : along(s,-air.z))+plug.w, .16+.30*smoothstep(.5,2.,length(s)), air.z*.6);
        float v = strand(k), z = strand(k*2.1+2.); em += float3(.30,.62,.86)*air.x*smoothstep(0.,.35,air.y-length(s)*(1.+.25*(v-.5)))*mix(.42, .14+1.6*v*v*v*v*(.35+.65*z), sharp);
      }
      if (fire.x > .003 && sharp < .01) { em += flame(fire.y*core)*(1.25*fire.x*(.75+.22/H)); dim = .45*fire.x; } else if (fire.x > .003 || abs(fire.w) > .003) {
        float3 s = p - plug.xyz, m = s; float r = length(s); if (rotor) m = turned; else { m.xz = spin(m.xz, fire.z/(.45+dot(p.xz,p.xz))); m.y *= sq; } m *= 1.35*pow(r+.12, .75*(smoothstep(.2,1.6,more.y)-1.));
        float jet = fire.w < 0. ? mix(.15+1.1*pow(abs(cos(atan2(s.z,s.x)*fire.w*.5)),3.), 1., full) : 1.;
        if (more.z > .003 && !rotor) m = mix(m, along(way(p,g[4]), more.w), more.z);
        float3 k = stir(m+plug.w, .55, fire.z*1.2); float v = strand(k), z = strand(k*2.3+3.), front = more.x*(1.+.2*(v-.6)) - r, low = .5+.5*sin(k.x*.9+1.)*sin(k.z*.8+plug.w);
        em += float3(.10,.30,.85)*max(fire.w,0.)*(1.5*exp(-front*front*220.) + .10*smoothstep(0.,.3,front));
        float st = mix(.30, pow(v,mix(5.,2.2,full))*(.25+.75*z), sharp), lit = smoothstep(0.,.25,more.y*(.75+.6*low)-r*.9)*fire.x*jet; em += flame(fire.y*mix(core, .62+.45*st, sharp))*mix(1.25, st*2.6+.30*full, sharp)*lit*(.75+.22/H); dim = st*lit*1.5;
      }
      e += em*L*in_*thin; thin *= exp(-L*in_*dim);
    }
    e /= 1.+.7*max(e.r,max(e.g,e.b));
  }
  return float4(e, kind > 2.5 ? min(e.b,1.) : fire.x*pow(fire.y,4.)*.6); }                    // how much of a flash it is: a spark all of it, and gas the more the hotter it is

//QUAD
struct Flat { float4 at [[position]]; float2 uv; };
vertex Flat QUAD(uint i [[vertex_id]], constant float2 &part [[buffer(0)]]) { float2 p = float2(float((i<<1)&2), float(i&2)); Flat o; o.uv = float2(p.x, 1.-p.y) * part; o.at = float4(p*2.-1.,0.,1.); return o; }

//DEEP
struct Deep { float z [[depth(any)]]; };                                          // starts a picture with the depth of another one
fragment Deep DEEP(Flat in [[stage_in]], depth2d<float> t [[texture(0)]]) { Deep o; o.z = t.read(uint2(in.at.xy)); return o; }

//BLUR
fragment float4 BLUR(Flat in [[stage_in]], texture2d<float> t [[texture(0)]], constant float2 &d [[buffer(0)]]) {
  float2 uv = in.uv; float3 c = t.sample(smooth_,uv).rgb*.227; c += (t.sample(smooth_,uv+d*1.385).rgb+t.sample(smooth_,uv-d*1.385).rgb)*.316; c += (t.sample(smooth_,uv+d*3.231).rgb+t.sample(smooth_,uv-d*3.231).rgb)*.0703; return float4(c,1.); }

//LINES
#define GET(t,p) t.sample(smooth_,p,level(0.))
constant float3 LINE = float3(.8556,.8464,.8096);
static float near(depth2d<float> d, float2 p){ return 60. - d.sample(exact,p,level(0)) * 59.9; }
static float edge(texture2d<float> n, depth2d<float> d, float2 p, float2 h, float2 v, thread float &fill, thread float &w){
  float4 a = GET(n,p), r = GET(n,p+h) - a, t = GET(n,p+v) - a, l = GET(n,p-h) - a, b = GET(n,p-v) - a; fill = step(.002,a.a);
  if (max(max(abs(r.a),abs(t.a)),max(abs(l.a),abs(b.a))) >= .002) return 1.; if (a.a < .002) return 0.;
  if (w == 0.) w = near(d,p); float4 z = abs(1. - w / float4(near(d,p+h),near(d,p+v),near(d,p-h),near(d,p-v)));
  float bend = sqrt(max(max(dot(r.rgb,r.rgb),dot(t.rgb,t.rgb)),max(dot(l.rgb,l.rgb),dot(b.rgb,b.rgb))));
  return max(smoothstep(.275,.475,bend) * .8, smoothstep(.016667,.033333,max(max(z.x,z.y),max(z.z,z.w)))); }
#define HERE float2 p = in.uv, h = float2(q.px.x,0.), v = float2(0.,q.px.y);

//MOMENT
struct Turn { float2 px; float ink, share, flash; };
struct Sum { float4 o [[color(0)]]; float4 l [[color(1)]]; float4 i [[color(2)]]; };
fragment Sum MOMENT(Flat in [[stage_in]], constant Turn &q [[buffer(0)]], texture2d<float> tC [[texture(0)]], texture2d<float> tN [[texture(1)]], texture2d<float> tE [[texture(2)]], depth2d<float> tD [[texture(3)]], depth2d<float> sD [[texture(4)]]) {
  HERE
  float f, w = 0., e = edge(tN,tD,p,h,v,f,w); float4 g = GET(tE,p); float3 c = float3(0.); float front = 0.;
  if (f > 0.) { c = GET(tC,p).rgb; if (w == 0.) w = near(tD,p); front = step(6. / w + .015, 6. / near(sD,p)); }
  Sum s; s.o = float4(c, f) * q.share; s.l = float4(g.rgb * mix(1., q.flash, min(g.a,1.)), front) * q.share; s.i = float4(e * q.share); return s; }

//MERGE
fragment float4 MERGE(Flat in [[stage_in]], texture2d<float> mC [[texture(0)]], texture2d<float> mE [[texture(1)]]) { return float4(mE.sample(smooth_,in.uv).rgb, mC.sample(smooth_,in.uv).a); }

//FINAL
struct Last { float2 px; float ink, ghost, reveal; };
constant bool moving [[function_constant(0)]];                                    // made twice, with and without the moments of what turns
fragment float4 FINAL(Flat in [[stage_in]], constant Last &q [[buffer(0)]], texture2d<float> tC [[texture(0)]], texture2d<float> tN [[texture(1)]], texture2d<float> tE [[texture(2)]], depth2d<float> tD [[texture(3)]],
    texture2d<float> sN [[texture(4)]], texture2d<float> sF [[texture(5)]], depth2d<float> sD [[texture(6)]], texture2d<float> b1 [[texture(7)]], texture2d<float> b2 [[texture(8)]],
    texture2d<float> mC [[texture(9), function_constant(moving)]], texture2d<float> mE [[texture(10), function_constant(moving)]], texture2d<float> mI [[texture(11), function_constant(moving)]]) {
  HERE
  float ink = q.ink, ghost = q.ghost; float2 uv = in.uv;
  float f, g = 0., s = 0., w = 0., y = 0., e = edge(tN,tD,p,h,v,f,w) * ink, a = max(f,e); float3 c = float3(0.), em = GET(tE,p).rgb, bl = b1.sample(smooth_,uv,level(0.)).rgb * .55 + b2.sample(smooth_,uv,level(0.)).rgb * .85;
  if (f > 0.) { c = GET(tC,p).rgb; if (w == 0.) w = near(tD,p); y = near(sD,p); }
  c = mix(c, LINE, e); float seen = f == 0. || 6. / y <= 6. / w + .015 ? 1. : 0.;
  if (moving) {
    float4 m = GET(mC,p), l = GET(mE,p); c = c * (1. - m.a) + m.rgb * (1. - .7 * smoothstep(0.,.9,max(l.r,max(l.g,l.b)))); a = mix(a, 1., m.a); seen = mix(seen, 1., m.a) - l.a;
    e = pow(GET(mI,p).r, 1.5) * ink; c = mix(c, LINE, e); a = max(a, e); }
  c += em; if (seen > .004) s = edge(sN,sD,p,h,v,g,y) * ghost * seen;
  c = mix(c, float3(.74,.80,.82), s * .55); a = max(a, s * .5); if (g > 0.) { float3 fl = GET(sF,p).rgb * ghost * seen; c += fl; a = max(a, max(fl.r,fl.b)); }
  c += bl; a = max(a, max(max(bl.r,max(bl.g,bl.b)), max(em.r,max(em.g,em.b))));
  c = c / (1. + .18*max(c.r,max(c.g,c.b)));
  return float4(c, min(a,1.)) * q.reveal; }

//INK
struct Dot { float4 at [[position]]; float4 k; };
struct Corner { packed_float2 p; packed_uchar4 c; };
vertex Dot INKV(uint i [[vertex_id]], const device Corner *v [[buffer(0)]]) { Dot o; o.at = float4(float2(v[i].p),0.,1.); o.k = float4(uchar4(v[i].c)) / 255.; return o; }
fragment float4 INK(Dot in [[stage_in]]) { return in.k; }
)msl";
