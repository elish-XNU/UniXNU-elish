/* Hand-written compile-only Foundation declarations for the plugin (no framework binary needed). */
#pragma once
#include <objc/NSObject.h>
#include <sys/cdefs.h>
#include <sys/types.h>
#include <stdint.h>
#include <stdarg.h>
#include <TargetConditionals.h>
#include <mach/mach.h>
#include <mach/mach_time.h>
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#include <mach-o/loader.h>
#include <libkern/OSCacheControl.h>
#include <pthread.h>
#include <pwd.h>
#include <fts.h>
#include <execinfo.h>
#include <dlfcn.h>
#include <os/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <signal.h>
#include <errno.h>
#include <math.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/mount.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <zlib.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef long NSInteger; typedef unsigned long NSUInteger; typedef double NSTimeInterval; typedef double CGFloat;
typedef unsigned short unichar;
typedef NSInteger NSComparisonResult; typedef NSInteger (^NSComparator)(id, id);
typedef struct _NSRange { NSUInteger location, length; } NSRange;
typedef struct CGPoint { CGFloat x, y; } CGPoint; typedef struct CGSize { CGFloat width, height; } CGSize;
typedef struct CGRect { CGPoint origin; CGSize size; } CGRect;
static inline NSRange NSMakeRange(NSUInteger l, NSUInteger n) { NSRange r = {l, n}; return r; }
static inline NSUInteger NSMaxRange(NSRange r) { return r.location + r.length; }
#define NSNotFound ((NSInteger)0x7fffffffffffffffL)
#define CF_ENUM(type, name) type name; enum : type
#define CF_OPTIONS(type, name) type name; enum : type
#define NS_ENUM(...) CF_ENUM(__VA_ARGS__)
#define NS_OPTIONS(...) CF_OPTIONS(__VA_ARGS__)
#define NS_CLOSED_ENUM(type, name) NS_ENUM(type, name)
#define NS_ASSUME_NONNULL_BEGIN _Pragma("clang assume_nonnull begin")
#define NS_ASSUME_NONNULL_END _Pragma("clang assume_nonnull end")
#ifndef NS_DESIGNATED_INITIALIZER
#define NS_DESIGNATED_INITIALIZER
#endif
#define NS_RETURNS_RETAINED
#define NS_RETURNS_INNER_POINTER
#ifndef NS_SWIFT_NAME
#define NS_SWIFT_NAME(x)
#endif
#ifndef NS_FORMAT_FUNCTION
#define NS_FORMAT_FUNCTION(a,b)
#endif
#define NS_REFINED_FOR_SWIFT
#ifndef API_AVAILABLE
#define API_AVAILABLE(...)
#endif
#ifndef API_UNAVAILABLE
#define API_UNAVAILABLE(...)
#endif
#ifndef API_DEPRECATED
#define API_DEPRECATED(...)
#endif
#ifndef API_DEPRECATED_WITH_REPLACEMENT
#define API_DEPRECATED_WITH_REPLACEMENT(...)
#endif
#ifndef NS_AVAILABLE_IOS
#define NS_AVAILABLE_IOS(x)
#endif
#ifndef NS_AVAILABLE
#define NS_AVAILABLE(x)
#endif
#ifndef NS_ENUM_AVAILABLE_IOS
#define NS_ENUM_AVAILABLE_IOS(x)
#endif
#ifndef NS_SWIFT_UNAVAILABLE
#define NS_SWIFT_UNAVAILABLE(x)
#endif
#define NS_UNAVAILABLE
#define NS_REQUIRES_NIL_TERMINATION
#define NS_ROOT_CLASS __attribute__((objc_root_class))
#ifndef __IPHONE_OS_VERSION_MIN_REQUIRED
#define __IPHONE_OS_VERSION_MIN_REQUIRED 170000
#endif
#define MIN_REQUIRED 170000
@class NSDate, NSPredicate, NSCharacterSet, NSString, NSData, NSArray, NSDictionary, NSSet, NSError, NSNumber, NSURL, NSValue, NSInvocation;
@class NSMethodSignature, NSBundle, NSFileManager, NSProcessInfo, NSMutableData, NSMutableArray, NSMutableDictionary, NSMutableSet, NSMutableString;
@protocol NSCopying @end
@protocol NSMutableCopying @end
@protocol NSCoding @end
@protocol NSFastEnumeration
- (NSUInteger)countByEnumeratingWithState:(void *)state objects:(id *)buffer count:(NSUInteger)len;
@end
@interface NSNumber : NSObject
+ (NSNumber *)numberWithInt:(int)v; + (NSNumber *)numberWithUnsignedInt:(unsigned)v; + (NSNumber *)numberWithLong:(long)v;
+ (NSNumber *)numberWithUnsignedLong:(unsigned long)v; + (NSNumber *)numberWithLongLong:(long long)v;
+ (NSNumber *)numberWithUnsignedLongLong:(unsigned long long)v; + (NSNumber *)numberWithDouble:(double)v;
+ (NSNumber *)numberWithBool:(BOOL)v; + (NSNumber *)numberWithUnsignedInteger:(NSUInteger)v; + (NSNumber *)numberWithFloat:(float)v;
- (int)intValue; - (unsigned int)unsignedIntValue; - (long)longValue; - (unsigned long)unsignedLongValue;
- (long long)longLongValue; - (unsigned long long)unsignedLongLongValue; - (double)doubleValue; - (float)floatValue;
- (BOOL)boolValue; - (NSInteger)integerValue; - (NSUInteger)unsignedIntegerValue; - (NSString *)stringValue;
@end
@interface NSString : NSObject
+ (instancetype)string; + (instancetype)stringWithUTF8String:(const char *)s; + (instancetype)stringWithCString:(const char *)s encoding:(NSUInteger)e;
+ (instancetype)stringWithFormat:(NSString *)f, ...; + (instancetype)stringWithCharacters:(const unichar *)c length:(NSUInteger)l;
- (instancetype)initWithUTF8String:(const char *)s; - (instancetype)initWithBytes:(const void *)b length:(NSUInteger)l encoding:(NSUInteger)e;
- (instancetype)initWithFormat:(NSString *)f, ...; - (const char *)UTF8String; - (const char *)cStringUsingEncoding:(NSUInteger)e;
- (BOOL)getCString:(char *)b maxLength:(NSUInteger)l encoding:(NSUInteger)e; - (NSUInteger)length; - (unichar)characterAtIndex:(NSUInteger)i;
- (BOOL)isEqualToString:(NSString *)s; - (BOOL)hasPrefix:(NSString *)s; - (BOOL)hasSuffix:(NSString *)s; - (BOOL)containsString:(NSString *)s;
- (NSArray *)componentsSeparatedByString:(NSString *)s; - (NSString *)stringByAppendingString:(NSString *)s;
- (NSString *)stringByAppendingPathComponent:(NSString *)s; - (NSString *)stringByAppendingFormat:(NSString *)f, ...;
- (NSString *)stringByDeletingLastPathComponent; - (NSString *)lastPathComponent; - (NSString *)pathExtension; - (NSArray *)pathComponents;
- (NSString *)stringByReplacingOccurrencesOfString:(NSString *)a withString:(NSString *)b;
- (NSString *)substringFromIndex:(NSUInteger)i; - (NSString *)substringToIndex:(NSUInteger)i; - (NSString *)substringWithRange:(NSRange)r;
- (NSRange)rangeOfString:(NSString *)s; - (NSRange)rangeOfString:(NSString *)s options:(NSUInteger)o;
- (NSRange)rangeOfCharacterFromSet:(NSCharacterSet *)s; - (NSRange)rangeOfCharacterFromSet:(NSCharacterSet *)s options:(NSUInteger)o;
- (NSComparisonResult)compare:(NSString *)s; - (double)doubleValue; - (NSInteger)integerValue; - (int)intValue; - (unsigned long long)unsignedLongLongValue;
- (NSData *)dataUsingEncoding:(NSUInteger)e; - (NSUInteger)lengthOfBytesUsingEncoding:(NSUInteger)e;
- (BOOL)writeToFile:(NSString *)p atomically:(BOOL)a encoding:(NSUInteger)e error:(NSError **)err;
- (BOOL)isAbsolutePath; - (const char *)fileSystemRepresentation; - (NSString *)stringByStandardizingPath; - (NSString *)stringByExpandingTildeInPath;
@end
@interface NSMutableString : NSString
+ (instancetype)string; + (instancetype)stringWithFormat:(NSString *)f, ...;
- (void)appendString:(NSString *)s; - (void)appendFormat:(NSString *)f, ...; - (void)setString:(NSString *)s;
- (void)replaceCharactersInRange:(NSRange)r withString:(NSString *)s;
@end
@interface NSData : NSObject
+ (instancetype)data; + (instancetype)dataWithBytes:(const void *)b length:(NSUInteger)l; + (instancetype)dataWithBytesNoCopy:(void *)b length:(NSUInteger)l;
+ (instancetype)dataWithBytesNoCopy:(void *)b length:(NSUInteger)l freeWhenDone:(BOOL)f;
+ (instancetype)dataWithContentsOfFile:(NSString *)p; + (instancetype)dataWithContentsOfFile:(NSString *)p options:(NSUInteger)o error:(NSError **)e;
+ (instancetype)dataWithContentsOfURL:(NSURL *)u options:(NSUInteger)o error:(NSError **)e;
- (instancetype)initWithBytes:(const void *)b length:(NSUInteger)l; - (instancetype)initWithContentsOfFile:(NSString *)p options:(NSUInteger)o error:(NSError **)e;
- (const void *)bytes; - (NSUInteger)length; - (void)getBytes:(void *)b length:(NSUInteger)l; - (void)getBytes:(void *)b range:(NSRange)r;
- (NSData *)subdataWithRange:(NSRange)r; - (BOOL)writeToFile:(NSString *)p atomically:(BOOL)a;
- (BOOL)writeToURL:(NSURL *)u options:(NSUInteger)o error:(NSError **)e;
- (NSString *)base64EncodedStringWithOptions:(NSUInteger)o;
@end
@interface NSMutableData : NSData
+ (instancetype)data; + (instancetype)dataWithLength:(NSUInteger)l; + (instancetype)dataWithCapacity:(NSUInteger)c;
- (void *)mutableBytes; - (void)appendBytes:(const void *)b length:(NSUInteger)l; - (void)appendData:(NSData *)d; - (void)setLength:(NSUInteger)l;
- (instancetype)initWithLength:(NSUInteger)l; - (instancetype)initWithCapacity:(NSUInteger)c;
@end
@interface NSArray<__covariant ObjectType> : NSObject <NSFastEnumeration>
+ (instancetype)array; + (instancetype)arrayWithObject:(id)o; + (instancetype)arrayWithObjects:(const id *)o count:(NSUInteger)c;
+ (instancetype)arrayWithObjects:(id)first, ...;
+ (instancetype)arrayWithArray:(NSArray *)a; + (instancetype)arrayWithContentsOfFile:(NSString *)p;
- (NSUInteger)count; - (ObjectType)objectAtIndex:(NSUInteger)i; - (ObjectType)objectAtIndexedSubscript:(NSUInteger)i;
- (BOOL)containsObject:(id)o; - (NSUInteger)indexOfObject:(id)o; - (ObjectType)firstObject; - (ObjectType)lastObject;
- (NSString *)componentsJoinedByString:(NSString *)s; - (NSArray *)sortedArrayUsingSelector:(SEL)sel;
- (NSArray *)sortedArrayUsingComparator:(NSComparator)cmp; - (BOOL)writeToFile:(NSString *)p atomically:(BOOL)a;
- (void)enumerateObjectsUsingBlock:(void (^)(ObjectType, NSUInteger, BOOL *))b;
- (NSUInteger)countByEnumeratingWithState:(void *)state objects:(id *)buffer count:(NSUInteger)len;
@end
@interface NSMutableArray<ObjectType> : NSArray<ObjectType>
+ (instancetype)array; + (instancetype)arrayWithCapacity:(NSUInteger)c; + (instancetype)arrayWithObjects:(id)first, ...;
- (void)addObject:(ObjectType)o; - (void)addObjectsFromArray:(NSArray *)a; - (void)insertObject:(ObjectType)o atIndex:(NSUInteger)i;
- (void)removeObject:(ObjectType)o; - (void)removeObjectAtIndex:(NSUInteger)i; - (void)removeAllObjects;
- (void)replaceObjectAtIndex:(NSUInteger)i withObject:(ObjectType)o; - (void)setObject:(ObjectType)o atIndexedSubscript:(NSUInteger)i;
@end
@interface NSSet<__covariant ObjectType> : NSObject <NSFastEnumeration>
+ (instancetype)set; + (instancetype)setWithArray:(NSArray *)a; + (instancetype)setWithObjects:(const id *)o count:(NSUInteger)c; + (instancetype)setWithObject:(id)o;
- (NSUInteger)count; - (BOOL)containsObject:(id)o; - (id)anyObject; - (NSArray *)allObjects;
- (NSUInteger)countByEnumeratingWithState:(void *)state objects:(id *)buffer count:(NSUInteger)len;
@end
@interface NSMutableSet<ObjectType> : NSSet<ObjectType>
+ (instancetype)set; + (instancetype)setWithCapacity:(NSUInteger)c; - (void)addObject:(ObjectType)o; - (void)removeObject:(ObjectType)o;
- (void)removeAllObjects; - (void)unionSet:(NSSet *)s;
@end
@interface NSDictionary<__covariant KeyType, __covariant ObjectType> : NSObject <NSFastEnumeration>
+ (instancetype)dictionary; + (instancetype)dictionaryWithObject:(id)o forKey:(id)k;
+ (instancetype)dictionaryWithObjects:(const id *)o forKeys:(const id *)k count:(NSUInteger)c; + (instancetype)dictionaryWithDictionary:(NSDictionary *)d;
+ (instancetype)dictionaryWithContentsOfFile:(NSString *)p;
- (NSUInteger)count; - (ObjectType)objectForKey:(KeyType)k; - (ObjectType)objectForKeyedSubscript:(KeyType)k;
- (NSArray<KeyType> *)allKeys; - (NSArray<ObjectType> *)allValues; - (id)valueForKey:(NSString *)k; - (BOOL)writeToFile:(NSString *)p atomically:(BOOL)a;
- (void)enumerateKeysAndObjectsUsingBlock:(void (^)(KeyType, ObjectType, BOOL *))b;
- (NSUInteger)countByEnumeratingWithState:(void *)state objects:(id *)buffer count:(NSUInteger)len;
@end
@interface NSMutableDictionary<KeyType, ObjectType> : NSDictionary<KeyType, ObjectType>
+ (instancetype)dictionary; + (instancetype)dictionaryWithCapacity:(NSUInteger)c; + (instancetype)dictionaryWithDictionary:(NSDictionary *)d;
- (void)setObject:(ObjectType)o forKey:(KeyType)k; - (void)setObject:(ObjectType)o forKeyedSubscript:(KeyType)k;
- (void)removeObjectForKey:(KeyType)k; - (void)removeAllObjects; - (void)addEntriesFromDictionary:(NSDictionary *)d;
@end
@interface NSEnumerator<__covariant ObjectType> : NSObject <NSFastEnumeration>
- (ObjectType)nextObject; - (NSArray<ObjectType> *)allObjects;
@end
@interface NSError : NSObject
+ (instancetype)errorWithDomain:(NSString *)d code:(NSInteger)c userInfo:(NSDictionary *)u;
- (NSString *)domain; - (NSInteger)code; - (NSDictionary *)userInfo; - (NSString *)localizedDescription;
@end
@interface NSBundle : NSObject
+ (instancetype)mainBundle; + (instancetype)bundleForClass:(Class)c; + (instancetype)bundleWithPath:(NSString *)p;
- (NSString *)bundlePath; - (NSString *)resourcePath; - (NSString *)executablePath; - (NSString *)bundleIdentifier;
- (NSString *)pathForResource:(NSString *)n ofType:(NSString *)t; - (NSURL *)URLForResource:(NSString *)n withExtension:(NSString *)t;
- (BOOL)loadAndReturnError:(NSError **)e; - (BOOL)load;
@end
@interface NSFileManager : NSObject
+ (instancetype)defaultManager;
- (BOOL)fileExistsAtPath:(NSString *)p; - (BOOL)fileExistsAtPath:(NSString *)p isDirectory:(BOOL *)d;
- (NSArray *)contentsOfDirectoryAtPath:(NSString *)p error:(NSError **)e;
- (NSDictionary *)attributesOfItemAtPath:(NSString *)p error:(NSError **)e;
- (BOOL)createDirectoryAtPath:(NSString *)p withIntermediateDirectories:(BOOL)i attributes:(NSDictionary *)a error:(NSError **)e;
- (BOOL)removeItemAtPath:(NSString *)p error:(NSError **)e;
- (BOOL)createFileAtPath:(NSString *)p contents:(NSData *)c attributes:(NSDictionary *)a;
- (BOOL)moveItemAtPath:(NSString *)a toPath:(NSString *)b error:(NSError **)e;
- (BOOL)copyItemAtPath:(NSString *)a toPath:(NSString *)b error:(NSError **)e;
- (NSString *)temporaryDirectory;
@end
@interface NSProcessInfo : NSObject
+ (instancetype)processInfo;
- (unsigned long long)physicalMemory; - (NSInteger)processorCount; - (NSDictionary *)environment; - (NSArray *)arguments;
- (NSString *)operatingSystemVersionString; - (NSTimeInterval)systemUptime; - (NSString *)globallyUniqueString;
@end
@interface NSDate : NSObject
+ (instancetype)date; + (instancetype)dateWithTimeIntervalSince1970:(NSTimeInterval)t;
- (NSTimeInterval)timeIntervalSinceDate:(NSDate *)d; - (NSTimeInterval)timeIntervalSince1970; - (NSComparisonResult)compare:(NSDate *)d;
@end
@interface NSValue : NSObject
+ (instancetype)valueWithBytes:(const void *)b objCType:(const char *)t; + (instancetype)valueWithRange:(NSRange)r;
- (void)getValue:(void *)v; - (const char *)objCType;
@end
@interface NSMethodSignature : NSObject
+ (instancetype)signatureWithObjCTypes:(const char *)t;
- (NSUInteger)numberOfArguments; - (const char *)getArgumentTypeAtIndex:(NSUInteger)i; - (NSUInteger)frameLength;
- (const char *)methodReturnType; - (NSUInteger)methodReturnLength;
@end
@interface NSInvocation : NSObject
+ (instancetype)invocationWithMethodSignature:(NSMethodSignature *)s;
- (void)setTarget:(id)t; - (void)setSelector:(SEL)s; - (void)setArgument:(void *)a atIndex:(NSInteger)i;
- (void)invoke; - (void)invokeWithTarget:(id)t; - (void)getReturnValue:(void *)v; - (void)setReturnValue:(void *)v;
- (NSMethodSignature *)methodSignature;
@end
@interface NSJSONSerialization : NSObject
+ (id)JSONObjectWithData:(NSData *)d options:(NSUInteger)o error:(NSError **)e;
+ (NSData *)dataWithJSONObject:(id)o options:(NSUInteger)o error:(NSError **)e;
@end
@interface NSPredicate : NSObject
+ (instancetype)predicateWithFormat:(NSString *)f, ...; + (instancetype)predicateWithBlock:(BOOL (^)(id, NSDictionary *))b;
- (BOOL)evaluateWithObject:(id)o;
@end
@interface NSArray (NSPredicateSupport)
- (NSArray *)filteredArrayUsingPredicate:(NSPredicate *)p;
@end
@interface NSCharacterSet : NSObject
+ (instancetype)characterSetWithCharactersInString:(NSString *)s; + (instancetype)whitespaceAndNewlineCharacterSet;
+ (instancetype)whitespaceCharacterSet; - (BOOL)characterIsMember:(unichar)c;
@end
@interface NSURL : NSObject
+ (instancetype)URLWithString:(NSString *)s; + (instancetype)fileURLWithPath:(NSString *)p; + (instancetype)fileURLWithPath:(NSString *)p isDirectory:(BOOL)d;
- (NSString *)path; - (NSString *)absoluteString; - (BOOL)isFileURL; - (const char *)fileSystemRepresentation; - (NSString *)lastPathComponent;
@end
@interface NSMapTable<KeyType, ObjectType> : NSObject
+ (instancetype)mapTableWithKeyOptions:(NSUInteger)k valueOptions:(NSUInteger)v; + (instancetype)strongToWeakObjectsMapTable;
+ (instancetype)strongToStrongObjectsMapTable; - (ObjectType)objectForKey:(KeyType)k; - (void)setObject:(ObjectType)o forKey:(KeyType)k;
- (void)removeObjectForKey:(KeyType)k; - (NSUInteger)count; - (NSEnumerator<KeyType> *)keyEnumerator; - (void)removeAllObjects;
@end
@interface NSNull : NSObject + (instancetype)null; @end
@interface NSException : NSObject
+ (instancetype)exceptionWithName:(NSString *)n reason:(NSString *)r userInfo:(NSDictionary *)u;
- (NSString *)name; - (NSString *)reason; - (NSDictionary *)userInfo;
- (NSArray<NSNumber *> *)callStackReturnAddresses; - (NSArray<NSString *> *)callStackSymbols;
@end
@interface NSAutoreleasePool : NSObject - (void)drain; @end
typedef void NSUncaughtExceptionHandler(NSException *);
NSUncaughtExceptionHandler *NSGetUncaughtExceptionHandler(void);
void NSSetUncaughtExceptionHandler(NSUncaughtExceptionHandler *);
id NSClassFromString(NSString *name);
void NSLog(NSString *f, ...);
NSString *NSTemporaryDirectory(void);
NSArray *NSSearchPathForDirectoriesInDomains(NSUInteger d, NSUInteger dom, BOOL e);
extern NSString *const NSLocalizedDescriptionKey; extern NSString *const NSUnderlyingErrorKey;
extern NSString *const NSCocoaErrorDomain; extern NSString *const NSInvalidArgumentException;
extern NSString *const NSOSStatusErrorDomain; extern NSString *const NSURLErrorDomain;
extern NSString *const NSFileType; extern NSString *const NSFileSize; extern NSString *const NSFileModificationDate;
enum { NSUTF8StringEncoding = 4, NSASCIIStringEncoding = 1, NSUnicodeStringEncoding = 10, NSISOLatin1StringEncoding = 5 };
enum { NSDataReadingMappedIfSafe = 1, NSDataReadingUncached = 2, NSDataWritingAtomic = 1, NSDataBase64Encoding64CharacterLineLength = 1 };
enum { NSJSONReadingMutableContainers = 1, NSJSONReadingMutableLeaves = 2, NSJSONWritingPrettyPrinted = 1 };
enum { NSFileTypeRegular = 0, NSFileTypeDirectory = 1 };
enum { NSCachesDirectory = 13, NSDocumentDirectory = 9, NSApplicationSupportDirectory = 14, NSUserDomainMask = 1, NSLibraryDirectory = 5 };
enum { NSOrderedAscending = -1, NSOrderedSame = 0, NSOrderedDescending = 1 };
enum { NSPointerFunctionsStrongMemory = 0, NSPointerFunctionsWeakMemory = 5 };

#ifdef __cplusplus
}
#endif
