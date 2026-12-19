#include "user/lib/unistd.h"
#include "user/lib/fcntl.h"
#include "user/lib/stdio.h"
#include "user/lib/stdlib.h"

static int copyInput(int fd, char* buffer) {
    for (;;) {
        int n = read(fd, buffer, 512);
        if (n < 0) return -1;
        if (!n) return 0;
        int sent = 0;
        while (sent < n) {
            int written = write(1, buffer + sent, n - sent);
            if (written <= 0) return -1;
            sent += written;
        }
    }
}

int main(int argc, char* argv[]) {
    char* buffer = malloc(512);
    if (!buffer) return 1;
    int status = 0;
    if (argc < 2) status = copyInput(0, buffer) != 0;
    for (int i = 1; i < argc; i++) {
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) {
            printf("cat: cannot open %s\n", argv[i]);
            status = 1;
            continue;
        }
        if (copyInput(fd, buffer) != 0) status = 1;
        close(fd);
    }
    free(buffer);
    return status;
}
