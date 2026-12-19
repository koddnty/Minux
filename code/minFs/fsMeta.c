#include "fsMeta.h"
#include "fsBuffer.h"

#include <string.h>

static FsSuperBlock fs_super_block;
static int fs_mounted;

static uint32_t fsCeilDiv(uint32_t value, uint32_t divisor) {
    return (value + divisor - 1) / divisor;
}

static int fsWriteSuperBlock(void) {
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return -1;

    memset(buffer, 0, FS_BLOCK_SIZE);
    memcpy(buffer, &fs_super_block, sizeof(fs_super_block));
    return miFsWriteBlock(0, buffer);
}

static int fsBitmapRead(uint32_t start, uint32_t bit, uint8_t* buffer) {
    uint32_t block = start + bit / (FS_BLOCK_SIZE * 8);
    return miFsReadBlock(block, buffer);
}

static int fsBitmapWrite(uint32_t start, uint32_t bit, const uint8_t* buffer) {
    uint32_t block = start + bit / (FS_BLOCK_SIZE * 8);
    return miFsWriteBlock(block, buffer);
}

static int fsBitmapGet(uint32_t start, uint32_t bit) {
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return -1;
    uint32_t offset = bit % (FS_BLOCK_SIZE * 8);

    if (fsBitmapRead(start, bit, buffer) != 0) {
        return -1;
    }

    return (buffer[offset / 8] >> (offset % 8)) & 1u;
}

static int fsBitmapSet(uint32_t start, uint32_t bit, int used) {
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return -1;
    uint32_t offset = bit % (FS_BLOCK_SIZE * 8);
    uint8_t mask = (uint8_t)(1u << (offset % 8));

    if (fsBitmapRead(start, bit, buffer) != 0) {
        return -1;
    }

    if (used) {
        buffer[offset / 8] |= mask;
    } else {
        buffer[offset / 8] &= (uint8_t)~mask;
    }

    return fsBitmapWrite(start, bit, buffer);
}

int miFsMount(void) {
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return -1;

    if (miFsReadBlock(0, buffer) != 0) {
        return -1;
    }

    memcpy(&fs_super_block, buffer, sizeof(fs_super_block));

    if (fs_super_block.magic != FS_MAGIC ||
        fs_super_block.version != FS_VERSION ||
        fs_super_block.block_size != FS_BLOCK_SIZE ||
        fs_super_block.inode_count != FS_MAX_INODES ||
        fs_super_block.data_start >= fs_super_block.total_blocks) {
        fs_mounted = 0;
        return -1;
    }

    fs_mounted = 1;
    return 0;
}

int miFsEnsureMounted(void) {
    return fs_mounted ? 0 : miFsMount();
}

int miFsFormat(uint32_t total_blocks) {
    uint32_t block_bitmap_blocks;
    uint32_t inode_bitmap_blocks;
    uint32_t inode_table_blocks;
    uint32_t metadata_blocks;
    uint8_t* zero __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!zero) return -1;

    if (total_blocks == 0) {
        return -1;
    }

    block_bitmap_blocks = fsCeilDiv(total_blocks, FS_BLOCK_SIZE * 8);
    inode_bitmap_blocks = fsCeilDiv(FS_MAX_INODES, FS_BLOCK_SIZE * 8);
    inode_table_blocks = fsCeilDiv(
        FS_MAX_INODES * FS_INODE_SIZE,
        FS_BLOCK_SIZE
    );
    metadata_blocks = 1 + block_bitmap_blocks + inode_bitmap_blocks +
                      inode_table_blocks;

    if (metadata_blocks >= total_blocks) {
        return -1;
    }

    memset(&fs_super_block, 0, sizeof(fs_super_block));
    fs_super_block.magic = FS_MAGIC;
    fs_super_block.version = FS_VERSION;
    fs_super_block.block_size = FS_BLOCK_SIZE;
    fs_super_block.total_blocks = total_blocks;
    fs_super_block.inode_count = FS_MAX_INODES;
    fs_super_block.free_blocks = total_blocks - metadata_blocks;
    fs_super_block.free_inodes = FS_MAX_INODES - 1;
    fs_super_block.block_bitmap_start = 1;
    fs_super_block.block_bitmap_blocks = block_bitmap_blocks;
    fs_super_block.inode_bitmap_start =
        fs_super_block.block_bitmap_start + block_bitmap_blocks;
    fs_super_block.inode_bitmap_blocks = inode_bitmap_blocks;
    fs_super_block.inode_table_start =
        fs_super_block.inode_bitmap_start + inode_bitmap_blocks;
    fs_super_block.inode_table_blocks = inode_table_blocks;
    fs_super_block.data_start = metadata_blocks;
    fs_super_block.root_inode = 0;
    fs_mounted = 1;

    memset(zero, 0, FS_BLOCK_SIZE);

    if (fsWriteSuperBlock() != 0) {
        return -1;
    }

    for (uint32_t i = 0; i < block_bitmap_blocks; i++) {
        if (miFsWriteBlock(fs_super_block.block_bitmap_start + i, zero) != 0) {
            return -1;
        }
    }

    for (uint32_t i = 0; i < inode_bitmap_blocks; i++) {
        if (miFsWriteBlock(fs_super_block.inode_bitmap_start + i, zero) != 0) {
            return -1;
        }
    }

    for (uint32_t i = 0; i < inode_table_blocks; i++) {
        if (miFsWriteBlock(fs_super_block.inode_table_start + i, zero) != 0) {
            return -1;
        }
    }

    for (uint32_t block = 0; block < metadata_blocks; block++) {
        if (fsBitmapSet(fs_super_block.block_bitmap_start, block, 1) != 0) {
            return -1;
        }
    }

    for (uint32_t block = total_blocks;
         block < block_bitmap_blocks * FS_BLOCK_SIZE * 8;
         block++) {
        if (fsBitmapSet(fs_super_block.block_bitmap_start, block, 1) != 0) {
            return -1;
        }
    }

    if (fsBitmapSet(fs_super_block.inode_bitmap_start, 0, 1) != 0) {
        return -1;
    }

    return fsWriteSuperBlock();
}

