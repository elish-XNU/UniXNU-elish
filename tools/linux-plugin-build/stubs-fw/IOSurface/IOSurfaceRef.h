#pragma once
#include <stdint.h>
#include <stddef.h>
#include <CoreFoundation/CoreFoundation.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct __IOSurface *IOSurfaceRef;
typedef uint32_t IOSurfaceID; typedef uint32_t OSType;
extern const CFStringRef kIOSurfaceWidth, kIOSurfaceHeight, kIOSurfaceBytesPerRow, kIOSurfaceBytesPerElement, kIOSurfaceElementWidth, kIOSurfaceElementHeight;
extern const CFStringRef kIOSurfaceAllocSize, kIOSurfacePixelFormat, kIOSurfacePlaneCount, kIOSurfaceOffset, kIOSurfaceIsGlobal;
extern const CFStringRef kIOSurfacePlaneWidth, kIOSurfacePlaneHeight, kIOSurfacePlaneBytesPerRow, kIOSurfacePlaneOffset, kIOSurfacePlaneSize, kIOSurfacePlaneBase;
extern const CFStringRef kIOSurfaceYCbCrMatrix, kIOSurfaceColorSpace, kIOSurfaceName;
#define kIOSurfaceLockReadOnly 0x00000001
#define kIOSurfaceLockReadWrite 0x00000002
#define kIOSurfaceLockAvoidSync 0x00000004
IOSurfaceRef IOSurfaceCreate(CFDictionaryRef props);
IOSurfaceID IOSurfaceGetID(IOSurfaceRef s);
size_t IOSurfaceGetAllocSize(IOSurfaceRef s); void *IOSurfaceGetBaseAddress(IOSurfaceRef s);
size_t IOSurfaceGetBytesPerRow(IOSurfaceRef s); size_t IOSurfaceGetWidth(IOSurfaceRef s); size_t IOSurfaceGetHeight(IOSurfaceRef s);
OSType IOSurfaceGetPixelFormat(IOSurfaceRef s); size_t IOSurfaceGetPlaneCount(IOSurfaceRef s);
void *IOSurfaceGetBaseAddressOfPlane(IOSurfaceRef s, size_t p); size_t IOSurfaceGetBytesPerRowOfPlane(IOSurfaceRef s, size_t p);
size_t IOSurfaceGetWidthOfPlane(IOSurfaceRef s, size_t p); size_t IOSurfaceGetHeightOfPlane(IOSurfaceRef s, size_t p);
uint32_t IOSurfaceGetSeed(IOSurfaceRef s); CFTypeRef IOSurfaceCopyValue(IOSurfaceRef s, CFStringRef k);
void IOSurfaceSetValue(IOSurfaceRef s, CFStringRef k, CFTypeRef v);
void IOSurfaceIncrementUseCount(IOSurfaceRef s); void IOSurfaceDecrementUseCount(IOSurfaceRef s);
int IOSurfaceLock(IOSurfaceRef s, uint32_t opts, uint32_t *seed); int IOSurfaceUnlock(IOSurfaceRef s, uint32_t opts, uint32_t *seed);
CFDictionaryRef IOSurfaceCopyAllValues(IOSurfaceRef s);

#ifdef __cplusplus
}
#endif
