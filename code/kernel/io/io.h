#pragma once

#include <stdint.h>

#include "kernel/base.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 初始化默认 Console、TTY 和标准文件对象。 */
int miIoInitialize(void);

/**
 * @brief 为进程创建默认文件描述符表。
 * @param pid 进程编号。
 * @param table 返回文件描述符表地址。
 * @return 成功返回 0，失败返回 -1。
 */
int miCoreInitializeFileTable(pid_t pid, void** table);

/**
 * @brief 复制父进程的文件描述符引用。
 * @param parent 父进程文件描述符表。
 * @param child 子进程文件描述符表。
 * @return 成功返回 0，失败返回 -1。
 */
int miCoreCloneFileTable(void* parent, void* child);

/* 释放进程文件描述符表中的文件引用。 */
void miCoreReleaseFileTable(void* table);

#ifdef __cplusplus
}
#endif
