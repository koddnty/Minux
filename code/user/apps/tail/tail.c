#include "../head/lines.h"
#include "user/lib/fcntl.h"
#include "user/lib/stdlib.h"

static int tailFile(int fd, unsigned int lines) {
    if (!lines) return 0;
    unsigned int capacity = 512, size = 0;
    char* data = malloc(capacity);
    if (!data) return 1;
    int n;
    for (;;) {
        if (size == capacity) {
            if (capacity >= 0x40000000u) { free(data); return 1; }
            char* larger = malloc(capacity * 2);
            if (!larger) { free(data); return 1; }
            for (unsigned int i = 0; i < size; i++) larger[i] = data[i];
            free(data);
            data = larger;
            capacity *= 2;
        }
        n = read(fd, data + size, capacity - size);
        if (n <= 0) break;
        size += n;
    }
    if (n < 0) { free(data); return 1; }
    unsigned int start = size;
    if (start && data[start - 1] == '\n') start--;
    while (start) {
        if (data[--start] == '\n' && --lines == 0) { start++; break; }
    }
    int status = writeBytes(data + start, size - start) != 0;
    free(data);
    return status;
}

int main(int argc, char* argv[]) {
    unsigned int lines;
    int first = lineArguments(argc, argv, &lines);
    if (first < 0) { puts("usage: tail [-n count] [file...]\n"); return 1; }
    int status = 0;
    if (first == argc) status = tailFile(0, lines);
    for (int i = first; i < argc; i++) {
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) { printf("tail: cannot open %s\n", argv[i]); status = 1; continue; }
        if (tailFile(fd, lines)) status = 1;
        close(fd);
    }
    return status;
}
