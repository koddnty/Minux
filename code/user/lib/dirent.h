#pragma once

#include "abi/dirent.h"

/* 按下标读取目录项，成功返回 1，结束返回 0，失败返回 -1。 */
int readdir(const char* path, unsigned int index, MiDirEntry* entry);
