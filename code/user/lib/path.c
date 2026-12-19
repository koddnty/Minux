#include "path.h"

int chdir(const char* path) {
    int result;
    asm volatile("int $0x80" : "=a"(result)
        : "a"(22), "b"((unsigned int)path) : "memory", "cc");
    return result;
}

int getcwd(char* buffer, unsigned int size) {
    int result;
    asm volatile("int $0x80" : "=a"(result)
        : "a"(23), "b"((unsigned int)buffer), "c"(size) : "memory", "cc");
    return result;
}

int dfstat(MiDiskStat* stat) {
    int result;
    asm volatile("int $0x80" : "=a"(result)
        : "a"(24), "b"((unsigned int)stat) : "memory", "cc");
    return result;
}
