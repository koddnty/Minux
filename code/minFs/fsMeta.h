#pragma once

#include <stdint.h>

#include "fsBlock.h"

#define FS_MAGIC 0x4D465331u
#define FS_VERSION 1u
#define FS_MAX_INODES 1024u
#define FS_INODE_SIZE 128u
#define FS_NULL_BLOCK 0u
#define FS_INVALID_INODE 0xFFFFFFFFu

typedef struct FsSuperBlock {
    uint32_t magic;                     // 文件系统魔数，用于识别文件系统
    uint32_t version;                   // 文件系统格式版本
    uint32_t block_size;                // 逻辑块大小，单位为字节
    uint32_t total_blocks;              // 文件系统包含的逻辑块总数
    uint32_t inode_count;               // inode 总数上限
    uint32_t free_blocks;               // 当前空闲数据块数量
    uint32_t free_inodes;               // 当前空闲 inode 数量
    uint32_t block_bitmap_start;        // 数据块位图起始逻辑块号
    uint32_t block_bitmap_blocks;       // 数据块位图占用的逻辑块数
    uint32_t inode_bitmap_start;        // inode 位图起始逻辑块号
    uint32_t inode_bitmap_blocks;       // inode 位图占用的逻辑块数
    uint32_t inode_table_start;         // inode 表起始逻辑块号
    uint32_t inode_table_blocks;        // inode 表占用的逻辑块数
    uint32_t data_start;                // 数据区域起始逻辑块号
    uint32_t root_inode;                // 根目录对应的 inode 编号
} FsSuperBlock;

/**
 * @brief 从磁盘加载文件系统超级块。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsMount(void);

/**
 * @brief 确保文件系统已经挂载。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsEnsureMounted(void);

/**
 * @brief 初始化文件系统的元数据区域。
 * @param total_blocks 文件系统可用的逻辑块数。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsFormat(uint32_t total_blocks);

/**
 * @brief 获取当前文件系统的超级块。
 * @return 已挂载的超级块，未挂载时返回 0。
 */
const FsSuperBlock* miFsGetSuperBlock(void);

/**
 * @brief 分配一个空闲数据块。
 * @return 成功返回逻辑块号，失败返回 0。
 */
uint32_t miFsAllocBlock(void);

/**
 * @brief 释放一个数据块。
 * @param block 要释放的逻辑块号。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsFreeBlock(uint32_t block);

/**
 * @brief 分配一个空闲 inode 编号。
 * @return 成功返回 inode 编号，失败返回 FS_INVALID_INODE。
 */
uint32_t miFsAllocInode(void);

/**
 * @brief 释放一个 inode 编号。
 * @param inode_no 要释放的 inode 编号。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsFreeInode(uint32_t inode_no);
