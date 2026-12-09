#pragma once
#include <Foundation/Foundation.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct CGBitmapContext *CGBitmapContextRef; typedef struct CGContext *CGContextRef; typedef struct CGColorSpace *CGColorSpaceRef;
CGContextRef CGBitmapContextCreate(void *, size_t, size_t, size_t, size_t, CGColorSpaceRef, uint32_t);

#ifdef __cplusplus
}
#endif
