#include "fsBlock.h"

#include "readSector.h"

int miFsReadBlock(uint32_t block, void* buffer) {
    if (buffer == 0) {
        return -1;
    }

    return miReadSector(
        FS_START_LBA + block * FS_SECTOR_PER_BLOCK,
        buffer,
        FS_SECTOR_PER_BLOCK
    );
}

int miFsWriteBlock(uint32_t block, const void* buffer) {
    if (buffer == 0) {
        return -1;
    }

    return miWriteSector(
        FS_START_LBA + block * FS_SECTOR_PER_BLOCK,
        buffer,
        FS_SECTOR_PER_BLOCK
    );
}
