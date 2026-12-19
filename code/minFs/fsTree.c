#include "fsTree.h"
#include "fsBuffer.h"

#include <string.h>

static int fsCheckInode(uint32_t inode_no, FsInode* inode) {
    return miFsReadInode(inode_no, inode) == 0 && inode->magic == FS_INODE_MAGIC;
}

static void fsInitInode(FsInode* inode, uint16_t type,
                        const char* name, uint32_t parent_inode) {
    memset(inode, 0, sizeof(*inode));
    inode->magic = FS_INODE_MAGIC;
    inode->type = type;
    inode->link_count = 1;
    inode->parent_inode = parent_inode;
    for (uint32_t i = 0; i + 1 < sizeof(inode->name) && name[i] != '\0'; i++) {
        inode->name[i] = name[i];
    }
}

int miCoreMountFileSystem(void) {
    return miFsMount();
}

int miCoreFormatFileSystem(uint32_t total_blocks) {
    FsInode root;

    if (miFsFormat(total_blocks) != 0) return -1;
    fsInitInode(&root, FS_INODE_DIR, "/", 0);
    return miFsWriteInode(0, &root);
}

int miCoreReadFile(const char* path, void* buffer,
                   uint32_t offset, uint32_t buffer_size) {
    uint32_t inode_no;
    if (miFsLookupPath(path, &inode_no) != 0) return -1;
    return miFsReadFileAt(inode_no, buffer, offset, buffer_size);
}

int miFsReadFileAt(uint32_t inode_no, void* buffer, uint32_t offset, uint32_t buffer_size) {
    FsInode inode;
    uint32_t remaining;
    uint32_t copied = 0;

    if ((buffer == 0 && buffer_size) ||
        !fsCheckInode(inode_no, &inode) || inode.type != FS_INODE_FILE) return -1;
    if (offset >= inode.size || buffer_size == 0) return 0;

    remaining = inode.size - offset;
    if (remaining > buffer_size) remaining = buffer_size;
    uint8_t* data __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!data) return -1;
    while (copied < remaining) {
        uint32_t logical = (offset + copied) / FS_BLOCK_SIZE;
        uint32_t inside = (offset + copied) % FS_BLOCK_SIZE;
        uint32_t block;
        uint32_t chunk = FS_BLOCK_SIZE - inside;

        if (chunk > remaining - copied) chunk = remaining - copied;
        if (miFsInodeGetBlock(&inode, logical, 0, &block) != 0 ||
            block == FS_NULL_BLOCK || miFsReadBlock(block, data) != 0) return -1;
        memcpy((uint8_t*)buffer + copied, data + inside, chunk);
        copied += chunk;
    }
    return (int)copied;
}

int miFsCreateFile(const char* path, uint32_t* inode_no) {
    uint32_t parent;
    char name[FS_NAME_MAX];
    FsInode inode, dir;
    if (!inode_no || miFsResolveParent(path, &parent, name) != 0 ||
        !fsCheckInode(parent, &dir) || dir.type != FS_INODE_DIR ||
        miFsLookupChild(parent, name, inode_no, 0) == 0) return -1;
    uint32_t number = miFsAllocInode();
    if (number == FS_INVALID_INODE) return -1;
    fsInitInode(&inode, FS_INODE_FILE, name, parent);
    if (miFsWriteInode(number, &inode) != 0 ||
        miFsAddDirEntry(parent, name, number, FS_INODE_FILE) != 0) {
        miFsFreeInode(number);
        return -1;
    }
    *inode_no = number;
    return 0;
}

int miFsTruncateFile(uint32_t inode_no) {
    FsInode inode;
    if (!fsCheckInode(inode_no, &inode) || inode.type != FS_INODE_FILE ||
        miFsInodeTrim(&inode, 0) != 0) return -1;
    return miFsWriteInode(inode_no, &inode);
}

int miFsWriteFileAt(uint32_t inode_no, const void* buffer, uint32_t offset, uint32_t size) {
    FsInode inode;
    uint32_t copied = 0;
    if ((size && !buffer) || offset > 0x7fffffffu || size > 0x7fffffffu - offset ||
        !fsCheckInode(inode_no, &inode) || inode.type != FS_INODE_FILE) return -1;
    if (!size) return 0;
    uint32_t pos = offset > inode.size ? inode.size : offset;
    uint8_t* data __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!data) return -1;
    while (copied < size) {
        uint32_t block, inside = pos % FS_BLOCK_SIZE;
        uint32_t chunk = FS_BLOCK_SIZE - inside;
        if (pos < offset) {
            if (chunk > offset - pos) chunk = offset - pos;
        } else if (chunk > size - copied) chunk = size - copied;
        if (miFsInodeGetBlock(&inode, pos / FS_BLOCK_SIZE, 1, &block) != 0 ||
            !block || miFsReadBlock(block, data) != 0) return copied ? (int)copied : -1;
        if (pos < offset) memset(data + inside, 0, chunk);
        else {
            memcpy(data + inside, (const uint8_t*)buffer + copied, chunk);
            copied += chunk;
        }
        if (miFsWriteBlock(block, data) != 0) return -1;
        pos += chunk;
        if (pos > inode.size) inode.size = pos;
        if (miFsWriteInode(inode_no, &inode) != 0) return -1;
    }
    return (int)copied;
}

