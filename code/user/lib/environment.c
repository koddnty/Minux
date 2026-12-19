#include "stdlib.h"
#include "abi/environment.h"

static int environmentSyscall(int number, unsigned int a, unsigned int b,
                              unsigned int c) {
    int result;
    asm volatile("int $0x80" : "=a"(result)
        : "a"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
    return result;
}

char* getenv(const char* name) {
    static char value[MI_ENV_VALUE_SIZE];
    return environmentSyscall(19, (unsigned int)name, (unsigned int)value,
                              sizeof(value)) == 0 ? value : 0;
}

int setenv(const char* name, const char* value, int overwrite) {
    return environmentSyscall(20, (unsigned int)name, (unsigned int)value,
                              overwrite);
}
