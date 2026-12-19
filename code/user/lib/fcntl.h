#pragma once

#include "abi/fcntl.h"

/* 打开文件，成功返回描述符。 */
int open(const char* path, int flags, ...);

/* 创建或截断普通文件，返回可写描述符。 */
int creat(const char* path);
