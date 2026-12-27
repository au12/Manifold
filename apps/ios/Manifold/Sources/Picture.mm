// SPDX-License-Identifier: MIT
#import "Picture.h"
#import "Shaders.h"
#import <Foundation/Foundation.h>
#include <unordered_map>
#include "app.hpp"
#include "place.hpp"
#include "rhythm.hpp"

namespace {
struct Eye { float vp[16], eye[4], sun[4]; };
struct Piece { float model[16], color[4], hot[4], how[4], wave[8], g[32]; };
struct Instant { float px[2], ink, share, flash, pad; };
struct Last { float px[2], ink, ghost, reveal, pad; };
struct Loaded { std::weak_ptr<draw::Mesh> of; id<MTLBuffer> points, order; NSUInteger n; };
void three(float *to, draw::V3 v) { to[0] = float(v.x); to[1] = float(v.y); to[2] = float(v.z); to[3] = 0; }
}

@implementation MFPicture {
    mf *app; id<MTLCommandQueue> queue; id<MTLRenderPipelineState> solid, shell, glow, mist, deep, adds, merge, blur, last[2], smooth[2], copy, ink; id<MTLDepthStencilState> writes, reads, copies; dispatch_semaphore_t free;
    // The pictures: t the parts that stand still, s the casings, q and r the smeared light, k what turns at one moment, m all its moments added up, and o the finished picture, before and after its edges are smoothed.
    id<MTLTexture> tC, tN, tE, tD, sN, sF, sD, q0, q1, r0, r1, kC, kN, kE, kD, mC, mE, mI, o0, o1; draw::Place spot; std::unordered_map<int, Loaded> meshes; id<MTLBuffer> flat[3][2]; int turn; draw::Still still, before; double lively;
    std::array<int, 6> summed;                                                      // the place the moments of the last picture were added up for
    std::atomic<bool> ready; NSString *wrong; draw::Rhythm rhythm; std::shared_ptr<std::atomic<long>> gone; NSString *lost;
}

- (nullable instancetype)initWithApp:(mf *)a {
    if (!(self = [super init])) return nil;
    app = a; _device = MTLCreateSystemDefaultDevice(); if (!_device) return nil;
    queue = [_device newCommandQueue]; free = dispatch_semaphore_create(3); wrong = lost = @""; ready = false; gone = std::make_shared<std::atomic<long>>(0);
    MTLDepthStencilDescriptor *d = [MTLDepthStencilDescriptor new]; d.depthCompareFunction = MTLCompareFunctionLess; d.depthWriteEnabled = YES; writes = [_device newDepthStencilStateWithDescriptor:d]; d.depthWriteEnabled = NO; reads = [_device newDepthStencilStateWithDescriptor:d]; d.depthCompareFunction = MTLCompareFunctionAlways; d.depthWriteEnabled = YES; copies = [_device newDepthStencilStateWithDescriptor:d];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ [self compile]; });
    return self;
}
- (NSString *)name { return _device.name; }
- (NSString *)trouble { return wrong; }
- (NSString *)lost { return lost; }
- (BOOL)drawing { return ready; }
- (BOOL)lively { return lively > 0; }

