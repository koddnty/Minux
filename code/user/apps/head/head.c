#include "lines.h"
#include "user/lib/fcntl.h"
#include "user/lib/stdlib.h"

static int headFile(int fd, unsigned int lines, char* buffer) {
    while (lines) {
        int n = read(fd, buffer, 512);
        if (n < 0) return 1;
        if (!n) break;
        int end = 0;
        while (end < n && lines) {
            if (buffer[end++] == '\n') lines--;
        }
        if (writeBytes(buffer, end)) return 1;
    }
    return 0;
}

int main(int argc, char* argv[]) {
    unsigned int lines;
    int first = lineArguments(argc, argv, &lines);
    if (first < 0) { puts("usage: head [-n count] [file...]\n"); return 1; }
    char* buffer = malloc(512);
    if (!buffer) return 1;
    int status = 0;
    if (first == argc) status = headFile(0, lines, buffer);
    for (int i = first; i < argc; i++) {
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) { printf("head: cannot open %s\n", argv[i]); status = 1; continue; }
        if (headFile(fd, lines, buffer)) status = 1;
        close(fd);
    }
    free(buffer);
    return status;
}
