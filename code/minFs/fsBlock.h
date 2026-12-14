#pragma once

#include <stdint.h>

#define FS_START_LBA 128u
#define FS_BLOCK_SIZE 2048u
#define FS_SECTOR_PER_BLOCK 4u

/**
 * @brief 读取一个文件系统逻辑块。
 * @param block 逻辑块号。
 * @param buffer 接收数据的 2KB 缓冲区。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsReadBlock(uint32_t block, void* buffer);

/**
 * @brief 写入一个文件系统逻辑块。
 * @param block 逻辑块号。
 * @param buffer 写入数据的 2KB 缓冲区。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsWriteBlock(uint32_t block, const void* buffer);
