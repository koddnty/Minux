#pragma once

#include <stdint.h>

#include "fsInode.h"

#define FS_NAME_MAX 32u
#define FS_MAX_PATH_PARTS 32u
#define FS_DIR_ENTRY_SIZE 64u
#define FS_MAX_DIR_ENTRIES (FS_BLOCK_SIZE / FS_DIR_ENTRY_SIZE)

typedef struct FsDirEntry {
    uint32_t inode_no;          // 子文件或子目录的 inode 编号
    uint8_t type;               // 子项类型
    uint8_t name_len;           // 文件名长度，不包含结尾的 '\0'
    uint16_t flags;             // 目录项标志，暂未启用
    char name[56];              // 子项名称
} FsDirEntry;

typedef char FsDirEntrySizeCheck[(sizeof(FsDirEntry) == FS_DIR_ENTRY_SIZE) ? 1 : -1];

/**
 * @brief 按绝对路径查找 inode。
 * @param path 以根目录为起点的路径。
 * @param inode_no 接收查找到的 inode 编号。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsLookupPath(const char* path, uint32_t* inode_no);

/**
 * @brief 解析路径并查找其父目录。
 * @param path 要创建或删除的绝对路径。
 * @param parent_inode 接收父目录 inode 编号。
 * @param name 接收最后一级名称。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsResolveParent(const char* path, uint32_t* parent_inode, char name[FS_NAME_MAX]);

/**
 * @brief 在目录中查找名称对应的目录项。
 * @param dir_inode 目录 inode 编号。
 * @param name 要查找的名称。
 * @param inode_no 接收子 inode 编号。
 * @param index 接收目录项下标，可传 0。
 * @return 找到返回 0，否则返回 -1。
 */
int miFsLookupChild(uint32_t dir_inode, const char* name,
                    uint32_t* inode_no, uint32_t* index);

/**
 * @brief 向目录追加一个目录项。
 * @param dir_inode 目录 inode 编号。
 * @param name 子项名称。
 * @param inode_no 子项 inode 编号。
 * @param type 子项类型，使用 FS_INODE_FILE 或 FS_INODE_DIR。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsAddDirEntry(uint32_t dir_inode, const char* name,
                    uint32_t inode_no, uint8_t type);

/**
 * @brief 从目录中删除一个目录项。
 * @param dir_inode 目录 inode 编号。
 * @param name 要删除的名称。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsRemoveDirEntry(uint32_t dir_inode, const char* name);

/**
 * @brief 读取目录中的全部目录项。
 * @param dir_inode 目录 inode 编号。
 * @param entries 接收目录项的数组。
 * @param capacity 数组容量。
 * @param count 接收实际目录项数量。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsReadDirectory(uint32_t dir_inode, FsDirEntry* entries,
                      uint32_t capacity, uint32_t* count);

/* 按下标读取目录项，成功返回 1，结束返回 0，失败返回 -1。 */
int miFsReadDirEntry(uint32_t dir_inode, uint32_t index, FsDirEntry* entry);

/* 移动或重命名目录项，不覆盖已有目标。 */
int miFsRename(const char* source, const char* destination);