- (void)compile {
    NSError *e = nil; id<MTLLibrary> lib = [_device newLibraryWithSource:@(MSL) options:nil error:&e]; if (!lib) { wrong = e.localizedDescription ?: @"the shaders were refused"; return; }
    // blend: 0 none, 1 adds light, 2 lies over, 3 is added to what the blend color's alpha leaves of what was there. which: the pictures it draws into, as bits
    auto make = [&](NSString *v, id<MTLFunction> f, std::initializer_list<MTLPixelFormat> to, bool depth, int blend, unsigned which = ~0u) -> id<MTLRenderPipelineState> {
        MTLRenderPipelineDescriptor *p = [MTLRenderPipelineDescriptor new]; p.vertexFunction = [lib newFunctionWithName:v]; p.fragmentFunction = f; if (depth) p.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float; NSUInteger k = 0;
        for (MTLPixelFormat x : to) {
            MTLRenderPipelineColorAttachmentDescriptor *c = p.colorAttachments[k]; c.pixelFormat = x; if (!(which >> k++ & 1)) { c.writeMask = MTLColorWriteMaskNone; continue; }
            if (blend) { c.blendingEnabled = YES; c.sourceRGBBlendFactor = c.sourceAlphaBlendFactor = MTLBlendFactorOne; c.destinationRGBBlendFactor = c.destinationAlphaBlendFactor = blend == 1 ? MTLBlendFactorOne : blend == 2 ? MTLBlendFactorOneMinusSourceAlpha : MTLBlendFactorBlendAlpha; }
        }
        NSError *q = nil; id<MTLRenderPipelineState> s = f ? [self->_device newRenderPipelineStateWithDescriptor:p error:&q] : nil; if (!s) self->wrong = q.localizedDescription ?: @"a pass was refused"; return s;
    };
    auto plain = [&](NSString *name) { return [lib newFunctionWithName:name]; };
    auto ending = [&](bool moving) { MTLFunctionConstantValues *c = [MTLFunctionConstantValues new]; [c setConstantValue:&moving type:MTLDataTypeBool atIndex:0]; NSError *q = nil; id<MTLFunction> f = [lib newFunctionWithName:@"FINAL" constantValues:c error:&q]; if (!f) self->wrong = q.localizedDescription ?: @"the last pass was refused"; return f; };
    const MTLPixelFormat C = MTLPixelFormatRGBA8Unorm, S = MTLPixelFormatBGRA8Unorm, H = MTLPixelFormatRGBA16Float;
    solid = make(@"VS", plain(@"FS"), {C, C, C}, true, 0); shell = make(@"VS", plain(@"SHELL"), {C, C}, true, 0); glow = make(@"VS", plain(@"GLOW"), {C, C, C}, true, 1, 4); mist = make(@"VS", plain(@"GAS"), {C}, false, 1); deep = make(@"QUAD", plain(@"DEEP"), {C, C, C}, true, 0, 0);
    adds = make(@"QUAD", plain(@"MOMENT"), {H, H, MTLPixelFormatR16Float}, false, 3); merge = make(@"QUAD", plain(@"MERGE"), {C}, false, 2); blur = make(@"QUAD", plain(@"BLUR"), {C}, false, 0); for (int k : {0, 1}) last[k] = make(@"QUAD", ending(k), {C}, false, 0); smooth[0] = make(@"QUAD", plain(@"SMOOTH"), {C}, false, 0); smooth[1] = make(@"QUAD", plain(@"SMOOTH"), {S}, false, 2); copy = make(@"QUAD", plain(@"COPY"), {S}, false, 2); ink = make(@"INKV", plain(@"INK"), {S}, false, 2);
    ready = wrong.length == 0;
}

- (void)textures:(int)w :(int)h {
    auto tex = [&](int x, int y, MTLPixelFormat f) { MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:NSUInteger(std::max(1, x)) height:NSUInteger(std::max(1, y)) mipmapped:NO]; d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead; d.storageMode = MTLStorageModePrivate; return [self->_device newTextureWithDescriptor:d]; };
    const MTLPixelFormat C = MTLPixelFormatRGBA8Unorm, D = MTLPixelFormatDepth32Float, H = MTLPixelFormatRGBA16Float; summed = {};
    tC = tex(w, h, C); tN = tex(w, h, C); tE = tex(w, h, C); tD = tex(w, h, D); sN = tex(w, h, C); sF = tex(w, h, C); sD = tex(w, h, D); q0 = tex(w >> 2, h >> 2, C); q1 = tex(w >> 2, h >> 2, C); r0 = tex(w >> 3, h >> 3, C); r1 = tex(w >> 3, h >> 3, C);
    kC = tex(w, h, C); kN = tex(w, h, C); kE = tex(w, h, C); kD = tex(w, h, D); mC = tex(w, h, H); mE = tex(w, h, H); mI = tex(w, h, MTLPixelFormatR16Float); o0 = tex(w, h, C); o1 = tex(w, h, C);
}

