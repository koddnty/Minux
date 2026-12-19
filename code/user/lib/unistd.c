#include "unistd.h"
#include "fcntl.h"

static int syscall3(int number, unsigned int a, unsigned int b, unsigned int c) {
    int result;
    asm volatile("int $0x80" : "=a"(result)
        : "a"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
    return result;
}

int read(int fd, void* buffer, unsigned int size) {
    return syscall3(5, fd, (unsigned int)buffer, size);
}

int write(int fd, const void* buffer, unsigned int size) {
    return syscall3(1, fd, (unsigned int)buffer, size);
}

int open(const char* path, int flags, ...) {
    return syscall3(6, (unsigned int)path, flags, 0);
}

int close(int fd) {
    return syscall3(7, fd, 0, 0);
}

int lseek(int fd, int offset, int whence) {
    return syscall3(8, fd, offset, whence);
}

void* sbrk(int increment) {
    return (void*)syscall3(9, increment, 0, 0);
}

int mkdir(const char* path) {
    return syscall3(10, (unsigned int)path, 0, 0);
}

int unlink(const char* path) {
    return syscall3(11, (unsigned int)path, 0, 0);
}

int rmdir(const char* path) {
    return syscall3(12, (unsigned int)path, 0, 0);
}

void exit(int status) {
    syscall3(0, status, 0, 0);
    for (;;) {}
}

int creat(const char* path) {
    return open(path, O_WRONLY | O_CREAT | O_TRUNC);
}

int rename(const char* source, const char* destination) {
    return syscall3(25, (unsigned int)source, (unsigned int)destination, 0);
}

int ttyclear(void) {
    return syscall3(26, 0, 0, 0);
}

int environkey(unsigned int index, char* name, unsigned int size) {
    return syscall3(27, index, (unsigned int)name, size);
}
