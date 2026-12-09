#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef uint32_t CC_LONG;
#define CC_SHA256_DIGEST_LENGTH 32
#define CC_SHA1_DIGEST_LENGTH 20
#define CC_MD5_DIGEST_LENGTH 16
typedef struct { uint32_t state[8]; uint64_t bitcount; unsigned char buffer[64]; } CC_SHA256_CTX;
typedef struct { uint32_t state[5]; uint64_t bitcount; unsigned char buffer[64]; } CC_SHA1_CTX;
int CC_SHA256_Init(CC_SHA256_CTX *); int CC_SHA256_Update(CC_SHA256_CTX *, const void *, CC_LONG); int CC_SHA256_Final(unsigned char *, CC_SHA256_CTX *);
unsigned char *CC_SHA256(const void *, CC_LONG, unsigned char *);
int CC_SHA1_Init(CC_SHA1_CTX *); int CC_SHA1_Update(CC_SHA1_CTX *, const void *, CC_LONG); int CC_SHA1_Final(unsigned char *, CC_SHA1_CTX *);
unsigned char *CC_SHA1(const void *, CC_LONG, unsigned char *);
int CCRandomGenerateBytes(void *bytes, size_t count);

#ifdef __cplusplus
}
#endif