// A pass over the top left corner of some textures that are by halvings smaller, w by h of them. What lies further out is left alone, which spares a phone the work.
- (id<MTLRenderCommandEncoder>)pass:(id<MTLCommandBuffer>)b to:(NSArray<id<MTLTexture>> *)colors depth:(id<MTLTexture>)depth keep:(BOOL)keep by:(int)by width:(int)w height:(int)h {
    MTLRenderPassDescriptor *p = [MTLRenderPassDescriptor new]; NSUInteger k = 0; const id<MTLTexture> any = colors.firstObject;
    p.renderTargetWidth = std::min(any.width, NSUInteger(w + 16)); p.renderTargetHeight = std::min(any.height, NSUInteger(h + 16));                 // a little more is emptied, for the passes that look round themselves
    for (id<MTLTexture> t in colors) { MTLRenderPassColorAttachmentDescriptor *c = p.colorAttachments[k++]; c.texture = t; c.loadAction = keep ? MTLLoadActionLoad : MTLLoadActionClear; c.storeAction = MTLStoreActionStore; c.clearColor = MTLClearColorMake(0, 0, 0, 0); }
    if (depth) { p.depthAttachment.texture = depth; p.depthAttachment.loadAction = keep ? MTLLoadActionLoad : MTLLoadActionClear; p.depthAttachment.storeAction = MTLStoreActionStore; p.depthAttachment.clearDepth = 1; }
    const id<MTLRenderCommandEncoder> e = [b renderCommandEncoderWithDescriptor:p]; [e setViewport:(MTLViewport){0, 0, double(spot.iw >> by), double(spot.ih >> by), 0, 1}]; return e;
}
- (id<MTLRenderCommandEncoder>)pass:(id<MTLCommandBuffer>)b to:(NSArray<id<MTLTexture>> *)colors depth:(id<MTLTexture>)depth keep:(BOOL)keep by:(int)by { return [self pass:b to:colors depth:depth keep:keep by:by width:spot.iw >> by height:spot.ih >> by]; }
- (void)part:(id<MTLRenderCommandEncoder>)e { const float d[2] = {float(spot.iw) / float(spot.tw), float(spot.ih) / float(spot.th)}; [e setVertexBytes:d length:sizeof d atIndex:0]; }

- (void)put:(const draw::Item &)it with:(Piece &)d on:(id<MTLRenderCommandEncoder>)e {
    Loaded &l = meshes[it.mesh->id];
    if (!l.points) { l.of = it.mesh; l.n = it.mesh->i.size(); l.points = [_device newBufferWithBytes:it.mesh->v.data() length:it.mesh->v.size() * 4 options:MTLResourceStorageModeShared]; l.order = [_device newBufferWithBytes:it.mesh->i.data() length:it.mesh->i.size() * 4 options:MTLResourceStorageModeShared]; }
    if (!l.n) return;
    std::copy(it.m.begin(), it.m.end(), d.model); [e setVertexBuffer:l.points offset:0 atIndex:0]; [e setVertexBytes:&d length:sizeof d atIndex:2]; [e setFragmentBytes:&d length:sizeof d atIndex:2];
    [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:l.n indexType:MTLIndexTypeUInt32 indexBuffer:l.order indexBufferOffset:0];
}

