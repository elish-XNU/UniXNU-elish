// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef ELISH_INPUT_LOG_H
#define ELISH_INPUT_LOG_H

#include <stdarg.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
size_t qcom_usb_debug_write(const void *, size_t);
#ifndef __cplusplus
int vsnprintf(char *, size_t, const char *, va_list);
#endif
#ifdef __cplusplus
}
#endif

static inline void elish_input_log(const char *format, ...) __attribute__((format(printf, 1, 2)));
static inline void elish_input_log(const char *format, ...)
{
    char message[256];
    va_list args;
    va_start(args, format);
    int length = vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    if (length > 0 && (size_t)length < sizeof(message))
        (void)qcom_usb_debug_write(message, (size_t)length);
}

#endif
