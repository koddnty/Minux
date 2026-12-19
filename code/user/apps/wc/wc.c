#include "user/lib/fcntl.h"
#include "user/lib/unistd.h"
#include "user/lib/stdio.h"
#include "user/lib/stdlib.h"

static int countFile(int fd, const char* name, char* buffer) {
    unsigned int lines = 0, words = 0, bytes = 0;
    int in_word = 0, n;
    while ((n = read(fd, buffer, 512)) > 0) {
        bytes += n;
        for (int i = 0; i < n; i++) {
            char c = buffer[i];
            if (c == '\n') lines++;
            int space = c == ' ' || (c >= '\t' && c <= '\r');
            if (!space && !in_word) words++;
            in_word = !space;
        }
    }
    if (n < 0) return 1;
    printf("%u %u %u %s\n", lines, words, bytes, name);
    return 0;
}

int main(int argc, char* argv[]) {
    char* buffer = malloc(512);
    if (!buffer) return 1;
    int status = 0;
    if (argc == 1) status = countFile(0, "", buffer);
    for (int i = 1; i < argc; i++) {
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) { printf("wc: cannot open %s\n", argv[i]); status = 1; continue; }
        if (countFile(fd, argv[i], buffer)) status = 1;
        close(fd);
    }
    free(buffer);
    return status;
}