- (void)engine:(const draw::Still &)s into:(id<MTLCommandBuffer>)b {
    if (spot.grown) [self textures:spot.tw :spot.th];
    const draw::M4 vp = spot.look(s.cam.vp); Eye q; std::copy(vp.begin(), vp.end(), q.vp); three(q.eye, s.cam.eye); three(q.sun, s.cam.sun); const double light = 0.42 + 0.58 * s.lit; const float px[2] = {1 / float(spot.tw), 1 / float(spot.th)};
    const auto look = [&](id<MTLRenderCommandEncoder> e, id<MTLRenderPipelineState> p, id<MTLDepthStencilState> depth) { [e setRenderPipelineState:p]; if (depth) [e setDepthStencilState:depth]; [e setVertexBytes:&q length:sizeof q atIndex:1]; [e setFragmentBytes:&q length:sizeof q atIndex:1]; };
    const auto quad = [&](id<MTLRenderCommandEncoder> e, id<MTLRenderPipelineState> p, std::initializer_list<id<MTLTexture>> pictures) { [e setRenderPipelineState:p]; [self part:e]; NSUInteger i = 0; for (id<MTLTexture> t : pictures) [e setFragmentTexture:t atIndex:i++]; [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3]; };
    const auto solids = [&](id<MTLRenderCommandEncoder> e, const std::vector<draw::Item> &items) {
        look(e, self->solid, self->writes);
        for (const auto &it : items) if (it.layer == draw::Layer::Solid) { Piece d{}; three(d.color, it.color * light); d.hot[0] = float(it.hot0); d.hot[1] = float(it.hot1); d.hot[2] = float(it.id / 255.0); d.hot[3] = it.rough; d.how[0] = it.wave ? 1 : 0; d.how[1] = it.cold ? 1 : 0; if (it.wave) std::copy(it.wave->begin(), it.wave->end(), d.wave); if (it.lamp) std::copy(it.g.begin(), it.g.begin() + 12, d.g); [self put:it with:d on:e]; }
    };
    // The gas adds its light to what is there, but reads how far away the solid parts are, so that picture can't be written to meanwhile. Of a space only the far side is drawn, once for each ray through it, and of the skin of a port both.
    const auto gas = [&](id<MTLRenderCommandEncoder> e, const std::vector<draw::Item> &items, id<MTLTexture> far) {
        look(e, self->mist, nil); [e setFragmentTexture:far atIndex:0];
        for (const auto &it : items) if (it.layer == draw::Layer::Gas) { Piece d{}; std::copy(it.g.begin(), it.g.end(), d.g); [e setCullMode:it.g[24] == 1 ? MTLCullModeNone : MTLCullModeFront]; [e setFrontFacingWinding:it.flip ? MTLWindingClockwise : MTLWindingCounterClockwise]; [self put:it with:d on:e]; }
        [e endEncoding];
    };
    id<MTLRenderCommandEncoder> e = [self pass:b to:@[tC, tN, tE] depth:tD keep:NO by:0]; solids(e, s.items);
    look(e, glow, reads); for (const auto &it : s.items) if (it.layer == draw::Layer::Glow) { Piece d{}; three(d.color, it.color); d.how[2] = it.soft; [self put:it with:d on:e]; } [e endEncoding];
    if (s.moments == 1) gas([self pass:b to:@[tE] depth:nil keep:YES by:0], s.items, tD);
    e = [self pass:b to:@[sN, sF] depth:sD keep:NO by:0]; look(e, shell, writes); if (s.ghost() > 0.01) for (const auto &it : s.items) if (it.layer == draw::Layer::Shell) { Piece d{}; d.hot[2] = float(it.id / 255.0); [self put:it with:d on:e]; } [e endEncoding];

    // What turns, at each of the picture's moments, inked and added up
    if (s.moments > 1) {
        const std::array<int, 6> here{spot.x, spot.y, spot.w, spot.h, spot.iw, spot.ih}; const float fresh = here == summed ? float(s.fresh) : 1; summed = here;
        const int rim = draw::Place::RIM; const draw::M4 straight = vp; const std::array<int, 4> all{0, 0, spot.iw, spot.ih}; const auto only = [&](id<MTLRenderCommandEncoder> x, const std::array<int, 4> &r) { [x setScissorRect:(MTLScissorRect){NSUInteger(r[0]), NSUInteger(self->spot.ih - r[1] - r[3]), NSUInteger(r[2]), NSUInteger(r[3])}]; };
        for (int k = 0; k < s.moments; ++k) {
            const draw::M4 moved = spot.nudge(straight, k, s.moments); std::copy(moved.begin(), moved.end(), q.vp); const auto at = draw::Place::reach(s.quick[k], moved); const auto r = k ? spot.pixels(at, rim * 2) : all, c = k ? spot.pixels(at, rim) : all; if (!c[2] || !c[3]) continue;        // after the first moment only where something turns
            const int right = r[0] + r[2], bottom = spot.ih - r[1];
            e = [self pass:b to:@[kC, kN, kE] depth:kD keep:NO by:0 width:right height:bottom]; only(e, r); [e setDepthStencilState:copies]; quad(e, deep, {tD}); solids(e, s.quick[k]); [e endEncoding];
            e = [self pass:b to:@[kE] depth:nil keep:YES by:0 width:right height:bottom]; only(e, r); gas(e, s.quick[k], kD);
            e = [self pass:b to:@[mC, mE, mI] depth:nil keep:k || fresh < 1 by:0 width:right height:bottom]; only(e, c); [e setBlendColorRed:0 green:0 blue:0 alpha:k ? 1 : 1 - fresh]; const Instant t{{px[0], px[1]}, 0.85f, fresh / float(s.moments), float(s.flash), 0}; [e setFragmentBytes:&t length:sizeof t atIndex:0]; quad(e, adds, {kC, kN, kE, kD, sD}); [e endEncoding];
        }
        e = [self pass:b to:@[tE] depth:nil keep:YES by:0]; quad(e, merge, {mC, mE}); [e endEncoding];
    } else summed = {};

    // glow, smeared at a quarter and an eighth of the size
    const auto smear = [&](id<MTLTexture> to, id<MTLTexture> from, int by, double dx, double dy) { id<MTLRenderCommandEncoder> x = [self pass:b to:@[to] depth:nil keep:NO by:by]; const float d[2] = {float(dx / to.width), float(dy / to.height)}; [x setFragmentBytes:d length:8 atIndex:0]; quad(x, self->blur, {from}); [x endEncoding]; };
    smear(q0, tE, 2, 1, 0); smear(q1, q0, 2, 0, 1); smear(q0, q1, 2, 1.6, 0); smear(q1, q0, 2, 0, 1.6); smear(r0, q1, 3, 1.5, 0); smear(r1, r0, 3, 0, 1.5); smear(r0, r1, 3, 2.8, 0); smear(r1, r0, 3, 0, 2.8);

    // all of it put together, and where the screen has finer pixels than that, smoothed before it is enlarged
    const bool many = s.moments > 1; const Last z{{px[0], px[1]}, 0.85f, float(s.ghost()), float(s.reveal), 0}; e = [self pass:b to:@[o0] depth:nil keep:NO by:0]; [e setFragmentBytes:&z length:sizeof z atIndex:0];
    if (many) quad(e, last[1], {tC, tN, tE, tD, sN, sF, sD, q1, r1, mC, mE, mI}); else quad(e, last[0], {tC, tN, tE, tD, sN, sF, sD, q1, r1}); [e endEncoding];
    if (spot.iw < spot.w) { e = [self pass:b to:@[o1] depth:nil keep:NO by:0]; [e setFragmentBytes:px length:sizeof px atIndex:0]; quad(e, smooth[0], {o0}); [e endEncoding]; }
}

