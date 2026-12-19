#pragma once

#include "abi/path.h"

/* 修改当前工作目录。 */
int chdir(const char* path);
/* 获取当前工作目录。 */
int getcwd(char* buffer, unsigned int size);
/* 获取文件系统空间统计。 */
int dfstat(MiDiskStat* stat);