const FsSuperBlock* miFsGetSuperBlock(void) {
    return fs_mounted ? &fs_super_block : 0;
}

uint32_t miFsAllocBlock(void) {
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return 0;
    uint32_t bits_per_block = FS_BLOCK_SIZE * 8;

    if (miFsEnsureMounted() != 0 || fs_super_block.free_blocks == 0) {
        return 0;
    }

    for (uint32_t block = fs_super_block.data_start;
         block < fs_super_block.total_blocks;
         block++) {
        uint32_t offset = block % bits_per_block;

        if (fsBitmapRead(fs_super_block.block_bitmap_start, block, buffer) != 0) {
            return 0;
        }

        if ((buffer[offset / 8] & (1u << (offset % 8))) == 0) {
            buffer[offset / 8] |= (uint8_t)(1u << (offset % 8));

            if (fsBitmapWrite(fs_super_block.block_bitmap_start, block, buffer) != 0) {
                return 0;
            }

            fs_super_block.free_blocks--;
            if (fsWriteSuperBlock() != 0) {
                return 0;
            }

            memset(buffer, 0, FS_BLOCK_SIZE);
            if (miFsWriteBlock(block, buffer) != 0) {
                return 0;
            }

            return block;
        }
    }

    return 0;
}

int miFsFreeBlock(uint32_t block) {
    if (miFsEnsureMounted() != 0 ||
        block < fs_super_block.data_start ||
        block >= fs_super_block.total_blocks ||
        fsBitmapGet(fs_super_block.block_bitmap_start, block) != 1) {
        return -1;
    }

    if (fsBitmapSet(fs_super_block.block_bitmap_start, block, 0) != 0) {
        return -1;
    }

    fs_super_block.free_blocks++;
    return fsWriteSuperBlock();
}

uint32_t miFsAllocInode(void) {
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return FS_INVALID_INODE;

    if (miFsEnsureMounted() != 0 || fs_super_block.free_inodes == 0) {
        return FS_INVALID_INODE;
    }

    for (uint32_t inode = 1; inode < fs_super_block.inode_count; inode++) {
        uint32_t offset = inode % (FS_BLOCK_SIZE * 8);

        if (fsBitmapRead(fs_super_block.inode_bitmap_start, inode, buffer) != 0) {
            return FS_INVALID_INODE;
        }

        if ((buffer[offset / 8] & (1u << (offset % 8))) == 0) {
            buffer[offset / 8] |= (uint8_t)(1u << (offset % 8));

            if (fsBitmapWrite(fs_super_block.inode_bitmap_start, inode, buffer) != 0) {
                return FS_INVALID_INODE;
            }

            fs_super_block.free_inodes--;
            if (fsWriteSuperBlock() != 0) {
                return FS_INVALID_INODE;
            }

            return inode;
        }
    }

    return FS_INVALID_INODE;
}

int miFsFreeInode(uint32_t inode_no) {
    if (miFsEnsureMounted() != 0 ||
        inode_no == 0 ||
        inode_no >= fs_super_block.inode_count ||
        fsBitmapGet(fs_super_block.inode_bitmap_start, inode_no) != 1) {
        return -1;
    }

    if (fsBitmapSet(fs_super_block.inode_bitmap_start, inode_no, 0) != 0) {
        return -1;
    }

    fs_super_block.free_inodes++;
    return fsWriteSuperBlock();
}
