//
// Created by koddnty on 2026/11/1.
// 进程管理函数
//
#pragma once

#include "kernel/base.h"

pid_t fork(void);

// 执行某个进程（暂时设置为加载后直接执行）
pid_t exec(const char* path, const char* const argv[]);

// 获取当前进程pid
pid_t get_pid();

/* 等待指定子进程，返回退出码，失败返回 -1。 */
int waitpid(pid_t pid);

/* 设置进程组，参数 0 表示目标进程或其 PID。 */
int setpgid(pid_t pid, pid_t pgid);
/* 获取进程组，PID 为 0 时查询当前进程。 */
pid_t getpgid(pid_t pid);
/* 设置标准输入终端的前台进程组。 */
int tcsetpgrp(int fd, pid_t pgid);
/* 获取标准输入终端的前台进程组。 */
pid_t tcgetpgrp(int fd);
/* 设置 SIGINT 忽略状态，返回原状态。 */
int sigintignore(int ignore);
