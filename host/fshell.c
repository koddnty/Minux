#include "fsSys.h"
#include "minFs/fsTree.h"
#include "copyFs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAT_BUF_SIZE (64u * 1024u)
#define MAX_PATH_PARTS 32u

static char gCwd[256] = "/";

static void absolutePath(const char* path, char* output, size_t capacity) {
    char source[512];
    char parts[MAX_PATH_PARTS][FS_NAME_MAX];
    uint32_t count = 0;
    char* token;

    if (path == 0 || path[0] == '\0') path = ".";
    if (path[0] == '/') snprintf(source, sizeof(source), "%s", path);
    else snprintf(source, sizeof(source), "%s/%s", gCwd, path);

    token = strtok(source, "/");
    while (token != 0 && count < MAX_PATH_PARTS) {
        if (strcmp(token, ".") == 0) {
        } else if (strcmp(token, "..") == 0) {
            if (count > 0) count--;
        } else if (strlen(token) < FS_NAME_MAX) {
            strcpy(parts[count++], token);
        }
        token = strtok(0, "/");
    }

    output[0] = '\0';
    if (count == 0) {
        snprintf(output, capacity, "/");
        return;
    }
    for (uint32_t i = 0; i < count; i++) {
        size_t used = strlen(output);
        snprintf(output + used, capacity - used, "/%s", parts[i]);
    }
}

static int splitParent(const char* path, char* parent, char* name) {
    const char* slash = strrchr(path, '/');

    if (slash == 0 || slash[1] == '\0' || strlen(slash + 1) >= FS_NAME_MAX) return -1;
    strcpy(name, slash + 1);
    if (slash == path) strcpy(parent, "/");
    else {
        size_t length = (size_t)(slash - path);
        memcpy(parent, path, length);
        parent[length] = '\0';
    }
    return 0;
}

static void cmdLs(const char* path) {
    char absolute[256];
    FsDirEntry entries[FS_MAX_DIR_ENTRIES];
    uint32_t count = 0;

    absolutePath(path, absolute, sizeof(absolute));
    if (miCoreReadDirectory(absolute, entries, FS_MAX_DIR_ENTRIES, &count) != 0) {
        printf("ls: 没有这个目录: %s\n", absolute);
        return;
    }
    if (count == 0) printf("(空目录)\n");
    for (uint32_t i = 0; i < count; i++) {
        printf("  %c %-16s inode=%u\n",
               entries[i].type == FS_INODE_DIR ? 'd' : 'f',
               entries[i].name, entries[i].inode_no);
    }
}

static void cmdCd(const char* path) {
    char absolute[256];
    FsDirEntry entries[1];
    uint32_t count;

    absolutePath(path, absolute, sizeof(absolute));
    if (miCoreReadDirectory(absolute, entries, 1, &count) != 0) {
        printf("cd: 没有这个目录: %s\n", absolute);
        return;
    }
    strcpy(gCwd, absolute);
}

static void cmdMkdir(const char* path) {
    char absolute[256];
    char parent[256];
    char name[FS_NAME_MAX];

    if (path == 0) {
        printf("mkdir: 创建失败\n");
        return;
    }
    absolutePath(path, absolute, sizeof(absolute));
    if (splitParent(absolute, parent, name) != 0 || miCoreMakeDir(parent, name) != 0) {
        printf("mkdir: 创建失败\n");
        return;
    }
    printf("已创建 %s\n", absolute);
}

static void cmdPut(const char* local, const char* path) {
    char absolute[256];
    char parent[256];
    char name[FS_NAME_MAX];

    if (local == 0 || path == 0) {
        printf("put: 写入失败\n");
        return;
    }
    absolutePath(path, absolute, sizeof(absolute));
    if (splitParent(absolute, parent, name) != 0 || miCopyFile(local, parent, name) != 0) {
        printf("put: 写入失败\n");
        return;
    }
    printf("已写入 %s\n", absolute);
}

