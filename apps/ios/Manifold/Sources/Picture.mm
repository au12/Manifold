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
struct Piece { float model[16], color[4], emit[4], hot[4], how[4], wave[8], g[32]; };
struct Last { float px[2], ink, ghost, reveal, pad; };
struct Loaded { std::weak_ptr<draw::Mesh> of; id<MTLBuffer> points, order; NSUInteger n; };
void three(float *to, draw::V3 v) { to[0] = float(v.x); to[1] = float(v.y); to[2] = float(v.z); to[3] = 0; }
}

@implementation MFPicture {
    mf *app; id<MTLCommandQueue> queue; id<MTLRenderPipelineState> solid, shell, glow, mist, blur, last, ink; id<MTLDepthStencilState> writes, reads; dispatch_semaphore_t free;
    id<MTLTexture> tC, tN, tE, tD, sN, sF, sD, q0, q1, r0, r1; draw::Place spot; std::unordered_map<int, Loaded> meshes; id<MTLBuffer> flat[3][2]; int turn; draw::Still still;
    std::atomic<bool> ready; NSString *wrong; draw::Rhythm rhythm;
}

- (nullable instancetype)initWithApp:(mf *)a {
    if (!(self = [super init])) return nil;
    app = a; _device = MTLCreateSystemDefaultDevice(); if (!_device) return nil;
    queue = [_device newCommandQueue]; free = dispatch_semaphore_create(3); wrong = @""; ready = false;
    MTLDepthStencilDescriptor *d = [MTLDepthStencilDescriptor new]; d.depthCompareFunction = MTLCompareFunctionLess; d.depthWriteEnabled = YES; writes = [_device newDepthStencilStateWithDescriptor:d]; d.depthWriteEnabled = NO; reads = [_device newDepthStencilStateWithDescriptor:d];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ [self compile]; });
    return self;
}
- (NSString *)name { return _device.name; }
- (NSString *)trouble { return wrong; }
- (BOOL)drawing { return ready; }

- (void)compile {
    NSError *e = nil; id<MTLLibrary> lib = [_device newLibraryWithSource:@(MSL) options:nil error:&e]; if (!lib) { wrong = e.localizedDescription ?: @"the shaders were refused"; return; }
    // blend: 0 none, 1 adds light, 2 lies over
    auto make = [&](NSString *v, NSString *f, std::initializer_list<MTLPixelFormat> to, bool depth, int blend) -> id<MTLRenderPipelineState> {
        MTLRenderPipelineDescriptor *p = [MTLRenderPipelineDescriptor new]; p.vertexFunction = [lib newFunctionWithName:v]; p.fragmentFunction = [lib newFunctionWithName:f]; if (depth) p.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float; NSUInteger k = 0;
        for (MTLPixelFormat x : to) { MTLRenderPipelineColorAttachmentDescriptor *c = p.colorAttachments[k++]; c.pixelFormat = x; if (blend) { c.blendingEnabled = YES; c.sourceRGBBlendFactor = c.sourceAlphaBlendFactor = MTLBlendFactorOne; c.destinationRGBBlendFactor = c.destinationAlphaBlendFactor = blend == 1 ? MTLBlendFactorOne : MTLBlendFactorOneMinusSourceAlpha; } }
        NSError *q = nil; id<MTLRenderPipelineState> s = [self->_device newRenderPipelineStateWithDescriptor:p error:&q]; if (!s) self->wrong = q.localizedDescription ?: @"a pass was refused"; return s;
    };
    const MTLPixelFormat C = MTLPixelFormatRGBA8Unorm, S = MTLPixelFormatBGRA8Unorm;
    solid = make(@"VS", @"FS", {C, C, C}, true, 0); shell = make(@"VS", @"SHELL", {C, C}, true, 0); glow = make(@"VS", @"GLOW", {C}, true, 1); mist = make(@"VS", @"GAS", {C}, false, 1); blur = make(@"QUAD", @"BLUR", {C}, false, 0); last = make(@"QUAD", @"FINAL", {S}, false, 2); ink = make(@"INKV", @"INK", {S}, false, 2);
    ready = wrong.length == 0;
}

- (void)textures:(int)w :(int)h {
    auto tex = [&](int x, int y, MTLPixelFormat f) { MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:NSUInteger(std::max(1, x)) height:NSUInteger(std::max(1, y)) mipmapped:NO]; d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead; d.storageMode = MTLStorageModePrivate; return [self->_device newTextureWithDescriptor:d]; };
    const MTLPixelFormat C = MTLPixelFormatRGBA8Unorm, D = MTLPixelFormatDepth32Float;
    tC = tex(w, h, C); tN = tex(w, h, C); tE = tex(w, h, C); tD = tex(w, h, D); sN = tex(w, h, C); sF = tex(w, h, C); sD = tex(w, h, D); q0 = tex(w >> 2, h >> 2, C); q1 = tex(w >> 2, h >> 2, C); r0 = tex(w >> 3, h >> 3, C); r1 = tex(w >> 3, h >> 3, C);
}

