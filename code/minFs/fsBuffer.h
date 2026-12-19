#pragma once

#include <stdint.h>
#include "fsMeta.h"

#ifdef MINUX_KERNEL_FS
#include "kernel/memory/kheap.h"
#else
#include <stdlib.h>
#endif

/* 内核和宿主机分别从各自的堆分配磁盘块缓冲区。 */
static inline void* fsBufferAllocate(void) {
#ifdef MINUX_KERNEL_FS
    return kmalloc(FS_BLOCK_SIZE);
#else
    return malloc(FS_BLOCK_SIZE);
#endif
}

static inline void fsBufferFree(void* buffer) {
#ifdef MINUX_KERNEL_FS
    kfree(buffer);
#else
    free(buffer);
#endif
}

/* cleanup 在变量离开作用域时释放缓冲区。 */
static inline void fsReleaseBytes(uint8_t** buffer) {
    fsBufferFree(*buffer);
}

static inline void fsReleasePointers(uint32_t** buffer) {
    fsBufferFree(*buffer);
}
