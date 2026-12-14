#pragma once

#include "minFs/fsTree.h"

/**
 * @brief 将宿主机文件复制到文件系统。
 * @param local_path 宿主机文件路径。
 * @param disk_path 文件系统父目录路径。
 * @param name 文件系统内文件名。
 * @return 成功返回 0，失败返回 -1。
 */
int miCopyFile(const char* local_path, const char* disk_path, const char* name);
