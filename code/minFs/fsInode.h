#pragma once

#include <stdint.h>

#include "fsMeta.h"

#define FS_INODE_MAGIC 0x494E4F44u
#define FS_INODE_FILE 1u
#define FS_INODE_DIR 2u
#define FS_INODE_DIRECT_COUNT 12u
#define FS_POINTERS_PER_BLOCK (FS_BLOCK_SIZE / sizeof(uint32_t))

typedef struct FsInode {
    uint32_t magic;                              // inode 魔数
    uint16_t type;                               // 文件类型
    uint16_t mode;                               // 文件模式，暂未启用
    uint32_t size;                               // 文件大小，单位为字节
    uint32_t block_count;                       // 已使用的数据块数量
    uint32_t link_count;                        // 硬链接数量，当前固定为 1
    uint32_t direct[FS_INODE_DIRECT_COUNT];     // 12 个直接数据块地址
    uint32_t indirect1;                         // 一级间接地址块
    uint32_t indirect2;                         // 二级间接地址块
    uint32_t indirect3;                         // 三级间接地址块
    uint32_t parent_inode;                      // 父目录 inode 编号
    uint32_t mtime;                              // 修改时间，暂未启用
    char name[32];                              // 文件名
    uint8_t reserved[8];                        // 保留字段
} FsInode;

typedef char FsInodeSizeCheck[(sizeof(FsInode) == FS_INODE_SIZE) ? 1 : -1];

/**
 * @brief 读取指定 inode。
 * @param inode_no inode 编号。
 * @param inode 接收 inode 数据的地址。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsReadInode(uint32_t inode_no, FsInode* inode);

/**
 * @brief 将 inode 写回 inode 表。
 * @param inode_no inode 编号。
 * @param inode 要写入的 inode 数据。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsWriteInode(uint32_t inode_no, const FsInode* inode);

/**
 * @brief 获取 inode 的第一个逻辑数据块并按需分配。
 * @param inode inode 数据，可能因分配间接块而被更新。
 * @param logical_block 文件内逻辑块号，从 0 开始。
 * @param allocate 非零时允许分配缺失的地址块和数据块。
 * @param physical_block 接收文件系统逻辑块号。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsInodeGetBlock(FsInode* inode, uint32_t logical_block,
                      int allocate, uint32_t* physical_block);

/**
 * @brief 截断 inode 并释放超出新长度的数据块。
 * @param inode inode 数据。
 * @param new_size 截断后的字节数。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsInodeTrim(FsInode* inode, uint32_t new_size);

/**
 * @brief 释放 inode 当前占用的全部数据块和间接地址块。
 * @param inode inode 数据。
 * @return 成功返回 0，失败返回 -1。
 */
int miFsInodeFreeBlocks(FsInode* inode);
