#include "path.h"
#include "kfork.h"
#include <string.h>

static int appendParts(const char* path, char* result, unsigned int* length) {
    while (*path) {
        while (*path == '/') path++;
        const char* start = path;
        while (*path && *path != '/') path++;
        unsigned int n = path - start;
        if (!n || (n == 1 && start[0] == '.')) continue;
        if (n == 2 && start[0] == '.' && start[1] == '.') {
            while (*length > 1 && result[*length - 1] != '/') --*length;
            if (*length > 1) --*length;
            result[*length] = 0;
            continue;
        }
        unsigned int separator = *length > 1;
        if (n >= FS_NAME_MAX || *length + separator + n >= MI_PATH_SIZE) return -1;
        if (separator) result[(*length)++] = '/';
        memcpy(result + *length, start, n);
        *length += n;
        result[*length] = 0;
    }
    return 0;
}

int miCoreResolvePath(const char* path, char result[MI_PATH_SIZE]) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    if (!process || !path || !*path || !result) return -1;
    unsigned int length = 0;
    if (*path != '/' && process->cwd[0]) {
        strcpy(result, process->cwd);
        length = strlen(result);
    } else {
        result[0] = '/';
        result[1] = 0;
        length = 1;
    }
    return appendParts(path, result, &length);
}

int kernel_chdir(const char* path) {
    char resolved[MI_PATH_SIZE];
    uint32_t inode_no;
    FsInode inode;
    if (miCoreResolvePath(path, resolved) != 0 ||
        miFsLookupPath(resolved, &inode_no) != 0 ||
        miFsReadInode(inode_no, &inode) != 0 || inode.type != FS_INODE_DIR) return -1;
    strcpy(miCoreCurrentProcess()->cwd, resolved);
    return 0;
}

int kernel_getcwd(char* buffer, unsigned int size) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    if (!process || !buffer || strlen(process->cwd) >= size) return -1;
    strcpy(buffer, process->cwd);
    return 0;
}

int kernel_df(MiDiskStat* stat) {
    const FsSuperBlock* super = miFsGetSuperBlock();
    if (!stat || !super) return -1;
    stat->block_size = super->block_size;
    stat->total_blocks = super->total_blocks;
    stat->free_blocks = super->free_blocks;
    stat->total_inodes = super->inode_count;
    stat->free_inodes = super->free_inodes;
    return 0;
}