int miCoreWriteFile(const char* parent_path, const char* name,
                    const void* buffer, uint32_t size) {
    uint32_t parent_no;
    uint32_t inode_no;
    FsInode parent;
    FsInode inode;
    int existing;

    if ((buffer == 0 && size != 0) || parent_path == 0 || name == 0 || name[0] == '\0' ||
        strlen(name) >= FS_NAME_MAX || miFsLookupPath(parent_path, &parent_no) != 0 ||
        !fsCheckInode(parent_no, &parent) || parent.type != FS_INODE_DIR) return -1;

    uint8_t* data __attribute__((cleanup(fsReleaseBytes))) = size ? fsBufferAllocate() : 0;
    if (size && !data) return -1;

    existing = miFsLookupChild(parent_no, name, &inode_no, 0) == 0;
    if (existing) {
        if (!fsCheckInode(inode_no, &inode) || inode.type != FS_INODE_FILE ||
            miFsInodeTrim(&inode, 0) != 0) return -1;
    } else {
        inode_no = miFsAllocInode();
        if (inode_no == FS_INVALID_INODE) return -1;
        fsInitInode(&inode, FS_INODE_FILE, name, parent_no);
    }

    for (uint32_t offset = 0; offset < size;) {
        uint32_t logical = offset / FS_BLOCK_SIZE;
        uint32_t inside = offset % FS_BLOCK_SIZE;
        uint32_t chunk = FS_BLOCK_SIZE - inside;
        uint32_t block;

        if (chunk > size - offset) chunk = size - offset;
        if (miFsInodeGetBlock(&inode, logical, 1, &block) != 0 ||
            block == FS_NULL_BLOCK || miFsReadBlock(block, data) != 0) return -1;
        memcpy(data + inside, (const uint8_t*)buffer + offset, chunk);
        if (miFsWriteBlock(block, data) != 0) return -1;
        offset += chunk;
    }
    inode.size = size;
    if (miFsWriteInode(inode_no, &inode) != 0) return -1;
    if (!existing && miFsAddDirEntry(parent_no, name, inode_no, FS_INODE_FILE) != 0) {
        miFsInodeFreeBlocks(&inode);
        miFsFreeInode(inode_no);
        return -1;
    }
    return 0;
}

int miCoreMakeDir(const char* parent_path, const char* name) {
    uint32_t parent_no;
    uint32_t inode_no;
    FsInode parent;
    FsInode inode;

    if (parent_path == 0 || name == 0 || name[0] == '\0' || strlen(name) >= FS_NAME_MAX ||
        miFsLookupPath(parent_path, &parent_no) != 0 ||
        !fsCheckInode(parent_no, &parent) || parent.type != FS_INODE_DIR ||
        miFsLookupChild(parent_no, name, &inode_no, 0) == 0) return -1;

    inode_no = miFsAllocInode();
    if (inode_no == FS_INVALID_INODE) return -1;
    fsInitInode(&inode, FS_INODE_DIR, name, parent_no);
    if (miFsWriteInode(inode_no, &inode) != 0 ||
        miFsAddDirEntry(parent_no, name, inode_no, FS_INODE_DIR) != 0) {
        miFsFreeInode(inode_no);
        return -1;
    }
    return 0;
}

int miCoreDelete(const char* path) {
    uint32_t parent_no;
    uint32_t inode_no;
    char name[FS_NAME_MAX];
    FsInode inode;

    if (miFsResolveParent(path, &parent_no, name) != 0 ||
        miFsLookupChild(parent_no, name, &inode_no, 0) != 0 ||
        !fsCheckInode(inode_no, &inode) ||
        (inode.type == FS_INODE_DIR && inode.size != 0)) return -1;
    if (miFsRemoveDirEntry(parent_no, name) != 0 ||
        miFsInodeFreeBlocks(&inode) != 0 || miFsFreeInode(inode_no) != 0) return -1;
    return 0;
}

int miCoreReadDirectory(const char* path, FsDirEntry* entries,
                        uint32_t capacity, uint32_t* count) {
    uint32_t inode_no;

    if (miFsLookupPath(path, &inode_no) != 0) return -1;
    return miFsReadDirectory(inode_no, entries, capacity, count);
}