- (id<MTLRenderCommandEncoder>)pass:(id<MTLCommandBuffer>)b to:(NSArray<id<MTLTexture>> *)colours depth:(id<MTLTexture>)depth keep:(BOOL)keep {
    MTLRenderPassDescriptor *p = [MTLRenderPassDescriptor new]; NSUInteger k = 0;
    for (id<MTLTexture> t in colours) { MTLRenderPassColorAttachmentDescriptor *c = p.colorAttachments[k++]; c.texture = t; c.loadAction = keep ? MTLLoadActionLoad : MTLLoadActionClear; c.storeAction = MTLStoreActionStore; c.clearColor = MTLClearColorMake(0, 0, 0, 0); }
    if (depth) { p.depthAttachment.texture = depth; p.depthAttachment.loadAction = keep ? MTLLoadActionLoad : MTLLoadActionClear; p.depthAttachment.storeAction = MTLStoreActionStore; p.depthAttachment.clearDepth = 1; }
    return [b renderCommandEncoderWithDescriptor:p];
}
// The top left corner of a texture that is by halvings smaller, as much of it as the picture needs.
- (void)corner:(int)by of:(id<MTLRenderCommandEncoder>)e { [e setViewport:(MTLViewport){0, 0, double(spot.iw >> by), double(spot.ih >> by), 0, 1}]; }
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
    const draw::M4 vp = spot.look(s.cam.vp); Eye q; std::copy(vp.begin(), vp.end(), q.vp); three(q.eye, s.cam.eye); three(q.sun, s.cam.sun); const double light = 0.42 + 0.58 * s.lit;
    const auto each = [&](draw::Layer layer, const auto &f) { for (const auto &it : s.items) if (it.layer == layer) f(it); };
    const auto look = [&](id<MTLRenderCommandEncoder> e, id<MTLRenderPipelineState> p, id<MTLDepthStencilState> depth) { [self corner:0 of:e]; [e setRenderPipelineState:p]; if (depth) [e setDepthStencilState:depth]; [e setVertexBytes:&q length:sizeof q atIndex:1]; [e setFragmentBytes:&q length:sizeof q atIndex:1]; };
    int n = 0; id<MTLRenderCommandEncoder> e = [self pass:b to:@[tC, tN, tE] depth:tD keep:NO]; look(e, solid, writes);
    each(draw::Layer::Solid, [&](const draw::Item &it) {
        n = n % 250 + 1; Piece d{}; three(d.color, it.color * light); three(d.emit, it.emit); d.hot[0] = float(it.hot0); d.hot[1] = float(it.hot1); d.hot[2] = float(n / 255.0); d.hot[3] = it.rough; d.how[0] = it.wave ? 1 : 0; d.how[1] = it.cold ? 1 : 0; if (it.wave) std::copy(it.wave->begin(), it.wave->end(), d.wave);
        [self put:it with:d on:e]; });
    [e endEncoding];
    e = [self pass:b to:@[tE] depth:tD keep:YES]; look(e, glow, reads); each(draw::Layer::Glow, [&](const draw::Item &it) { Piece d{}; three(d.color, it.color); d.how[2] = it.soft; [self put:it with:d on:e]; }); [e endEncoding];
    // The gas adds its light too, but reads how far away the solid parts are, so that picture can't be written to meanwhile. Of a space only the far side is drawn, once for each ray through it, and of the skin of a port both.
    e = [self pass:b to:@[tE] depth:nil keep:YES]; look(e, mist, nil); [e setFragmentTexture:tD atIndex:0];
    each(draw::Layer::Gas, [&](const draw::Item &it) { Piece d{}; std::copy(it.g.begin(), it.g.end(), d.g); [e setCullMode:it.g[24] == 1 ? MTLCullModeNone : MTLCullModeFront]; [e setFrontFacingWinding:it.flip ? MTLWindingClockwise : MTLWindingCounterClockwise]; [self put:it with:d on:e]; }); [e endEncoding];
    e = [self pass:b to:@[sN, sF] depth:sD keep:NO]; look(e, shell, writes); n = 0; if (s.ghost() > 0.01) each(draw::Layer::Shell, [&](const draw::Item &it) { n = n % 250 + 1; Piece d{}; d.hot[2] = float(n / 255.0); [self put:it with:d on:e]; }); [e endEncoding];
    const auto smear = [&](id<MTLTexture> to, id<MTLTexture> from, int by, double dx, double dy) { id<MTLRenderCommandEncoder> x = [self pass:b to:@[to] depth:nil keep:NO]; [x setRenderPipelineState:self->blur]; [self corner:by of:x]; [self part:x]; [x setFragmentTexture:from atIndex:0]; const float d[2] = {float(dx / to.width), float(dy / to.height)}; [x setFragmentBytes:d length:8 atIndex:0]; [x drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3]; [x endEncoding]; };
    smear(q0, tE, 2, 1, 0); smear(q1, q0, 2, 0, 1); smear(q0, q1, 2, 1.6, 0); smear(q1, q0, 2, 0, 1.6); smear(r0, q1, 3, 1.5, 0); smear(r1, r0, 3, 0, 1.5); smear(r0, r1, 3, 2.8, 0); smear(r1, r0, 3, 0, 2.8);
}

