#include "fsDirectory.h"
#include "fsBuffer.h"

#include <string.h>

static int fsNextPart(const char** cursor, char part[FS_NAME_MAX]) {
    const char* begin = *cursor;
    uint32_t length = 0;

    while (*begin == '/') begin++;
    if (*begin == '\0') {
        *cursor = begin;
        return 0;
    }

    while (begin[length] != '\0' && begin[length] != '/') {
        if (length + 1 >= FS_NAME_MAX) return -1;
        length++;
    }
    memcpy(part, begin, length);
    part[length] = '\0';
    *cursor = begin + length;
    return 1;
}

static int fsReadEntry(uint32_t dir_inode, uint32_t index, FsDirEntry* entry) {
    FsInode inode;
    uint32_t block;
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return -1;

    if (miFsReadInode(dir_inode, &inode) != 0 || inode.type != FS_INODE_DIR ||
        index >= inode.size / FS_DIR_ENTRY_SIZE ||
        miFsInodeGetBlock(&inode, index / FS_MAX_DIR_ENTRIES, 0, &block) != 0 ||
        block == FS_NULL_BLOCK || miFsReadBlock(block, buffer) != 0) {
        return -1;
    }

    memcpy(entry, buffer + (index % FS_MAX_DIR_ENTRIES) * FS_DIR_ENTRY_SIZE, sizeof(*entry));
    return 0;
}

static int fsWriteEntry(uint32_t dir_inode, uint32_t index, const FsDirEntry* entry) {
    FsInode inode;
    uint32_t block;
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return -1;

    if (miFsReadInode(dir_inode, &inode) != 0 || inode.type != FS_INODE_DIR ||
        index >= inode.size / FS_DIR_ENTRY_SIZE ||
        miFsInodeGetBlock(&inode, index / FS_MAX_DIR_ENTRIES, 0, &block) != 0 ||
        block == FS_NULL_BLOCK || miFsReadBlock(block, buffer) != 0) {
        return -1;
    }

    memcpy(buffer + (index % FS_MAX_DIR_ENTRIES) * FS_DIR_ENTRY_SIZE, entry, sizeof(*entry));
    return miFsWriteBlock(block, buffer);
}

int miFsLookupChild(uint32_t dir_inode, const char* name,
                    uint32_t* inode_no, uint32_t* index) {
    FsInode inode;
    uint32_t count;

    if (name == 0 || inode_no == 0 || miFsReadInode(dir_inode, &inode) != 0 ||
        inode.magic != FS_INODE_MAGIC || inode.type != FS_INODE_DIR) {
        return -1;
    }

    count = inode.size / FS_DIR_ENTRY_SIZE;
    for (uint32_t i = 0; i < count; i++) {
        FsDirEntry entry;
        if (fsReadEntry(dir_inode, i, &entry) != 0) return -1;
        if (entry.name_len == strlen(name) && strcmp(entry.name, name) == 0) {
            *inode_no = entry.inode_no;
            if (index != 0) *index = i;
            return 0;
        }
    }
    return -1;
}

int miFsLookupPath(const char* path, uint32_t* inode_no) {
    const FsSuperBlock* super;
    const char* cursor;
    uint32_t current;

    if (path == 0 || inode_no == 0 || path[0] != '/' || miFsEnsureMounted() != 0) return -1;
    super = miFsGetSuperBlock();
    current = super->root_inode;
    cursor = path;

    while (1) {
        char part[FS_NAME_MAX];
        int result = fsNextPart(&cursor, part);
        if (result < 0) return -1;
        if (result == 0) break;
        if (miFsLookupChild(current, part, &current, 0) != 0) return -1;
        while (*cursor == '/') cursor++;
    }

    *inode_no = current;
    return 0;
}

int miFsResolveParent(const char* path, uint32_t* parent_inode, char name[FS_NAME_MAX]) {
    const char* cursor;
    char part[FS_NAME_MAX];
    uint32_t current;
    int result;

    if (path == 0 || parent_inode == 0 || name == 0 || path[0] != '/' ||
        miFsEnsureMounted() != 0) return -1;
    cursor = path;
    current = miFsGetSuperBlock()->root_inode;
    result = fsNextPart(&cursor, part);
    if (result <= 0) return -1;

    while (1) {
        const char* next = cursor;
        char candidate[FS_NAME_MAX];
        int next_result = fsNextPart(&next, candidate);
        if (next_result < 0) return -1;
        if (next_result == 0) {
            memcpy(name, part, FS_NAME_MAX);
            *parent_inode = current;
            return 0;
        }
        if (miFsLookupChild(current, part, &current, 0) != 0) return -1;
        FsInode inode;
        if (miFsReadInode(current, &inode) != 0 || inode.type != FS_INODE_DIR) return -1;
        memcpy(part, candidate, FS_NAME_MAX);
        cursor = next;
    }
}

