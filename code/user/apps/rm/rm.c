#include "user/lib/unistd.h"
#include "user/lib/stdio.h"

int main(int argc, char* argv[]) {
    int directories = argc > 1 && argv[1][0] == '-' &&
                      argv[1][1] == 'd' && !argv[1][2];
    int first = directories ? 2 : 1;
    if (argc <= first) {
        puts("usage: rm [-d] path...\n");
        return 1;
    }
    int status = 0;
    for (int i = first; i < argc; i++) {
        if (unlink(argv[i]) == 0) continue;
        if (directories && rmdir(argv[i]) == 0) continue;
        printf("rm: cannot remove %s\n", argv[i]);
        status = 1;
    }
    return status;
}
