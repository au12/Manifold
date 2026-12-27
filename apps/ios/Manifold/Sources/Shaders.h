// The shaders of web/public/js/gl.js in Metal's language, line for line. tests/phone.test.mjs checks that they still
// give the web's colors. Compiled when the app starts, so building the app doesn't need Apple's shader compiler.
#pragma once
static const char *const MSL = R"msl(
#include <metal_stdlib>
using namespace metal;
struct Vert { packed_float3 p; packed_float3 n; float u; };
struct Eye { float4x4 vp; float4 eye, sun; };
struct Part { float4x4 model; float4 color, hot, how; float wave[8]; float4 g[8]; };     // hot: from, to, id, rough. how: waveOn, cold, soft. g: gas, or the lamp of a solid part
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
  float3 sun = q.sun.xyz, color = d.color.xyz, vw = in.vw; float2 hot = d.hot.xy; float vu = in.vu, rough = d.hot.w; constant float4 *lamp = d.g;
  float3 V = normalize(q.eye.xyz - vw), n = normalize(in.vn); if (dot(n,V) < 0.) n = -n;
  float l = dot(n, normalize(sun)) * .5 + .5, s = smoothstep(.18,.34,l)*.34 + smoothstep(.52,.70,l)*.36 + smoothstep(.86,.95,l)*.30;
  float spec = pow(max(dot(reflect(-normalize(sun),n),V),0.), mix(60.,14.,rough)) * mix(.55,.08,rough);
  float3 c = color * (.34 + .74 * s) + spec * float3(1.,.98,.94) * .5;
  c += float3(.10,.13,.15) * pow(1.-max(dot(n,V),0.),3.);
  float3 e = float3(0.); float h = mix(hot.x,hot.y,clamp(vu,0.,1.));
  c *= 1. - .80 * smoothstep(.12,.55,h); if (h > .2) e += heat(h*.86) * smoothstep(.2,.62,h) * h * (.72 + .45*s);
  if (d.how.x > .5) { float a = w(d.wave,vu), k = max(a,0.) / (1. + .55*max(a,0.)); float r = clamp(-a,0.,1.); if (d.how.y < .5) c *= 1. - .70*smoothstep(0.,.60,k);
    e += d.how.y > .5 ? float3(.40,.72,.86) * k * .8 : heat(.40 + .5*k) * k * 1.3; e += float3(.10,.24,.34) * r * .8; }
  if (lamp[0].w > 0.) { float3 k = lamp[1].xyz - vw; float q = dot(k,k), by = clamp(dot(n,k)/sqrt(q)*.65+.35,0.,1.) / (1.+q*lamp[0].w); e += lamp[0].rgb * (.25 + .75*color) * by; c *= 1. - lamp[2].x*min(1.,by*1.6); }
  h = max(e.r,max(e.g,e.b)); if (h > 1.) e = mix(e/h, min(e,float3(1.)), .6);
  Three o; o.c = float4(c, 1.); o.n = float4(n * .5 + .5, d.hot.z); o.e = float4(e, lamp[1].w); return o; }

//SHELL
struct Two { float4 n [[color(0)]]; float4 f [[color(1)]]; };
fragment Two SHELL(Mid in [[stage_in]], constant Eye &q [[buffer(1)]], constant Part &d [[buffer(2)]]) {
  float3 V = normalize(q.eye.xyz - in.vw), n = normalize(in.vn); float f = 1. - abs(dot(n,V)); if (dot(n,V) < 0.) n = -n; Two o; o.n = float4(n*.5+.5, d.hot.z); o.f = float4(float3(.55,.66,.70) * (.035 + .16*f*f), 1.); return o; }

