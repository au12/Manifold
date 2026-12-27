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
/// The engine is being turned, or on its way to another place: then it is worth every picture the display can show.
@property(readonly) BOOL lively;
/// What the graphics chip said when it last gave a picture up, or empty. It does that with one that takes seconds.
@property(readonly) NSString *lost;
/// The display starts a new picture at this moment and shows it for so long, in seconds. Moves the engine on to it and draws it. Call from one thread only.
- (void)drawIn:(CAMetalLayer *)layer at:(double)moment for:(double)shows;
/// Waits until everything asked for so far has been drawn.
- (void)finish;
@end
NS_ASSUME_NONNULL_END
