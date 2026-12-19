#include "user/lib/unistd.h"
#include "user/lib/dirent.h"
#include "user/lib/stdio.h"
#include "user/lib/stdlib.h"
#include "abi/path.h"

int main(int argc, char* argv[]) {
    if (argc != 3) { puts("usage: mv source destination\n"); return 1; }
    MiDirEntry entry;
    int directory = readdir(argv[2], 0, &entry) >= 0;
    const char* destination = argv[2];
    char* joined = 0;
    if (directory) {
        const char* base = argv[1];
        for (const char* p = base; *p; p++) if (*p == '/') base = p + 1;
        unsigned int a = 0, b = 0;
        while (destination[a]) a++;
        while (base[b]) b++;
        if (!b || a + b + 2 > MI_PATH_SIZE) { puts("mv: invalid path\n"); return 1; }
        joined = malloc(a + b + 2);
        if (!joined) return 1;
        for (unsigned int i = 0; i < a; i++) joined[i] = destination[i];
        joined[a++] = '/';
        for (unsigned int i = 0; i <= b; i++) joined[a + i] = base[i];
        destination = joined;
    }
    int status = rename(argv[1], destination) != 0;
    if (status) puts("mv: cannot move source to destination\n");
    free(joined);
    return status;
}
