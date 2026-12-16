#pragma once

#include <stdint.h>

#include "kernel/base.h"

/* 初始化就绪队列和独立的 idle 任务。 */
void miCoreSchedulerInitialize(void);

/* 把一个新建进程加入就绪队列。 */
int miCoreSchedulerAddReady(pid_t pid);

/**
 * @brief 启动调度器并切换到第一个就绪进程。
 * @return 成功不返回到调用进程，失败返回 -1。
 */
int miCoreSchedulerStart(void);

/* 处理一次时钟节拍并进行轮转调度。 */
void miCoreSchedulerOnTimer(void);

/* 返回系统启动以来的时钟节拍数。 */
uint32_t miCoreSchedulerGetTicks(void);
