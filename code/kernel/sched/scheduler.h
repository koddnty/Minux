#pragma once

#include <stdint.h>

#include "kernel/base.h"

/* 一个等待队列对应一种等待条件。 */
typedef struct SchedulerWaitQueue {
    pid_t head;
    pid_t tail;
} SchedulerWaitQueue;

#ifdef __cplusplus
extern "C" {
#endif

/* 初始化就绪队列和独立的 idle 任务。 */
void miCoreSchedulerInitialize(void);

/* 把一个新建进程加入就绪队列。 */
int miCoreSchedulerAddReady(pid_t pid);

/* 初始化等待队列。 */
void miCoreWaitQueueInitialize(SchedulerWaitQueue* queue);

/**
 * @brief 阻塞当前进程并切换任务。
 * @param queue 等待队列。
 * @return 被唤醒后返回 0，无法阻塞时返回 -1。
 */
int miCoreSchedulerBlock(SchedulerWaitQueue* queue);

/* 唤醒队首等待进程。 */
void miCoreSchedulerWakeOne(SchedulerWaitQueue* queue);

/* 唤醒队列中的全部等待进程。 */
void miCoreSchedulerWakeAll(SchedulerWaitQueue* queue);

/* 从调度队列移除已停止的进程。 */
int miCoreSchedulerForget(pid_t pid);

/**
 * @brief 启动调度器并切换到第一个就绪进程。
 * @return 成功不返回到调用进程，失败返回 -1。
 */
int miCoreSchedulerStart(void);

/* 处理一次时钟节拍并进行轮转调度。 */
void miCoreSchedulerOnTimer(void);

/* 结束当前进程，成功后不再返回。 */
void miCoreSchedulerExit(int status);

/* 等待指定子进程，返回退出码，失败返回 -1。 */
int miCoreWaitPid(pid_t pid);
/* 向进程组发送 SIGINT。 */
void miCoreSignalGroup(pid_t pgid);
/* 设置当前进程或子进程的进程组。 */
int miCoreSetPgid(pid_t pid, pid_t pgid);
/* 获取进程组编号。 */
pid_t miCoreGetPgid(pid_t pid);
/* 设置终端前台进程组。 */
int miCoreSetForegroundGroup(pid_t pgid);
/* 获取终端前台进程组。 */
pid_t miCoreGetForegroundGroup(void);
/* 设置当前进程的 SIGINT 忽略状态。 */
int miCoreSetSigintIgnore(int ignore);
/* 返回用户态前检查退出请求。 */
void miCoreCheckExitRequest(void);

/* 返回系统启动以来的时钟节拍数。 */
uint32_t miCoreSchedulerGetTicks(void);

#ifdef __cplusplus
}
#endif