static void cmdCat(const char* path) {
    char absolute[256];
    char* buffer = malloc(CAT_BUF_SIZE);
    int count;

    if (buffer == 0) {
        printf("cat: 内存不够\n");
        return;
    }
    absolutePath(path, absolute, sizeof(absolute));
    count = miCoreReadFile(absolute, buffer, 0, CAT_BUF_SIZE);
    if (count < 0) printf("cat: 读取失败\n");
    else {
        fwrite(buffer, 1, (size_t)count, stdout);
        if (count == 0 || buffer[count - 1] != '\n') putchar('\n');
    }
    free(buffer);
}

static void cmdRm(const char* path) {
    char absolute[256];

    absolutePath(path, absolute, sizeof(absolute));
    if (miCoreDelete(absolute) != 0) printf("rm: 删除失败（目录必须为空）\n");
    else printf("已删除 %s\n", absolute);
}

static void printTree(const char* path, const char* indent, uint32_t depth) {
    char child[256];
    char next_indent[256];
    FsDirEntry entries[FS_MAX_DIR_ENTRIES];
    uint32_t count = 0;

    if (depth > MAX_PATH_PARTS || miCoreReadDirectory(path, entries, FS_MAX_DIR_ENTRIES, &count) != 0) return;
    for (uint32_t i = 0; i < count; i++) {
        printf("%s%c %s", indent, entries[i].type == FS_INODE_DIR ? 'd' : 'f', entries[i].name);
        if (entries[i].type == FS_INODE_DIR) {
            snprintf(child, sizeof(child), "%s/%s", strcmp(path, "/") == 0 ? "" : path, entries[i].name);
            printf("/\n");
            snprintf(next_indent, sizeof(next_indent), "%s  ", indent);
            printTree(child[0] == '\0' ? "/" : child, next_indent, depth + 1);
        } else {
            printf("\n");
        }
    }
}

static void cmdFree(void) {
    const FsSuperBlock* super = miFsGetSuperBlock();
    if (super == 0) printf("文件系统未挂载\n");
    else printf("空闲块: %u，空闲 inode: %u\n", super->free_blocks, super->free_inodes);
}

static void cmdHelp(void) {
    printf("命令：\n"
           "  ls [路径]                列目录\n"
           "  cd <路径>                切换当前目录\n"
           "  pwd                      显示当前目录\n"
           "  tree                     打印目录树\n"
           "  mkdir <路径>             创建目录\n"
           "  put <本地文件> <路径>     写入文件\n"
           "  cat <路径>               读取文件\n"
           "  rm <路径>                删除文件或空目录\n"
           "  free                     显示空闲资源\n"
           "  help / exit\n");
}

int main(int argc, char** argv) {
    char line[512];

    if (argc < 2 || miDiskOpen(argv[1]) != 0) {
        printf("用法: %s <镜像>\n", argv[0]);
        return 1;
    }
    if (miCoreMountFileSystem() != 0) {
        printf("文件系统挂载失败\n");
        miDiskClose();
        return 1;
    }
    printf("minFs shell —— 输入 help 查看命令\n");
    while (1) {
        char* save;
        char* command;
        char* arg1;
        char* arg2;

        printf("minux:%s> ", gCwd);
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == 0) break;
        line[strcspn(line, "\r\n")] = '\0';
        save = 0;
        command = strtok_r(line, " \t", &save);
        arg1 = strtok_r(0, " \t", &save);
        arg2 = strtok_r(0, " \t", &save);
        if (command == 0) continue;
        if (strcmp(command, "exit") == 0 || strcmp(command, "quit") == 0) break;
        if (strcmp(command, "help") == 0) cmdHelp();
        else if (strcmp(command, "ls") == 0) cmdLs(arg1);
        else if (strcmp(command, "cd") == 0) cmdCd(arg1);
        else if (strcmp(command, "pwd") == 0) printf("%s\n", gCwd);
        else if (strcmp(command, "mkdir") == 0) cmdMkdir(arg1);
        else if (strcmp(command, "put") == 0) cmdPut(arg1, arg2);
        else if (strcmp(command, "cat") == 0) cmdCat(arg1);
        else if (strcmp(command, "rm") == 0) cmdRm(arg1);
        else if (strcmp(command, "tree") == 0) printTree("/", "", 0);
        else if (strcmp(command, "free") == 0) cmdFree();
        else printf("未知命令: %s\n", command);
    }
    miDiskClose();
    return 0;
}
