#pragma once

#include <stdint.h>

/* 内核日志输出。 */
void kVagScroll(uint32_t n);
void kVagclear(void);
void kVagputs(const char* s);
void kVagputc(char c);

/* 支持 %c %s %d %u %x %% 和换行。 */
void kVagprintf(const char* fmt, ...);

#ifdef __cplusplus
extern "C" {
#endif

int kernel_write(int fd, const void* buffer, uint32_t size);

#ifdef __cplusplus
}
#endif
