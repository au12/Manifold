// Draws the engine with Metal. The same passes as apps/phone/gles.hpp, with the web's shaders in Metal's language.
#pragma once
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#import "manifold.h"
NS_ASSUME_NONNULL_BEGIN
@interface MFPicture : NSObject
/// Nil where there is no Metal, which happens on some virtual machines.
- (nullable instancetype)initWithApp:(mf *)app;
@property(readonly) id<MTLDevice> device;
@property(readonly) NSString *name;
/// What went wrong, or empty.
@property(readonly) NSString *trouble;
/// The shaders are ready, so the engine shows.
@property(readonly) BOOL drawing;
/// Moves the picture on by dt seconds and draws it. Call from one thread only.
- (void)drawIn:(CAMetalLayer *)layer after:(double)dt;
@end
NS_ASSUME_NONNULL_END
