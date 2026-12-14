#include "fsSys.h"
#include "minFs/fsTree.h"
#include "copyFs.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define FSINSTALL_PATH_MAX 512u

static int joinPath(const char* left, const char* right,
                    char* output, size_t capacity) {
    int written;

    if (strcmp(left, "/") == 0) {
        written = snprintf(output, capacity, "/%s", right);
    } else {
        written = snprintf(output, capacity, "%s/%s", left, right);
    }
    return written >= 0 && (size_t)written < capacity ? 0 : -1;
}

static int splitParent(const char* path, char* parent, char* name) {
    const char* slash = strrchr(path, '/');
    size_t length;

    if (slash == 0 || slash[1] == '\0' || strlen(slash + 1) >= FS_NAME_MAX) return -1;
    strcpy(name, slash + 1);
    if (slash == path) {
        strcpy(parent, "/");
        return 0;
    }
    length = (size_t)(slash - path);
    if (length >= FSINSTALL_PATH_MAX) return -1;
    memcpy(parent, path, length);
    parent[length] = '\0';
    return 0;
}

static int ensureDirectory(const char* path) {
    uint32_t inode_no;
    FsInode inode;
    char parent[FSINSTALL_PATH_MAX];
    char name[FS_NAME_MAX];

    if (strcmp(path, "/") == 0) return 0;
    if (miFsLookupPath(path, &inode_no) == 0) {
        return miFsReadInode(inode_no, &inode) == 0 && inode.type == FS_INODE_DIR ? 0 : -1;
    }
    if (splitParent(path, parent, name) != 0 || miCoreMakeDir(parent, name) != 0) return -1;
    return 0;
}

static int installDirectory(const char* local_path, const char* disk_path) {
    DIR* directory = opendir(local_path);
    struct dirent* entry;

    if (directory == 0) return -1;
    while ((entry = readdir(directory)) != 0) {
        char local_child[FSINSTALL_PATH_MAX];
        char disk_child[FSINSTALL_PATH_MAX];
        struct stat info;

        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        if (joinPath(local_path, entry->d_name, local_child, sizeof(local_child)) != 0 ||
            joinPath(disk_path, entry->d_name, disk_child, sizeof(disk_child)) != 0 ||
            stat(local_child, &info) != 0) {
            printf("处理路径失败: %s/%s\n", local_path, entry->d_name);
            closedir(directory);
            return -1;
        }

        if (S_ISDIR(info.st_mode)) {
            if (ensureDirectory(disk_child) != 0 || installDirectory(local_child, disk_child) != 0) {
                printf("安装目录失败: %s -> %s\n", local_child, disk_child);
                closedir(directory);
                return -1;
            }
        } else if (S_ISREG(info.st_mode)) {
            char parent[FSINSTALL_PATH_MAX];
            char name[FS_NAME_MAX];
            if (splitParent(disk_child, parent, name) != 0 ||
                miCopyFile(local_child, parent, name) != 0) {
                printf("安装文件失败: %s -> %s\n", local_child, disk_child);
                closedir(directory);
                return -1;
            }
        } else {
            printf("跳过不支持的文件: %s\n", local_child);
        }
    }
    closedir(directory);
    return 0;
}

int main(int argc, char** argv) {
    struct stat info;

    if (argc != 3) {
        printf("用法: %s <磁盘镜像> <宿主机目录>\n", argv[0]);
        return 2;
    }
    if (stat(argv[2], &info) != 0 || !S_ISDIR(info.st_mode) ||
        miDiskOpen(argv[1]) != 0 || miCoreMountFileSystem() != 0 ||
        installDirectory(argv[2], "/") != 0) {
        printf("安装文件系统内容失败\n");
        miDiskClose();
        return 1;
    }
    printf("文件系统内容安装完成：%s\n", argv[2]);
    miDiskClose();
    return 0;
}
