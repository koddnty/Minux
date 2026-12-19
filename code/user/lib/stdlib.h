#pragma once

#include <stddef.h>

/* 分配对齐的用户堆空间，失败返回 0。 */
void* malloc(size_t size);
/* 释放 malloc 返回的地址，空指针无操作。 */
void free(void* ptr);

/* 结束当前进程。 */
void exit(int status);
