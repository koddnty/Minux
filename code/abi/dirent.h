#pragma once

#include <stdint.h>

#define MI_DIRENT_FILE 1
#define MI_DIRENT_DIR 2

typedef struct MiDirEntry {
    uint32_t type;       // 文件类型
    char name[32];       // 文件名
} MiDirEntry;
