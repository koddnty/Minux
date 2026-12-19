#pragma once

#include "user/lib/stdio.h"

static int lineArguments(int argc, char** argv, unsigned int* count) {
    *count = 10;
    if (argc <= 1 || argv[1][0] != '-' || argv[1][1] != 'n' || argv[1][2]) return 1;
    if (argc < 3 || !argv[2][0]) return -1;
    unsigned int value = 0;
    for (const char* p = argv[2]; *p; p++) {
        if (*p < '0' || *p > '9' || value > 100000) return -1;
        value = value * 10 + *p - '0';
    }
    *count = value;
    return 3;
}

static int writeBytes(const char* data, unsigned int size) {
    while (size) {
        int n = write(1, data, size);
        if (n <= 0) return -1;
        data += n;
        size -= n;
    }
    return 0;
}
