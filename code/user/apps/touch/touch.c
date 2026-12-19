#include "user/lib/fcntl.h"
#include "user/lib/unistd.h"
#include "user/lib/stdio.h"

int main(int argc, char* argv[]) {
    if (argc < 2) { puts("usage: touch path...\n"); return 1; }
    int status = 0;
    for (int i = 1; i < argc; i++) {
        int fd = open(argv[i], O_WRONLY | O_CREAT);
        if (fd < 0) {
            printf("touch: cannot open %s\n", argv[i]);
            status = 1;
        } else close(fd);
    }
    return status;
}
