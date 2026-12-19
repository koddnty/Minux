#include "fsInode.h"
#include "fsBuffer.h"

#include <string.h>

static int fsInodeLocation(uint32_t inode_no, uint32_t* block, uint32_t* offset) {
    const FsSuperBlock* super = miFsGetSuperBlock();
    uint32_t per_block = FS_BLOCK_SIZE / FS_INODE_SIZE;

    if (super == 0 || inode_no >= super->inode_count) {
        return -1;
    }

    *block = super->inode_table_start + inode_no / per_block;
    *offset = (inode_no % per_block) * FS_INODE_SIZE;
    return 0;
}

static int fsReadPointers(uint32_t block, uint32_t pointers[FS_POINTERS_PER_BLOCK]) {
    return miFsReadBlock(block, pointers);
}

static int fsWritePointers(uint32_t block, const uint32_t pointers[FS_POINTERS_PER_BLOCK]) {
    return miFsWriteBlock(block, pointers);
}

static int fsPointerIndexes(uint32_t logical, uint32_t indexes[3], uint32_t* depth) {
    uint32_t double_limit = FS_POINTERS_PER_BLOCK * FS_POINTERS_PER_BLOCK;

    if (logical < FS_INODE_DIRECT_COUNT) {
        *depth = 0;
        indexes[0] = logical;
        return 0;
    }

    logical -= FS_INODE_DIRECT_COUNT;
    if (logical < FS_POINTERS_PER_BLOCK) {
        *depth = 1;
        indexes[0] = logical;
        return 0;
    }

    logical -= FS_POINTERS_PER_BLOCK;
    if (logical < double_limit) {
        *depth = 2;
        indexes[0] = logical / FS_POINTERS_PER_BLOCK;
        indexes[1] = logical % FS_POINTERS_PER_BLOCK;
        return 0;
    }

    logical -= double_limit;
    if (logical < double_limit * FS_POINTERS_PER_BLOCK) {
        *depth = 3;
        indexes[0] = logical / double_limit;
        indexes[1] = (logical / FS_POINTERS_PER_BLOCK) % FS_POINTERS_PER_BLOCK;
        indexes[2] = logical % FS_POINTERS_PER_BLOCK;
        return 0;
    }

    return -1;
}

static int fsPointerBlockEmpty(const uint32_t pointers[FS_POINTERS_PER_BLOCK]) {
    for (uint32_t i = 0; i < FS_POINTERS_PER_BLOCK; i++) {
        if (pointers[i] != FS_NULL_BLOCK) {
            return 0;
        }
    }
    return 1;
}

static int fsClearPointer(uint32_t block, uint32_t depth, const uint32_t* indexes) {
    uint32_t* pointers __attribute__((cleanup(fsReleasePointers))) = fsBufferAllocate();
    if (!pointers) return -1;
    uint32_t child;

    if (fsReadPointers(block, pointers) != 0) {
        return -1;
    }

    child = pointers[indexes[0]];
    if (child == FS_NULL_BLOCK) {
        return 0;
    }

    if (depth == 1) {
        if (miFsFreeBlock(child) != 0) {
            return -1;
        }
        pointers[indexes[0]] = FS_NULL_BLOCK;
    } else {
        if (fsClearPointer(child, depth - 1, indexes + 1) != 0) {
            return -1;
        }

        uint32_t* child_pointers __attribute__((cleanup(fsReleasePointers))) = fsBufferAllocate();
        if (!child_pointers) return -1;
        if (fsReadPointers(child, child_pointers) != 0) {
            return -1;
        }
        if (fsPointerBlockEmpty(child_pointers)) {
            if (miFsFreeBlock(child) != 0) {
                return -1;
            }
            pointers[indexes[0]] = FS_NULL_BLOCK;
        }
    }

    return fsWritePointers(block, pointers);
}

int miFsReadInode(uint32_t inode_no, FsInode* inode) {
    uint32_t block;
    uint32_t offset;
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return -1;

    if (inode == 0 || miFsEnsureMounted() != 0 ||
        fsInodeLocation(inode_no, &block, &offset) != 0 ||
        miFsReadBlock(block, buffer) != 0) {
        return -1;
    }

    memcpy(inode, buffer + offset, sizeof(*inode));
    return 0;
}

int miFsWriteInode(uint32_t inode_no, const FsInode* inode) {
    uint32_t block;
    uint32_t offset;
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return -1;

    if (inode == 0 || miFsEnsureMounted() != 0 ||
        fsInodeLocation(inode_no, &block, &offset) != 0 ||
        miFsReadBlock(block, buffer) != 0) {
        return -1;
    }

    memcpy(buffer + offset, inode, sizeof(*inode));
    return miFsWriteBlock(block, buffer);
}

