#include "user/lib/fcntl.h"
#include "user/lib/unistd.h"
#include "user/lib/stdio.h"
#include "user/lib/stdlib.h"

static int sameText(const char* a, const char* b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

int main(int argc, char* argv[]) {
    if (argc != 3) { puts("usage: cp source destination\n"); return 1; }
    if (sameText(argv[1], argv[2])) { puts("cp: same file\n"); return 1; }
    int in = open(argv[1], O_RDONLY);
    if (in < 0) { printf("cp: cannot open %s\n", argv[1]); return 1; }
    // 独占创建目标，避免路径别名导致源文件被清空。
    int out = open(argv[2], O_WRONLY | O_CREAT | O_EXCL);
    char* buffer = malloc(512);
    int status = out < 0 || !buffer;
    while (!status) {
        int n = read(in, buffer, 512);
        if (n < 0) { status = 1; break; }
        if (!n) break;
        for (int sent = 0; sent < n;) {
            int count = write(out, buffer + sent, n - sent);
            if (count <= 0) { status = 1; break; }
            sent += count;
        }
    }
    free(buffer);
    close(in);
    if (out >= 0) close(out);
    if (status) puts("cp: copy failed\n");
    return status;
}
