#include "abi/dirent.h"
#include "path.h"
#include "minFs/fsDirectory.h"
#include <string.h>

int kernel_readdir(const char* path, unsigned int index, MiDirEntry* result) {
    uint32_t inode;
    FsDirEntry entry;
    char resolved[MI_PATH_SIZE];
    if (!result || miCoreResolvePath(path, resolved) != 0 ||
        miFsLookupPath(resolved, &inode) != 0) return -1;
    int status = miFsReadDirEntry(inode, index, &entry);
    if (status != 1) return status;
    result->type = entry.type == FS_INODE_DIR ? MI_DIRENT_DIR : MI_DIRENT_FILE;
    memset(result->name, 0, sizeof(result->name));
    memcpy(result->name, entry.name, FS_NAME_MAX - 1);
    return 1;
}
