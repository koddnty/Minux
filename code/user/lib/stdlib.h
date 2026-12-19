#pragma once

#include <stddef.h>

/* 分配对齐的用户堆空间，失败返回 0。 */
void* malloc(size_t size);
/* 释放 malloc 返回的地址，空指针无操作。 */
void free(void* ptr);

/* 结束当前进程。 */
void exit(int status);

/* 获取环境变量，返回值在下一次 getenv 调用时更新。 */
char* getenv(const char* name);
/* 设置环境变量，overwrite 非零时覆盖已有值。 */
int setenv(const char* name, const char* value, int overwrite);