- (void)paint:(const draw::Painter &)p slot:(int)k on:(id<MTLRenderCommandEncoder>)e {
    const size_t n = p.v.size() * sizeof(draw::Corner); if (!n) return;
    __strong id<MTLBuffer> &to = flat[turn][k]; if (!to || to.length < n) to = [_device newBufferWithLength:n * 3 / 2 options:MTLResourceStorageModeShared];
    memcpy(to.contents, p.v.data(), n); [e setRenderPipelineState:ink]; [e setVertexBuffer:to offset:0 atIndex:0]; [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:p.v.size()];
}

- (void)drawIn:(CAMetalLayer *)layer at:(double)moment {
    if (!rhythm.beat(moment)) return;
    bool heavy; const double dt = std::min(rhythm.since(heavy), 0.1);
    if (!ready || app->stage.covered || layer.drawableSize.width < 8 || layer.drawableSize.height < 8) { std::lock_guard<std::recursive_timed_mutex> l(app->m); app->tick(dt); return; }
    if (dispatch_semaphore_wait(free, dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC))) return;
    id<CAMetalDrawable> out = [layer nextDrawable]; if (!out) { dispatch_semaphore_signal(free); return; }
    id<MTLCommandBuffer> b = [queue commandBuffer]; turn = (turn + 1) % 3;
    { std::lock_guard<std::recursive_timed_mutex> l(app->m); if (heavy) app->stage.lighter(); app->tick(dt); still.take(app->stage); }        // drawn from a copy, so that no button waits for the picture
    {
        const draw::Still &s = still; const int W = int(out.texture.width), H = int(out.texture.height);
        const bool shows = s.shows && spot.find(s.items, s.cam.vp, W, H, std::min(1.0, s.scale() * s.W / W)); if (shows) [self engine:s into:b];
        MTLRenderPassDescriptor *p = [MTLRenderPassDescriptor new]; p.colorAttachments[0].texture = out.texture; p.colorAttachments[0].loadAction = MTLLoadActionClear; p.colorAttachments[0].clearColor = MTLClearColorMake(0.0588, 0.0745, 0.0824, 1); p.colorAttachments[0].storeAction = MTLStoreActionStore;
        id<MTLRenderCommandEncoder> e = [b renderCommandEncoderWithDescriptor:p]; [self paint:s.floor slot:0 on:e];
        if (shows) {
            const Last z{{float(s.line() / spot.tw), float(s.line() / spot.th)}, 0.85f, float(s.ghost()), float(s.reveal), 0}; [e setViewport:(MTLViewport){double(spot.x), double(H - spot.y - spot.h), double(spot.w), double(spot.h), 0, 1}]; [e setRenderPipelineState:last]; [self part:e]; [e setFragmentBytes:&z length:sizeof z atIndex:0]; NSUInteger i = 0; for (id<MTLTexture> t : {tC, tN, tE, tD, sN, sF, sD, q1, r1}) [e setFragmentTexture:t atIndex:i++];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3]; [e setViewport:(MTLViewport){0, 0, double(W), double(H), 0, 1}];
        }
        [self paint:s.over slot:1 on:e]; [e endEncoding];
        for (auto it = meshes.begin(); it != meshes.end();) it = it->second.of.expired() ? meshes.erase(it) : std::next(it);
    }
    dispatch_semaphore_t f = free; [b addCompletedHandler:^(id<MTLCommandBuffer>) { dispatch_semaphore_signal(f); }]; [b presentDrawable:out]; [b commit];
}
- (void)finish { for (int i = 0; i < 3; ++i) dispatch_semaphore_wait(free, DISPATCH_TIME_FOREVER); for (int i = 0; i < 3; ++i) dispatch_semaphore_signal(free); }
@end