//GLOW
struct Light { float4 e [[color(2)]]; };                                          // only the light of the three pictures the solid parts are drawn into
fragment Light GLOW(Mid in [[stage_in]], constant Eye &q [[buffer(1)]], constant Part &d [[buffer(2)]]) {
  float soft = d.how.z; float3 V = normalize(q.eye.xyz - in.vw); float f = abs(dot(normalize(in.vn),V)); if (soft > 1.5) f = min(1., f / max(.2, length(cross(normalize(d.model[1].xyz), V)))); Light o; o.e = float4(d.color.xyz * mix(1., pow(f,1.6), soft) * (soft > 1.5 ? (1.-clamp(in.vu,0.,1.)) : 1.), 1.); return o; }

//GAS
constant float3 BLUE = float3(.30,.62,.86);
static float3 flame(float t){ t = clamp(t,0.,1.);
  float3 c = mix(float3(0.), float3(.34,.07,.03), smoothstep(0.,.30,t)); c = mix(c, float3(.86,.30,.11), smoothstep(.24,.54,t));
  c = mix(c, float3(1.,.62,.24), smoothstep(.50,.80,t)); return mix(c, float3(1.,.90,.64), smoothstep(.76,1.,t)); }
static float3 stir(float3 q, float a, float t, int m){ float3 f = float3(1.7,1.9,2.3); for (int i = 0; i < m; i++) { q += a * sin(q.yzx * f + float3(0.,2.1,4.2) + t); f *= 1.83; a *= .56; t *= 1.3; } return q; }
static float fold(float3 q){ return (sin(q.x*3.1+q.z*.7)+sin(q.y*2.7-q.z*.9+1.3))*.5; }
static float strand(float3 q){ return 1. - abs(fold(q)); }
static float sheets(float a, float b, float k){ float u = max(1.-abs(a),0.), v = max(1.-abs(b),0.); return abs(a) > 1.5 || abs(a-b) < .01 ? pow(v,k) : (sign(a)*(1.-pow(u,k+1.))-sign(b)*(1.-pow(v,k+1.)))/((k+1.)*(a-b)); }
static float2 spin(float2 p, float a){ float c = cos(a), s = sin(a); return float2(p.x*c-p.y*s, p.x*s+p.y*c); }
static float3 way(float3 p, float4 v){ float3 d = p - v.xyz; if (v.w > 0.) d.x -= v.w*clamp(p.x/v.w*1.6,-1.,1.); else if (v.w < 0.) d.z += v.w*clamp(-p.z/v.w*1.6,-1.,1.); return d; }
static float2 turn(float2 v, float2 f){ return float2(dot(v,f), v.y*f.x-v.x*f.y); }
static float3 along(float3 d, float s){ return d/length(d)*2.6 + float3(.5,.9,.3)*(length(d)*.8 + s); }
static float3 back(float3 c, float a, float w, float swirls){ float3 p; if (swirls > .5) { p = c.yzx; p.yz = spin(p.yz, p.x*2.2); p.x *= 4.5; } else p = float3(c.x, c.yz*sqrt(max(1.-.5*c.zy*c.zy,float2(.1)))); return float3(p.x, spin(p.yz, -a - w*(1.-exp(-a*.4))*(exp(-1.6*dot(p.yz,p.yz))-.4))); }
fragment float4 GAS(Mid in [[stage_in]], constant Eye &from [[buffer(1)]], constant Part &part [[buffer(2)]], depth2d<float> tD [[texture(0)]]) {
  constant float4 *g = part.g; float3 vn = in.vn, vw = in.vw, eye = from.eye.xyz; float vu = in.vu; float2 to = g[7].zw;
  float4 air = g[0], fire = g[1], more = g[2], plug = g[5]; float kind = g[6].x, n = g[6].y, sharp = g[6].z, H = g[6].w; bool rotor = kind > 1.5; int fine = n > 8. ? 5 : 4;
  float far = 6. / (60. - 59.9 * tD.read(uint2(in.at.xy))) * in.at.w;
  float3 e = float3(0.); float bright = fire.x*pow(fire.y,4.)*.6;
  if (kind > .5 && kind < 1.5) {
    if (far < 1.) return float4(0); float3 a = normalize(vn), V = normalize(eye - vw); float f = pow(abs(dot(a,V)),1.3) * smoothstep(0.,.15,vu);
    float v = .5; if (sharp > .01) v = mix(.5, strand(stir(float3(a.x*1.2+a.y*.6, a.z*1.2-a.y*.5, vu*g[6].w) + float3(0.,0.,air.z) + plug.w, .30, 0., 4)), sharp);
    e = (BLUE*air.x*(.16+1.5*v*v*v) + flame(fire.y*(.70+.35*v))*fire.x*(.22+1.6*v*v*v)) * f;
  } else if (kind > 2.5) {
    float3 l = vw - eye, m = part.model[3].xyz - eye, a = normalize(l); float s = dot(m,l)/dot(l,l), free = smoothstep(0.,.6,(far-s)*length(l)/length(part.model[0].xyz)); if (s > 1.) return float4(0);
    m = (l*s - m) / length(part.model[0].xyz); l = normalize(part.model[1].xyz - a*dot(part.model[1].xyz,a) + 1e-5); float2 q = float2(dot(m,cross(l,a)), dot(m,l)); float r = length(q), f = 0.;
    float now = floor(plug.w), go = plug.w - now;                        // six arcs, which writhe and give way to the next six
    for (float i = 0.; i < 12.; i++) { bool next = i > 5.5; float k = next ? i-6. : i, w = next ? (now > 95.5 ? 0. : now+1.) : now, t = next ? go-1. : go, h = w*7.1 + k*2.4, j = .35 + .6*fract(sin(w*12.9+k*78.2)*437.58); float2 b = spin(q, h);
      if (b.x > 0. && b.x < j) f += min(1.,1.6*(1.-abs(t))) * .011 / (.010 + abs(b.y - b.x*(.26*sin(b.x*12.+h*3.+t*1.6)+.12*sin(b.x*31.+h*5.-t*2.3)))) * (1.-b.x/j); }
    e = ((float3(.74,.70,1.)*min(f,1.4) + float3(.95,.92,1.)*exp(-r*r*90.)*1.5)*free + float3(.32,.24,.95)*exp(-r*r*7.)*(.30+.35*free)) * air.x * (1.-smoothstep(.7,1.,r)); bright = min(e.b,1.)*(.2+.8*free);
  } else {
    float3 a = part.model[0].xyz, b = part.model[1].xyz, c = part.model[2].xyz, w = 1. / float3(dot(a,a),dot(b,b),dot(c,c)), h = eye - part.model[3].xyz, l = vw - eye, q = float3(dot(h,a),dot(h,b),dot(h,c))*w, d = float3(dot(l,a),dot(l,b),dot(l,c))*w;
    if (abs(d.y) < 1e-5) d.y = 1e-5; float A = dot(d.xz,d.xz), B = dot(q.xz,d.xz), D = B*B - A*(dot(q.xz,q.xz)-1.); if (D <= 0.) return float4(0); D = sqrt(D);
    float2 y = (float2(0.,1.)-q.y)/d.y; float t0 = max((-B-D)/A, min(y.x,y.y)), t1 = min((D-B)/A, max(y.x,y.y));
    if (rotor) { float2 v = turn(q.xz - g[7].xy, to), w = turn(d.xz, to); float3 a = float3(1.7321*v.x+v.y, 1.7321*v.x-v.y, v.x-.41), b = float3(1.7321*w.x+w.y, 1.7321*w.x-w.y, w.x), t = -a/b;
      for (int i = 0; i < 3; i++) if (b[i] > 0.) t0 = max(t0, t[i]); else t1 = min(t1, t[i]); }
    t0 = max(t0, 0.); t1 = min(t1, far); if (t1 <= t0) return float4(0); q.y = (q.y-1.)*H; d.y *= H; float L = length(d)*(t1-t0)/n, thin = 1., full = clamp((more.y-.6)/1.6,0.,1.);
    float3 sheet[2]; sheet[0] = sheet[1] = float3(0.);
    if (fire.w > .004 && !rotor) { float3 k = q - plug.xyz; float a = dot(d,d), b = dot(k,d), c = dot(k,k); for (int i = 0; i < 2; i++) { float R = more.x, v = 0., t = 0.; float3 u;
      for (int j = 0; j < 2; j++) { float D = b*b - a*(c-R*R); if (D <= 0.) { R = 0.; break; } t = (-b + (i > 0 ? sqrt(D) : -sqrt(D)))/a; u = (k + d*t)/R; v = strand(stir(u*(1.1+R*1.9)+plug.w, .34, fire.z*1.4, 4)); R = more.x*(1.+.14*(v-.6)); }
      if (R > 0. && t > t0 && t < t1) { float z = v*v*v; sheet[i] = (float3(.10,.36,1.)*(.22+.9*z) + float3(.55,.80,1.)*z*z*z*.9) * fire.w / (.22 + abs(dot(normalize(d),u))); } } }
    float3 last = float3(9.), fold_ = last;
    for (float i = 0.; i < n; i++) {
      float3 p = q + d*(t0+(i+.5)/n*(t1-t0)), em = float3(0.), turned = p; float dim = 0., in_ = 1., core = .60+.46*exp(-1.6*dot(p.xz,p.xz));
      float3 c = float3(p.x, p.y/H*2.+1., p.z);
      if (rotor) {
        p.y += H*.5; float2 v = turn(p.xz - g[7].xy, to); float s = v.y/1.4546, u = s*s/.0289, face = v.x - .8398*(.5+.235*cos(s*3.1416)-.05*exp(-u*u)), r = length(p.xz);
        in_ = smoothstep(0.,.02,face) * smoothstep(0.,.02,(7.21+(p.x*p.x-p.z*p.z)/(r*r))/8.21-r); if (in_ < .01) continue; turned = float3(v.y,face,p.y)*1.9;
      }
      float3 s = p - plug.xyz; float r = length(s); if (more.z > .003 && !rotor) { float3 w = way(p,g[4]); float l = max(length(w),.05); c += w*float3(1.,2./H,1.)*(pow(l*l*l+more.w*2.5, .33333)/l-1.); }
      if (air.x > .003 && sharp < .01) em += BLUE*air.x*.42; else if (air.x > .003) {
        float3 k; float shape = 1.; if (rotor) k = turned; else {
          float3 z = back(float3(c.x, c.y+.06+.1*c.x, c.z-.05+.1*c.x), air.w, 4.8, g[7].y); float u = length(z.yz); float2 f = z.yz/max(u,.25); k = float3(u*3., z.x*.9, 0.) + f.x*float3(.9,.3,1.1) + f.y*float3(-.3,1.1,.8); }
        float3 m = stir(k + (rotor ? plug.w : g[7].x), .30, air.w*.35, fine); float v = fold(m), z = fold(m*2.1+2.), st = sheets(last.x,v,5.); last.x = v; v = 1.-abs(v);
        if (!rotor) { float3 w = way(p, g[3]); shape = length(w); float in_ = exp(-shape*shape*1.6)*g[7].z, f = fold(along(w,-air.z) + m - k); st = mix(st, sheets(last.y,f,5.), in_); last.y = f; }
        st *= .25+.75*sheets(fold_.x,z,1.); fold_.x = z; dim = 2.2*st*air.x;
        em += (BLUE + float3(.22,.20,.10)*st)*air.x*(rotor ? 1. : smoothstep(0.,.35,air.y-shape*(1.+.25*(v-.5))))*mix(.42, .03+2.2*st, sharp)*(fire.w > .004 ? smoothstep(-.05,.10,r-more.x) : 1.);
      }
      if (fire.x > .003 && sharp < .01) { em += flame(fire.y*core)*(1.25*fire.x*(.75+.22/H)); dim = .45*fire.x; } else if (fire.x > .003 || abs(fire.w) > .003) {
        float3 m = turned; float grow = 1.35*pow(r+.12, .75*(smoothstep(.2,1.6,more.y)-1.)); if (rotor) m *= grow; else { float tall = .25+.3*H; float3 o = float3(plug.x, (plug.y/H*2.+1.)*tall, plug.z);
          m = back(o + (float3(c.x,c.y*tall,c.z)-o)*grow, fire.z, 1.6, g[7].y); if (g[7].y < .5) m.x *= mix(.9,.4,smoothstep(.2,1.4,H)); }
        float jet = fire.w < 0. ? mix(.15+1.1*pow(abs(cos(atan2(s.z,s.x)*fire.w*.5)),3.), 1., full) : 1.;
        float3 k = stir(m+plug.w, .55, fire.z*.8, fine); float f = fold(k), v = 1.-abs(f), z = fold(k*2.3+3.), front = more.x*(1.+.2*(v-.6)) - r, low = .5+.5*sin(k.x*1.2+1.)*sin(k.z*1.2+k.y*.4+plug.w);
        em += float3(.10,.30,.85)*max(fire.w,0.)*((rotor ? 4.*exp(-front*front*180.) : 0.) + .14*smoothstep(0.,.3,front));
        float st = 1.6*sheets(last.z,f,6.)*(.30+.70*sheets(fold_.z,z,1.)), big = smoothstep(.16,.80,low), lit = smoothstep(0.,.25,more.y*(.75+.6*low)-r*.9)*fire.x*jet;
        em += flame(fire.y*mix(core, .46+.30*big+.44*st, sharp))*mix(1.25*(.75+.22/H), (.09+.91*big)*(.10+5.2*st)*(.55+.60/H), sharp)*lit; dim = (.1+6.*st)*big*lit; last.z = f; fold_.z = z;
      }
      e += em*L*in_*thin; thin *= exp(-L*in_*dim);
    }
    e += sheet[0] + sheet[1]*thin; e /= 1.+.7*max(e.r,max(e.g,e.b));
  }
  return float4(e, bright); }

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
#define GET(t,p) t.sample(smooth_,p,level(0))
constant float3 LINE = float3(.8556,.8464,.8096);
static float near(depth2d<float> d, float2 p){ return 60. - d.sample(exact,p,level(0)) * 59.9; }
static float edge(texture2d<float> n, depth2d<float> d, float2 p, float2 h, float2 v, thread float &fill, thread float &w){
  float4 a = GET(n,p), r = GET(n,p+h) - a, t = GET(n,p+v) - a, l = GET(n,p-h) - a, b = GET(n,p-v) - a; fill = step(.002,a.a);
  if (max(max(abs(r.a),abs(t.a)),max(abs(l.a),abs(b.a))) >= .002) return 1.; if (a.a < .002) return 0.;
  if (w == 0.) w = near(d,p); float4 z = abs(1. - w / float4(near(d,p+h),near(d,p+v),near(d,p-h),near(d,p-v)));
  float bend = sqrt(max(max(dot(r.rgb,r.rgb),dot(t.rgb,t.rgb)),max(dot(l.rgb,l.rgb),dot(b.rgb,b.rgb))));
  return max(smoothstep(.275,.475,bend) * .8, smoothstep(.016667,.033333,max(max(z.x,z.y),max(z.z,z.w)))); }
