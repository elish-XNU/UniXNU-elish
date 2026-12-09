#pragma once
#include <Foundation/Foundation.h>

#ifdef __cplusplus
extern "C" {
#endif
@class CALayer, CAMetalLayer, CAWindowServerDisplay;
@interface CALayer : NSObject
@property (nonatomic) CGRect bounds; @property (nonatomic) CGPoint position; @property (nonatomic) CGFloat contentsScale;
@property (nonatomic, strong) id contents; @property (nonatomic) BOOL opaque; @property (nonatomic, copy) NSString *name;
@property (nonatomic, readonly) CALayer *superlayer; @property (nonatomic, copy) NSArray *sublayers;
- (void)addSublayer:(CALayer *)l; - (void)removeFromSuperlayer; - (void)setNeedsDisplay; - (void)display;
@end
@interface CAMetalLayer : CALayer
@property (nonatomic) NSUInteger pixelFormat; @property (nonatomic) CGSize drawableSize; @property (nonatomic, strong) id device;
@property (nonatomic) BOOL framebufferOnly; @property (nonatomic) NSUInteger maximumDrawableCount; @property (nonatomic) BOOL allowsNextDrawableTimeout;
@property (nonatomic) NSUInteger displaySyncEnabled;
- (id)nextDrawable;
@end
@interface CAWindowServerDisplay : NSObject
- (double)nextWakeupTime; - (double)minimumRefreshRate; - (void)setMinimumRefreshRate:(double)r;
@end
double CADefaultsGetFloat(const char *key); BOOL CADeviceIsVirtualized(void);
uint64_t CARenderGetGlobalFeatureFlags(void); void CARenderServerStart(void); void CASetDebugOption(CFStringRef k, CFTypeRef v);
const char *CAGetDebugOptionEnvVariableName(CFStringRef k);
extern NSString *const kCARenderServerName;

#ifdef __cplusplus
}
#endif
