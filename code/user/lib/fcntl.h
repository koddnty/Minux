#pragma once

#include "abi/fcntl.h"

/* 打开文件，成功返回描述符。 */
int open(const char* path, int flags, ...);
