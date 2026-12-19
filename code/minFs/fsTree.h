#pragma once

#include <stdint.h>

#include "fsDirectory.h"

/* 按 inode 和偏移读取普通文件。 */
int miFsReadFileAt(uint32_t inode_no, void* buffer, uint32_t offset, uint32_t size);

/* 按 inode 和偏移写入普通文件，间隙填零。 */
int miFsWriteFileAt(uint32_t inode_no, const void* buffer, uint32_t offset, uint32_t size);

/* 创建空的普通文件。 */
int miFsCreateFile(const char* path, uint32_t* inode_no);

/* 截断普通文件。 */
int miFsTruncateFile(uint32_t inode_no);

/**
 * @brief 挂载已有文件系统。
 * @return 成功返回 0，失败返回 -1。
 */
int miCoreMountFileSystem(void);

/**
 * @brief 在磁盘上格式化并初始化文件系统。
 * @param total_blocks 文件系统区域包含的逻辑块数。
 * @return 成功返回 0，失败返回 -1。
 */
int miCoreFormatFileSystem(uint32_t total_blocks);

/**
 * @brief 读取文件的一段内容。
 * @param path 文件绝对路径。
 * @param buffer 接收数据的缓冲区。
 * @param offset 文件内起始偏移。
 * @param buffer_size 缓冲区容量。
 * @return 成功返回读取字节数，失败返回 -1。
 */
int miCoreReadFile(const char* path, void* buffer,
                   uint32_t offset, uint32_t buffer_size);

/**
 * @brief 创建或覆盖一个文件。
 * @param parent_path 父目录绝对路径。
 * @param name 文件名。
 * @param buffer 要写入的内容。
 * @param size 内容字节数。
 * @return 成功返回 0，失败返回 -1。
 */
int miCoreWriteFile(const char* parent_path, const char* name,
                    const void* buffer, uint32_t size);

/**
 * @brief 创建一个目录。
 * @param parent_path 父目录绝对路径。
 * @param name 新目录名。
 * @return 成功返回 0，失败返回 -1。
 */
int miCoreMakeDir(const char* parent_path, const char* name);

/**
 * @brief 删除一个空目录或普通文件。
 * @param path 要删除的绝对路径。
 * @return 成功返回 0，失败返回 -1。
 */
int miCoreDelete(const char* path);

/**
 * @brief 读取目录内容。
 * @param path 目录绝对路径。
 * @param entries 接收目录项的数组。
 * @param capacity 数组容量。
 * @param count 接收实际返回数量。
 * @return 成功返回 0，失败返回 -1。
 */
int miCoreReadDirectory(const char* path, FsDirEntry* entries,
                        uint32_t capacity, uint32_t* count);
