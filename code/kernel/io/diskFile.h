#pragma once

#include "file.h"

/* 创建指向指定 inode 的打开文件对象。 */
File* miCoreOpenDiskFile(const char* path, int flags);
