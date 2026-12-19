#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 从内核堆分配字节块。
 * @param size 数据区长度。
 * @return 成功返回对齐的地址，失败返回 0。
 */
void* kmalloc(size_t size);

/* 释放 kmalloc 返回的地址，空指针无操作。 */
void kfree(void* ptr);

#ifdef __cplusplus
}
#endif
