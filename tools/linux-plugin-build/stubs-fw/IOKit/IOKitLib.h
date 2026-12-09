#pragma once
#include <stdint.h>
#include <mach/mach.h>
#include <CoreFoundation/CoreFoundation.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef mach_port_t io_object_t; typedef io_object_t io_service_t; typedef io_object_t io_connect_t; typedef io_object_t io_iterator_t;
typedef io_object_t io_registry_entry_t; typedef kern_return_t IOReturn;
#define kIOReturnSuccess 0
#define kIOReturnError 0x2bc
#define kIOReturnNoMemory 0x2bd
#define kIOReturnNotFound 0x2c2
#define kIOReturnNotPermitted 0x2c2
#define kIOReturnUnsupported 0x2c7
#define kIOMainPortDefault 0
#define kIOMasterPortDefault 0
#define IO_OBJECT_NULL 0
CFMutableDictionaryRef IOServiceMatching(const char *name);
io_service_t IOServiceGetMatchingService(mach_port_t port, CFDictionaryRef matching);
CFMutableDictionaryRef IOBSDNameMatching(mach_port_t, uint32_t, const char *);
io_iterator_t IOServiceGetMatchingServices(mach_port_t, CFDictionaryRef, io_iterator_t *);
IOReturn IOServiceOpen(io_service_t s, mach_port_t task, uint32_t type, io_connect_t *conn);
IOReturn IOServiceClose(io_connect_t conn);
IOReturn IOServiceGetBusyState(io_service_t, uint32_t *);
IOReturn IOObjectRetain(io_object_t); IOReturn IOObjectRelease(io_object_t);
IOReturn IORegistryEntryGetRegistryEntryID(io_registry_entry_t, uint64_t *id);
CFTypeRef IORegistryEntryCreateCFProperty(io_registry_entry_t, CFStringRef key, CFAllocatorRef a, uint32_t opts);
CFTypeRef IORegistryEntrySearchCFProperty(io_registry_entry_t, const char *plane, CFStringRef key, CFAllocatorRef a, uint32_t opts);
IOReturn IORegistryEntryGetName(io_registry_entry_t, char *name);
io_object_t IOIteratorNext(io_iterator_t it); IOReturn IOIteratorReset(io_iterator_t it);
IOReturn IOConnectCallStructMethod(io_connect_t c, uint32_t index, const void *in, size_t inSize, void *out, size_t *outSize);
IOReturn IOConnectCallMethod(io_connect_t c, uint32_t sel, const uint64_t *in, uint32_t inCnt, const void *inStruct, size_t inStructCnt, uint64_t *out, uint32_t *outCnt, void *outStruct, size_t *outStructCnt);
IOReturn IOConnectMapMemory64(io_connect_t c, uint32_t type, task_port_t task, mach_vm_address_t *addr, mach_vm_size_t *size, uint32_t opts);
IOReturn IOConnectUnmapMemory64(io_connect_t c, uint32_t type, task_port_t task, mach_vm_address_t addr);
IOReturn IOConnectAddRef(io_connect_t); IOReturn IOConnectRelease(io_connect_t);
void IOServiceCloseFn(void);

#ifdef __cplusplus
}
#endif