int miFsAddDirEntry(uint32_t dir_inode, const char* name,
                    uint32_t inode_no, uint8_t type) {
    FsInode inode;
    FsDirEntry entry;
    uint32_t block;
    uint8_t* buffer __attribute__((cleanup(fsReleaseBytes))) = fsBufferAllocate();
    if (!buffer) return -1;
    size_t length;

    if (name == 0 || name[0] == '\0' || strcmp(name, ".") == 0 || strcmp(name, "..") == 0) return -1;
    length = strlen(name);
    if (length >= FS_NAME_MAX || miFsLookupChild(dir_inode, name, &block, 0) == 0 ||
        miFsReadInode(dir_inode, &inode) != 0 || inode.type != FS_INODE_DIR) return -1;

    if (miFsInodeGetBlock(&inode, inode.size / FS_BLOCK_SIZE, 1, &block) != 0 ||
        block == FS_NULL_BLOCK || miFsReadBlock(block, buffer) != 0) return -1;

    memset(&entry, 0, sizeof(entry));
    entry.inode_no = inode_no;
    entry.type = type;
    entry.name_len = (uint8_t)length;
    memcpy(entry.name, name, length + 1);
    memcpy(buffer + (inode.size % FS_BLOCK_SIZE), &entry, sizeof(entry));
    if (miFsWriteBlock(block, buffer) != 0) return -1;

    inode.size += FS_DIR_ENTRY_SIZE;
    return miFsWriteInode(dir_inode, &inode);
}

int miFsRemoveDirEntry(uint32_t dir_inode, const char* name) {
    FsInode inode;
    FsDirEntry entry;
    uint32_t index;
    uint32_t child_inode;
    uint32_t count;

    if (miFsReadInode(dir_inode, &inode) != 0 ||
        miFsLookupChild(dir_inode, name, &child_inode, &index) != 0) return -1;

    count = inode.size / FS_DIR_ENTRY_SIZE;
    for (uint32_t i = index; i + 1 < count; i++) {
        if (fsReadEntry(dir_inode, i + 1, &entry) != 0 || fsWriteEntry(dir_inode, i, &entry) != 0) return -1;
    }
    memset(&entry, 0, sizeof(entry));
    if (count > 0 && fsWriteEntry(dir_inode, count - 1, &entry) != 0) return -1;
    if (miFsInodeTrim(&inode, inode.size - FS_DIR_ENTRY_SIZE) != 0) return -1;
    return miFsWriteInode(dir_inode, &inode);
}

int miFsReadDirectory(uint32_t dir_inode, FsDirEntry* entries,
                      uint32_t capacity, uint32_t* count) {
    FsInode inode;
    uint32_t actual;

    if (entries == 0 || count == 0 || miFsReadInode(dir_inode, &inode) != 0 ||
        inode.type != FS_INODE_DIR) return -1;

    actual = inode.size / FS_DIR_ENTRY_SIZE;
    *count = actual < capacity ? actual : capacity;
    for (uint32_t i = 0; i < *count; i++) {
        if (fsReadEntry(dir_inode, i, &entries[i]) != 0) return -1;
    }
    return 0;
}

int miFsReadDirEntry(uint32_t dir_inode, uint32_t index, FsDirEntry* entry) {
    FsInode inode;
    if (!entry || miFsReadInode(dir_inode, &inode) != 0 ||
        inode.magic != FS_INODE_MAGIC || inode.type != FS_INODE_DIR) return -1;
    if (index >= inode.size / FS_DIR_ENTRY_SIZE) return 0;
    return fsReadEntry(dir_inode, index, entry) == 0 ? 1 : -1;
}

int miFsRename(const char* source, const char* destination) {
    uint32_t from_parent, to_parent, inode_no, index, existing;
    char from[FS_NAME_MAX], to[FS_NAME_MAX];
    FsInode inode;
    FsDirEntry entry;
    if (miFsResolveParent(source, &from_parent, from) != 0 ||
        miFsResolveParent(destination, &to_parent, to) != 0 ||
        !strcmp(from, ".") || !strcmp(from, "..") ||
        !strcmp(to, ".") || !strcmp(to, "..") ||
        miFsLookupChild(from_parent, from, &inode_no, &index) != 0 ||
        miFsReadInode(inode_no, &inode) != 0) return -1;
    if (from_parent == to_parent && !strcmp(from, to)) return 0;
    if (miFsLookupChild(to_parent, to, &existing, 0) == 0) return -1;
    if (inode.type == FS_INODE_DIR) {
        uint32_t ancestor = to_parent;
        for (;;) {
            FsInode parent;
            if (ancestor == inode_no || miFsReadInode(ancestor, &parent) != 0 ||
                parent.type != FS_INODE_DIR) return -1;
            if (ancestor == 0) break;
            if (parent.parent_inode == ancestor) return -1;
            ancestor = parent.parent_inode;
        }
    }
    if (from_parent == to_parent) {
        if (fsReadEntry(from_parent, index, &entry) != 0) return -1;
        memset(entry.name, 0, sizeof(entry.name));
        memcpy(entry.name, to, strlen(to) + 1);
        entry.name_len = strlen(to);
        if (fsWriteEntry(from_parent, index, &entry) != 0) return -1;
    } else {
        if (miFsAddDirEntry(to_parent, to, inode_no, inode.type) != 0) return -1;
        if (miFsRemoveDirEntry(from_parent, from) != 0) {
            miFsRemoveDirEntry(to_parent, to);
            return -1;
        }
    }
    memset(inode.name, 0, sizeof(inode.name));
    memcpy(inode.name, to, strlen(to) + 1);
    inode.parent_inode = to_parent;
    return miFsWriteInode(inode_no, &inode);
}