#define HERE float2 p = in.uv, h = float2(q.px.x,0), v = float2(0,q.px.y);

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
  c = c * (1. - .7 * smoothstep(0.,.9,max(em.r,max(em.g,em.b)))) + em; if (seen > .004) s = edge(sN,sD,p,h,v,g,y) * ghost * seen;
  c = mix(c, float3(.74,.80,.82), s * .55); a = max(a, s * .5); if (g > 0.) { float3 fl = GET(sF,p).rgb * ghost * seen; c += fl; a = max(a, max(fl.r,fl.b)); }
  c += bl; a = max(a, max(max(bl.r,max(bl.g,bl.b)), max(em.r,max(em.g,em.b))));
  c = c / (1. + .18*max(c.r,max(c.g,c.b))); y = max(c.r,max(c.g,c.b)); if (y > 1.) c = mix(c/y, min(c,float3(1.)), .6);
  return float4(c, min(a,1.)) * q.reveal; }

//SMOOTH
static float lum(float4 c){ return dot(c.rgb, float3(.299,.587,.114)); }
fragment float4 SMOOTH(Flat in [[stage_in]], texture2d<float> t [[texture(0)]], constant float2 &px [[buffer(0)]]) {
  float2 uv = in.uv;
  float4 c = t.sample(smooth_,uv,level(0.)); float2 X = float2(px.x,0.), Y = float2(0.,px.y);
  float m = lum(c), n = lum(t.sample(smooth_,uv+Y,level(0.))), s = lum(t.sample(smooth_,uv-Y,level(0.))), e = lum(t.sample(smooth_,uv+X,level(0.))), w = lum(t.sample(smooth_,uv-X,level(0.))), hi = max(m,max(max(n,s),max(e,w))), range = hi - min(m,min(min(n,s),min(e,w)));
  if (range < max(.03, hi*.1)) return c;
  float ne = lum(t.sample(smooth_,uv+px,level(0.))), sw = lum(t.sample(smooth_,uv-px,level(0.))), nw = lum(t.sample(smooth_,uv+Y-X,level(0.))), se = lum(t.sample(smooth_,uv+X-Y,level(0.)));
  bool flat_ = abs(nw+sw-2.*w) + 2.*abs(n+s-2.*m) + abs(ne+se-2.*e) >= abs(nw+ne-2.*n) + 2.*abs(w+e-2.*m) + abs(sw+se-2.*s);
  float2 out_ = flat_ ? Y : X, on = flat_ ? X : Y; float a = flat_ ? n : e, b = flat_ ? s : w; if (abs(b-m) > abs(a-m)) { a = b; out_ = out_ * -1.; }
  float mid = (a+m)*.5, least = abs(a-m)*.25, i = 0., j = 0., p = 0., q = 0.; float2 at = uv + out_*.5; bool more = true, rest = true;
  for (int k = 0; k < 12; k++) {
    float go = k < 5 ? 1. : k < 6 ? 1.5 : k < 10 ? 2. : k < 11 ? 4. : 8.;
    if (more) { i += go; p = lum(t.sample(smooth_,at-on*i,level(0.))) - mid; more = abs(p) < least; }
    if (rest) { j += go; q = lum(t.sample(smooth_,at+on*j,level(0.))) - mid; rest = abs(q) < least; }
    if (!more && !rest) break;
  }
  float by = ((i < j ? p : q) < 0.) != (m < mid) ? .5 - min(i,j)/(i+j) : 0., one = clamp(abs((2.*(n+s+e+w)+ne+nw+se+sw)/12.-m)/range,0.,1.); one = one*one*(3.-2.*one);
  return t.sample(smooth_, uv + out_*max(by, one*one*.75), level(0.)); }

//COPY
fragment float4 COPY(Flat in [[stage_in]], texture2d<float> t [[texture(0)]]) { return t.sample(smooth_,in.uv,level(0.)); }

//INK
struct Dot { float4 at [[position]]; float4 k; };
struct Corner { packed_float2 p; packed_uchar4 c; };
vertex Dot INKV(uint i [[vertex_id]], const device Corner *v [[buffer(0)]]) { Dot o; o.at = float4(float2(v[i].p),0.,1.); o.k = float4(uchar4(v[i].c)) / 255.; return o; }
fragment float4 INK(Dot in [[stage_in]]) { return in.k; }
)msl";
