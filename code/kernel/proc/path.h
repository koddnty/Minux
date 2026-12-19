#pragma once

#include "abi/path.h"

/* 将路径解析为绝对路径。 */
int miCoreResolvePath(const char* path, char result[MI_PATH_SIZE]);