- (void)paint:(const draw::Painter &)p slot:(int)k on:(id<MTLRenderCommandEncoder>)e {
    const size_t n = p.v.size() * sizeof(draw::Corner); if (!n) return;
    __strong id<MTLBuffer> &to = flat[turn][k]; if (!to || to.length < n) to = [_device newBufferWithLength:n * 3 / 2 options:MTLResourceStorageModeShared];
    memcpy(to.contents, p.v.data(), n); [e setRenderPipelineState:ink]; [e setVertexBuffer:to offset:0 atIndex:0]; [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:p.v.size()];
}

- (void)drawIn:(CAMetalLayer *)layer at:(double)moment for:(double)shows {
    if (!rhythm.beat(moment, shows, lively > 0)) return;
    const struct Held { draw::Rhythm &r; double from; ~Held() { r.held(CACurrentMediaTime() - from); } } held{rhythm, CACurrentMediaTime()};
    bool heavy; const double gap = rhythm.since(heavy), dt = std::min(gap, 0.1); const long code = gone->exchange(0);
    if (heavy || code) { std::lock_guard<std::recursive_timed_mutex> l(app->m); while (app->stage.lighter() && code) {} }
    if (code) { lost = [NSString stringWithFormat:@"error %ld", code]; queue = [_device newCommandQueue]; summed = {}; }        // it takes nothing more from the same queue
    if (!ready || app->stage.covered || layer.drawableSize.width < 8 || layer.drawableSize.height < 8) { std::lock_guard<std::recursive_timed_mutex> l(app->m); app->tick(dt); return; }
    if (dispatch_semaphore_wait(free, dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC))) return;
    id<CAMetalDrawable> out = [layer nextDrawable]; if (!out) { dispatch_semaphore_signal(free); return; }
    id<MTLCommandBuffer> b = [queue commandBuffer]; turn = (turn + 1) % 3;
    { std::lock_guard<std::recursive_timed_mutex> l(app->m); app->stage.canvas(out.texture.width / layer.contentsScale, out.texture.height / layer.contentsScale); app->tick(dt); still.take(app->stage); lively = app->stage.lively; }        // drawn from a copy, so that no button waits for the picture
    if (still.same(before) && gap < 0.1 && !code) { turn = (turn + 2) % 3; dispatch_semaphore_signal(free); return; }        // the last picture stays on the screen
    {
        const draw::Still &s = still; const int W = int(out.texture.width), H = int(out.texture.height);
        const bool shows = s.shows && spot.find(s.reach(), W, H, std::min(1.0, s.scale() * s.W / W)); if (shows) [self engine:s into:b]; else summed = {};
        MTLRenderPassDescriptor *p = [MTLRenderPassDescriptor new]; p.colorAttachments[0].texture = out.texture; p.colorAttachments[0].loadAction = MTLLoadActionClear; p.colorAttachments[0].clearColor = MTLClearColorMake(0.0588, 0.0745, 0.0824, 1); p.colorAttachments[0].storeAction = MTLStoreActionStore;
        id<MTLRenderCommandEncoder> e = [b renderCommandEncoderWithDescriptor:p]; [self paint:s.floor slot:0 on:e];
        if (shows) {
            const bool larger = spot.iw < spot.w; const float px[2] = {1 / float(spot.tw), 1 / float(spot.th)}; [e setViewport:(MTLViewport){double(spot.x), double(H - spot.y - spot.h), double(spot.w), double(spot.h), 0, 1}]; [e setRenderPipelineState:larger ? copy : smooth[1]]; [self part:e]; [e setFragmentBytes:px length:sizeof px atIndex:0]; [e setFragmentTexture:larger ? o1 : o0 atIndex:0];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3]; [e setViewport:(MTLViewport){0, 0, double(W), double(H), 0, 1}];
        }
        [self paint:s.over slot:1 on:e]; [e endEncoding];
        for (auto it = meshes.begin(); it != meshes.end();) it = it->second.of.expired() ? meshes.erase(it) : std::next(it);
    }
    dispatch_semaphore_t f = free; const auto g = gone; [b addCompletedHandler:^(id<MTLCommandBuffer> done) { if (done.error && done.error.code != MTLCommandBufferErrorNotPermitted) *g = done.error.code; dispatch_semaphore_signal(f); }]; [b presentDrawable:out]; [b commit]; still.drawn(before);
}
- (void)finish { for (int i = 0; i < 3; ++i) dispatch_semaphore_wait(free, DISPATCH_TIME_FOREVER); for (int i = 0; i < 3; ++i) dispatch_semaphore_signal(free); }
@end
