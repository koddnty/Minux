#include "stdio.h"

int read(int fd, void* buffer, unsigned int size) {
    int result;
    asm volatile("int $0x80"
        : "=a"(result)
        : "a"(5), "b"(fd), "c"(buffer), "d"(size)
        : "memory");
    return result;
}

int write(int fd, const void* buffer, unsigned int size) {
    int result;

    asm volatile(
            "int $0x80"
        : "=a"(result)
        : "a"(1), "b"(fd), "c"(buffer), "d"(size)
        : "memory"
    );

    return result;
}

int puts(const char* str) {
    unsigned int size = 0;

    if (str == 0) {
        return -1;
    }

    while (str[size] != '\0') {
        size++;
    }

    return write(1, str, size);
}
