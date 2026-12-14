#include "fsSys.h"
#include "minFs/fsTree.h"
#include "copyFs.h"
#include "test_build.h"

#include <stdio.h>

static void listRoot(void) {
    FsDirEntry entries[FS_MAX_DIR_ENTRIES];
    uint32_t count = 0;

    if (miCoreReadDirectory("/", entries, FS_MAX_DIR_ENTRIES, &count) != 0) {
        printf("读取根目录失败\n");
        return;
    }
    for (uint32_t i = 0; i < count; i++) {
        printf("  %c %-12s inode=%u\n",
               entries[i].type == FS_INODE_DIR ? 'd' : 'f',
               entries[i].name, entries[i].inode_no);
    }
}

int main(int argc, char** argv) {
    const char* image = argc > 1 ? argv[1] : "../nvme0virtual";
    const char* kernel_path = argc > 2 ? argv[2] : "bin/kernel.bin";
    uint64_t bytes;
    uint32_t total_blocks;

    printf("building file system ...\n");
    if (miDiskOpen(image) != 0 || miDiskGetSize(&bytes) != 0 ||
        bytes <= (uint64_t)FS_START_LBA * MI_SECTOR_SIZE) {
        perror(image);
        miDiskClose();
        return 1;
    }
    total_blocks = (uint32_t)((bytes - (uint64_t)FS_START_LBA * MI_SECTOR_SIZE) / FS_BLOCK_SIZE);
    if (miCoreFormatFileSystem(total_blocks) != 0 ||
        miCoreMakeDir("/", "root") != 0 || miCoreMakeDir("/root", "kernel") != 0 ||
        miCopyFile(kernel_path, "/root/kernel", "kernel") != 0 ||
        miTestBuildInstall() != 0 || miAppsBuildInstall() != 0) {
        printf("构建文件系统失败\n");
        miDiskClose();
        return 1;
    }
    listRoot();
    miDiskClose();
    return 0;
}