int miFsInodeGetBlock(FsInode* inode, uint32_t logical_block,
                      int allocate, uint32_t* physical_block) {
    uint32_t indexes[3] = {0};
    uint32_t depth;
    uint32_t* root;

    if (inode == 0 || physical_block == 0 ||
        fsPointerIndexes(logical_block, indexes, &depth) != 0) {
        return -1;
    }

    if (depth == 0) {
        if (inode->direct[indexes[0]] == FS_NULL_BLOCK && allocate) {
            inode->direct[indexes[0]] = miFsAllocBlock();
            if (inode->direct[indexes[0]] == FS_NULL_BLOCK) {
                return -1;
            }
            inode->block_count++;
        }
        *physical_block = inode->direct[indexes[0]];
        return 0;
    }

    root = depth == 1 ? &inode->indirect1 : (depth == 2 ? &inode->indirect2 : &inode->indirect3);
    if (*root == FS_NULL_BLOCK && allocate) {
        *root = miFsAllocBlock();
        if (*root == FS_NULL_BLOCK) {
            return -1;
        }
    }
    if (*root == FS_NULL_BLOCK) {
        *physical_block = FS_NULL_BLOCK;
        return 0;
    }

    uint32_t current = *root;
    uint32_t* pointers __attribute__((cleanup(fsReleasePointers))) = fsBufferAllocate();
    if (!pointers) return -1;
    for (uint32_t level = 0; level < depth; level++) {

        if (fsReadPointers(current, pointers) != 0) {
            return -1;
        }

        if (pointers[indexes[level]] == FS_NULL_BLOCK && allocate) {
            pointers[indexes[level]] = miFsAllocBlock();
            if (pointers[indexes[level]] == FS_NULL_BLOCK) {
                return -1;
            }
            if (level + 1 == depth) {
                inode->block_count++;
            }
            if (fsWritePointers(current, pointers) != 0) {
                return -1;
            }
        }

        current = pointers[indexes[level]];
        if (current == FS_NULL_BLOCK) {
            *physical_block = FS_NULL_BLOCK;
            return 0;
        }
    }

    *physical_block = current;
    return 0;
}

int miFsInodeTrim(FsInode* inode, uint32_t new_size) {
    uint32_t old_blocks;
    uint32_t new_blocks;

    if (inode == 0 || new_size > inode->size) {
        return -1;
    }

    old_blocks = (inode->size + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE;
    new_blocks = (new_size + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE;
    for (uint32_t block = old_blocks; block > new_blocks; block--) {
        uint32_t logical = block - 1;
        uint32_t indexes[3] = {0};
        uint32_t depth;

        if (fsPointerIndexes(logical, indexes, &depth) != 0) {
            return -1;
        }

        if (depth == 0) {
            if (inode->direct[indexes[0]] != FS_NULL_BLOCK &&
                miFsFreeBlock(inode->direct[indexes[0]]) != 0) {
                return -1;
            }
            inode->direct[indexes[0]] = FS_NULL_BLOCK;
        } else {
            uint32_t root = depth == 1 ? inode->indirect1 : (depth == 2 ? inode->indirect2 : inode->indirect3);
            if (root != FS_NULL_BLOCK && fsClearPointer(root, depth, indexes) != 0) {
                return -1;
            }
        }
        if (inode->block_count > 0) {
            inode->block_count--;
        }
    }

    if (inode->indirect1 != FS_NULL_BLOCK) {
        uint32_t* pointers __attribute__((cleanup(fsReleasePointers))) = fsBufferAllocate();
        if (!pointers) return -1;
        if (fsReadPointers(inode->indirect1, pointers) != 0) return -1;
        if (fsPointerBlockEmpty(pointers)) { if (miFsFreeBlock(inode->indirect1) != 0) return -1; inode->indirect1 = FS_NULL_BLOCK; }
    }
    if (inode->indirect2 != FS_NULL_BLOCK) {
        uint32_t* pointers __attribute__((cleanup(fsReleasePointers))) = fsBufferAllocate();
        if (!pointers) return -1;
        if (fsReadPointers(inode->indirect2, pointers) != 0) return -1;
        if (fsPointerBlockEmpty(pointers)) { if (miFsFreeBlock(inode->indirect2) != 0) return -1; inode->indirect2 = FS_NULL_BLOCK; }
    }
    if (inode->indirect3 != FS_NULL_BLOCK) {
        uint32_t* pointers __attribute__((cleanup(fsReleasePointers))) = fsBufferAllocate();
        if (!pointers) return -1;
        if (fsReadPointers(inode->indirect3, pointers) != 0) return -1;
        if (fsPointerBlockEmpty(pointers)) { if (miFsFreeBlock(inode->indirect3) != 0) return -1; inode->indirect3 = FS_NULL_BLOCK; }
    }

    inode->size = new_size;
    return 0;
}

int miFsInodeFreeBlocks(FsInode* inode) {
    return miFsInodeTrim(inode, 0);
}
