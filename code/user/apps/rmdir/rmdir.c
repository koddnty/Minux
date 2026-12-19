#include "user/lib/unistd.h"
#include "user/lib/stdio.h"

int main(int argc, char* argv[]) {
    if (argc < 2) { puts("usage: rmdir path...\n"); return 1; }
    int status = 0;
    for (int i = 1; i < argc; i++) {
        if (rmdir(argv[i]) != 0) {
            printf("rmdir: cannot remove %s\n", argv[i]);
            status = 1;
        }
    }
    return status;
}
