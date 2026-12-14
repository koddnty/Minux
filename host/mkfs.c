#include "fsSys.h"
#include "minFs/fsTree.h"

#include <stdio.h>

int main(int argc, char** argv) {
    uint64_t bytes;
    uint32_t total_blocks;

    if (argc != 2) {
        printf("用法: %s <磁盘镜像>\n", argv[0]);
        return 2;
    }
    if (miDiskOpen(argv[1]) != 0 || miDiskGetSize(&bytes) != 0 ||
        bytes <= (uint64_t)FS_START_LBA * MI_SECTOR_SIZE) {
        printf("无法打开磁盘镜像: %s\n", argv[1]);
        miDiskClose();
        return 1;
    }

    total_blocks = (uint32_t)((bytes - (uint64_t)FS_START_LBA * MI_SECTOR_SIZE) / FS_BLOCK_SIZE);
    if (miCoreFormatFileSystem(total_blocks) != 0) {
        printf("格式化文件系统失败\n");
        miDiskClose();
        return 1;
    }
    printf("文件系统格式化完成：%u 个逻辑块\n", total_blocks);
    miDiskClose();
    return 0;
}
