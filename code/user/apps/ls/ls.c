#include "user/lib/dirent.h"
#include "user/lib/stdio.h"

int main(int argc, char* argv[]) {
    if (argc > 2) {
        puts("usage: ls [absolute-path]\n");
        return 1;
    }
    const char* path = argc > 1 ? argv[1] : "/";
    MiDirEntry entry;
    unsigned int index = 0;
    int status;
    while ((status = readdir(path, index++, &entry)) == 1) {
        puts(entry.name);
        puts(entry.type == MI_DIRENT_DIR ? "/\n" : "\n");
    }
    if (status < 0) {
        puts("ls: cannot read directory\n");
        return 1;
    }
    return 0;
}
