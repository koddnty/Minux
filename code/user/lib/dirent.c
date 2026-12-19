#include "dirent.h"

int readdir(const char* path, unsigned int index, MiDirEntry* entry) {
    int result;
    asm volatile("int $0x80" : "=a"(result)
        : "a"(21), "b"((unsigned int)path), "c"(index), "d"((unsigned int)entry)
        : "memory", "cc");
    return result;
}
