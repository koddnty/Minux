//
// Created by koddnty on 2026/11/1.
//

#include "threads.h"

// 用户侧 fork 包装: 系统调用号 2, 返回值放在 EAX
pid_t fork(void) {
    pid_t ret;

    asm volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(2)
        : "memory"
    );

    return ret;
}

// 执行 path 指向的程序, 系统调用号 3
pid_t exec(const char* path, const char* const argv[]) {
    pid_t ret;

    asm volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(3), "b"(path), "c"(argv)
        : "memory"
    );

    return ret;
}

// 获取当前进程 pid, 系统调用号 4
pid_t get_pid(void) {
    pid_t ret;

    asm volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(4)
        : "memory"
    );

    return ret;
}


int waitpid(pid_t pid) {
    int result;
    asm volatile("int $0x80" : "=a"(result)
        : "a"(13), "b"(pid) : "memory", "cc");
    return result;
}

static int groupSyscall(int number, int a, int b) {
    int result;
    asm volatile("int $0x80" : "=a"(result)
        : "a"(number), "b"(a), "c"(b) : "memory", "cc");
    return result;
}

int setpgid(pid_t pid, pid_t pgid) {
    return groupSyscall(14, pid, pgid);
}

pid_t getpgid(pid_t pid) {
    return groupSyscall(15, pid, 0);
}

int tcsetpgrp(int fd, pid_t pgid) {
    return fd == 0 ? groupSyscall(16, pgid, 0) : -1;
}

pid_t tcgetpgrp(int fd) {
    return fd == 0 ? groupSyscall(17, 0, 0) : -1;
}

int sigintignore(int ignore) {
    return groupSyscall(18, ignore, 0);
}
