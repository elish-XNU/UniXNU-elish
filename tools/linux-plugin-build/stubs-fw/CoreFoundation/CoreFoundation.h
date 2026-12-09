#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef long CFIndex; typedef unsigned long CFOptionFlags; typedef unsigned int CFHashCode; typedef double CFTimeInterval; typedef double CFAbsoluteTime;
typedef const void *CFTypeRef; typedef const struct __CFString *CFStringRef; typedef struct __CFString *CFMutableStringRef;
typedef const struct __CFData *CFDataRef; typedef const struct __CFDictionary *CFDictionaryRef; typedef struct __CFDictionary *CFMutableDictionaryRef;
typedef const struct __CFArray *CFArrayRef; typedef const struct __CFNumber *CFNumberRef; typedef const struct __CFBoolean *CFBooleanRef;
typedef const struct __CFAllocator *CFAllocatorRef; typedef struct __CFRunLoop *CFRunLoopRef;
typedef int32_t CFTypeID; typedef unsigned char Boolean; typedef unsigned char UInt8; typedef unsigned long CFTypeRef_unused;
#define CFSTR(s) ((CFStringRef)__builtin___CFStringMakeConstantString(s))
#define kCFAllocatorDefault ((CFAllocatorRef)0)
#define kCFAllocatorNull ((CFAllocatorRef)0)
#define kCFPreferencesCurrentApplication ((CFStringRef)0)
#define kCFPreferencesAnyApplication ((CFStringRef)0)
#define kCFPreferencesCurrentUser ((CFStringRef)0)
#define kCFPreferencesAnyUser ((CFStringRef)0)
#define kCFPreferencesCurrentHost ((CFStringRef)0)
#define kCFPreferencesAnyHost ((CFStringRef)0)
CFTypeRef CFRetain(CFTypeRef); void CFRelease(CFTypeRef); CFIndex CFGetRetainCount(CFTypeRef);
Boolean CFEqual(CFTypeRef, CFTypeRef); CFHashCode CFHash(CFTypeRef); CFTypeID CFGetTypeID(CFTypeRef);
CFTypeID CFStringGetTypeID(void); CFTypeID CFBooleanGetTypeID(void); CFTypeID CFDataGetTypeID(void); CFTypeID CFNumberGetTypeID(void);
Boolean CFBooleanGetValue(CFBooleanRef); extern const CFBooleanRef kCFBooleanTrue, kCFBooleanFalse;
CFIndex CFStringGetLength(CFStringRef); Boolean CFStringGetCString(CFStringRef, char *, CFIndex, uint32_t);
CFStringRef CFStringCreateWithCString(CFAllocatorRef, const char *, uint32_t);
Boolean CFPreferencesAppSynchronize(CFStringRef app); CFTypeRef CFPreferencesCopyAppValue(CFStringRef k, CFStringRef app);
void CFPreferencesSetAppValue(CFStringRef k, CFTypeRef v, CFStringRef app);
enum { kCFStringEncodingUTF8 = 0x08000100, kCFStringEncodingMacRoman = 0 };
CFDataRef CFDataCreate(CFAllocatorRef, const UInt8 *, CFIndex); const UInt8 *CFDataGetBytePtr(CFDataRef); CFIndex CFDataGetLength(CFDataRef);
CFMutableDictionaryRef CFDictionaryCreateMutable(CFAllocatorRef, CFIndex, const void *, const void *);
void CFDictionarySetValue(CFMutableDictionaryRef, const void *, const void *); const void *CFDictionaryGetValue(CFDictionaryRef, const void *);
CFNumberRef CFNumberCreate(CFAllocatorRef, CFIndex, const void *);
enum { kCFNumberSInt32Type = 3, kCFNumberSInt64Type = 4, kCFNumberIntType = 9, kCFNumberFloat64Type = 13 };
id CFBridgingRelease(CFTypeRef); CFTypeRef CFBridgingRetain(id);
CFTypeRef CFAutorelease(CFTypeRef);

#ifdef __cplusplus
}
#endif
