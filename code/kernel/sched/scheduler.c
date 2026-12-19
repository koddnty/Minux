#include "scheduler.h"

#include "kernel/memory/kmemory.h"
#include "kernel/proc/kfork.h"

#define SCHEDULER_IDLE_PID (-1)

extern pid_t miCoreTtySetForeground(pid_t pid);
extern pid_t miCoreTtyGetForeground(void);

typedef enum SchedulerTaskState {
    TASK_UNUSED = 0,
    TASK_READY,
    TASK_RUNNING,
    TASK_BLOCKED,
    TASK_ZOMBIE
} SchedulerTaskState;

static pid_t ready_queue[MAX_PROCESS_COUNT];                // 就绪任务队列
static SchedulerTaskState task_states[MAX_PROCESS_COUNT];
static pid_t wait_next[MAX_PROCESS_COUNT];                          // 等待链表
static SchedulerWaitQueue* wait_owner[MAX_PROCESS_COUNT];           // 记录阻塞线程所属阻塞队列
static SchedulerWaitQueue child_waiters[MAX_PROCESS_COUNT];
static uint32_t ready_head;
static uint32_t ready_tail;
static uint32_t ready_count;
static uint32_t scheduler_ticks;
static int scheduler_started;

static uint32_t miCoreSchedulerLock(void) {
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    return flags;
}

static void miCoreSchedulerUnlock(uint32_t flags) {
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

/* idle 任务不进入就绪队列，只在队列为空时作为调度兜底。 */
static uint32_t idle_stack[CORE_STACK_SIZE / sizeof(uint32_t)]
    __attribute__((aligned(16)));
static uint32_t idle_context_esp;
static uint32_t idle_page_directory;

static void miCoreIdleTask(void) {
    for (;;) {
        asm volatile("sti; hlt");
    }
}

static int miCoreReadyQueuePush(pid_t pid) {
    if (pid < 0 || pid >= MAX_PROCESS_COUNT ||
        ready_count >= MAX_PROCESS_COUNT ||
        task_states[pid] == TASK_READY) {
        return -1;
    }

    ready_queue[ready_tail] = pid;
    ready_tail = (ready_tail + 1) % MAX_PROCESS_COUNT;
    ready_count++;
    task_states[pid] = TASK_READY;
    return 0;
}

static pid_t miCoreReadyQueuePop(void) {
    pid_t pid;

    if (ready_count == 0) {
        return -1;
    }

    pid = ready_queue[ready_head];
    ready_head = (ready_head + 1) % MAX_PROCESS_COUNT;
    ready_count--;
    return pid;
}

static void miCoreInitializeIdleContext(void) {
    uint32_t* frame = idle_stack + (CORE_STACK_SIZE / sizeof(uint32_t)) - 10;

    for (uint32_t i = 0; i < 8; i++) {
        frame[i] = 0;
    }

    frame[8] = 0x202;
    frame[9] = (uint32_t)miCoreIdleTask;
    idle_context_esp = (uint32_t)frame;
}

static int miCoreSwitchToNextTask(pid_t next_pid) {
    ProcessControlBlock* next;
    uint32_t next_context;
    uint32_t next_page_directory;
    uint32_t next_kernel_stack;

    if (next_pid == SCHEDULER_IDLE_PID) {
        next_context = idle_context_esp;
        next_page_directory = idle_page_directory;
        next_kernel_stack = (uint32_t)(idle_stack +
            CORE_STACK_SIZE / sizeof(uint32_t));
    } else {
        next = miCoreGetProcess(next_pid);
        if (next == 0) {
            return -1;
        }

        next_context = next->kernel_esp;
        next_page_directory = next->phys_page_directory;
        next_kernel_stack = next->pmpa.begin_of_core_stack;
    }

    return miCoreSwitchSchedulerTask(
        next_pid,
        &idle_context_esp,
        next_context,
        next_page_directory,
        next_kernel_stack
    );
}

void miCoreSchedulerInitialize(void) {
    for (pid_t pid = 0; pid < MAX_PROCESS_COUNT; pid++) {
        task_states[pid] = TASK_UNUSED;
        wait_next[pid] = -1;
        wait_owner[pid] = 0;
        miCoreWaitQueueInitialize(&child_waiters[pid]);
    }

    ready_head = 0;
    ready_tail = 0;
    ready_count = 0;
    scheduler_ticks = 0;
    scheduler_started = 0;
    idle_page_directory = miCoreGetCR3();
    miCoreInitializeIdleContext();
}

void miCoreWaitQueueInitialize(SchedulerWaitQueue* queue) {
    queue->head = -1;
    queue->tail = -1;
}

int miCoreSchedulerBlock(SchedulerWaitQueue* queue) {
    uint32_t flags = miCoreSchedulerLock();
    pid_t current = miCoreGetPid();
    if (!queue || !scheduler_started || current < 0 ||
        task_states[current] != TASK_RUNNING ||
        miCoreCurrentProcess()->exit_requested) {
        miCoreSchedulerUnlock(flags);
        return -1;
    }

    // 将当前进程挂到等待队列尾部。
    wait_next[current] = -1;
    wait_owner[current] = queue;
    if (queue->tail >= 0) wait_next[queue->tail] = current;
    else queue->head = current;
    queue->tail = current;
    task_states[current] = TASK_BLOCKED;

    // 当前进程恢复运行时，从这里继续返回。
    pid_t next = miCoreReadyQueuePop();
    if (next >= 0) task_states[next] = TASK_RUNNING;
    else next = SCHEDULER_IDLE_PID;
    miCoreSwitchToNextTask(next);
    miCoreSchedulerUnlock(flags);
    return 0;
}

static int miCoreWakeWaiter(SchedulerWaitQueue* queue) {
    while (queue->head >= 0) {
        pid_t pid = queue->head;
        queue->head = wait_next[pid];
        if (queue->head < 0) queue->tail = -1;
        wait_next[pid] = -1;
        wait_owner[pid] = 0;
        if (task_states[pid] == TASK_BLOCKED) {
            miCoreReadyQueuePush(pid);
            return 1;
        }
    }
    queue->tail = -1;
    return 0;
}

void miCoreSchedulerWakeOne(SchedulerWaitQueue* queue) {
    if (!queue) return;
    uint32_t flags = miCoreSchedulerLock();
    miCoreWakeWaiter(queue);
    miCoreSchedulerUnlock(flags);
}

void miCoreSchedulerWakeAll(SchedulerWaitQueue* queue) {
    if (!queue) return;
    uint32_t flags = miCoreSchedulerLock();
    while (miCoreWakeWaiter(queue)) {}
    miCoreSchedulerUnlock(flags);
}

int miCoreSchedulerForget(pid_t pid) {
    if (pid < 0 || pid >= MAX_PROCESS_COUNT) return -1;
    uint32_t flags = miCoreSchedulerLock();
    if (task_states[pid] == TASK_RUNNING) {
        miCoreSchedulerUnlock(flags);
        return -1;
    }
    if (task_states[pid] == TASK_READY) {
        uint32_t count = ready_count;
        for (uint32_t i = 0; i < count; i++) {
            pid_t item = miCoreReadyQueuePop();
            if (item != pid) {
                ready_queue[ready_tail] = item;
                ready_tail = (ready_tail + 1) % MAX_PROCESS_COUNT;
                ready_count++;
            }
        }
    }
    if (task_states[pid] == TASK_BLOCKED && wait_owner[pid]) {
        SchedulerWaitQueue* queue = wait_owner[pid];
        pid_t prev = -1;
        pid_t item = queue->head;
        while (item >= 0 && item != pid) {
            prev = item;
            item = wait_next[item];
        }
        if (item == pid) {
            if (prev < 0) queue->head = wait_next[pid];
            else wait_next[prev] = wait_next[pid];
            if (queue->tail == pid) queue->tail = prev;
        }
    }
    wait_next[pid] = -1;
    wait_owner[pid] = 0;
    task_states[pid] = TASK_UNUSED;
    miCoreSchedulerUnlock(flags);
    return 0;
}

int miCoreSchedulerAddReady(pid_t pid) {
    if (pid < 0 || pid >= MAX_PROCESS_COUNT ||
        miCoreGetProcess(pid) == 0) {
        return -1;
    }

    if (task_states[pid] == TASK_RUNNING || task_states[pid] == TASK_READY) {
        return 0;
    }

    return miCoreReadyQueuePush(pid);
}

int miCoreSchedulerStart(void) {
    pid_t next_pid = miCoreReadyQueuePop();

    if (next_pid < 0) {
        return -1;
    }

    task_states[next_pid] = TASK_RUNNING;
    miCoreTtySetForeground(miCoreGetProcess(next_pid)->pgid);
    scheduler_started = 1;
    return miCoreSwitchProcess(next_pid);
}

void miCoreSchedulerExit(int status) {
    uint32_t flags = miCoreSchedulerLock();
    pid_t current = miCoreGetPid();

    if (!scheduler_started || current < 0 || task_states[current] != TASK_RUNNING) {
        miCoreSchedulerUnlock(flags);
        return;
    }

    ProcessControlBlock* process = miCoreCurrentProcess();
    process->exit_status = status;
    // 父进程退出后，子进程由内核回收。
    for (pid_t pid = 0; pid < MAX_PROCESS_COUNT; pid++) {
        ProcessControlBlock* child = miCoreGetProcess(pid);
        if (child && child->parent_pid == current) child->parent_pid = -1;
    }
    miCoreSchedulerWakeAll(&child_waiters[current]);

    // 切换后由时钟中断释放运行资源。
    task_states[current] = TASK_ZOMBIE;
    pid_t next = miCoreReadyQueuePop();
    if (next < 0) next = SCHEDULER_IDLE_PID;
    else task_states[next] = TASK_RUNNING;
    miCoreSwitchToNextTask(next);
    for (;;) asm volatile("cli; hlt");
}

int miCoreWaitPid(pid_t pid) {
    uint32_t flags = miCoreSchedulerLock();
    ProcessControlBlock* current = miCoreCurrentProcess();
    ProcessControlBlock* child = miCoreGetProcess(pid);
    if (!current || !child || child->parent_pid != current->pid) {
        miCoreSchedulerUnlock(flags);
        return -1;
    }

    // 退出状态检查和加入等待队列使用同一临界区。
    while (task_states[pid] != TASK_ZOMBIE) {
        if (miCoreSchedulerBlock(&child_waiters[pid]) != 0) {
            miCoreSchedulerUnlock(flags);
            return -1;
        }
    }
    int status = child->exit_status;
    if (miCoreCleanProcess(pid) != 0) status = -1;
    miCoreSchedulerUnlock(flags);
    return status;
}

static int miCoreGroupExists(pid_t pgid) {
    if (pgid < 0) return 0;
    for (pid_t pid = 0; pid < MAX_PROCESS_COUNT; pid++) {
        ProcessControlBlock* process = miCoreGetProcess(pid);
        if (process && process->pgid == pgid && task_states[pid] != TASK_ZOMBIE)
            return 1;
    }
    return 0;
}

int miCoreSetPgid(pid_t pid, pid_t pgid) {
    uint32_t flags = miCoreSchedulerLock();
    ProcessControlBlock* current = miCoreCurrentProcess();
    if (!current) { miCoreSchedulerUnlock(flags); return -1; }
    if (pid == 0) pid = current->pid;
    ProcessControlBlock* target = miCoreGetProcess(pid);
    if (pgid == 0) pgid = pid;
    int result = -1;
    if (target && task_states[pid] != TASK_ZOMBIE &&
        (pid == current->pid || (target->parent_pid == current->pid && !target->execed)) &&
        (pgid == pid || miCoreGroupExists(pgid))) {
        target->pgid = pgid;
        result = 0;
    }
    miCoreSchedulerUnlock(flags);
    return result;
}

pid_t miCoreGetPgid(pid_t pid) {
    if (pid == 0) pid = miCoreGetPid();
    ProcessControlBlock* process = miCoreGetProcess(pid);
    return process ? process->pgid : -1;
}

int miCoreSetForegroundGroup(pid_t pgid) {
    uint32_t flags = miCoreSchedulerLock();
    int result = -1;
    if (miCoreGroupExists(pgid)) {
        miCoreTtySetForeground(pgid);
        result = 0;
    }
    miCoreSchedulerUnlock(flags);
    return result;
}

pid_t miCoreGetForegroundGroup(void) {
    return miCoreTtyGetForeground();
}

int miCoreSetSigintIgnore(int ignore) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    if (!process || (ignore != 0 && ignore != 1)) return -1;
    int previous = process->ignore_sigint;
    process->ignore_sigint = ignore;
    return previous;
}

void miCoreSignalGroup(pid_t pgid) {
    if (pgid < 0) return;
    uint32_t flags = miCoreSchedulerLock();
    for (pid_t pid = 0; pid < MAX_PROCESS_COUNT; pid++) {
        ProcessControlBlock* process = miCoreGetProcess(pid);
        if (!process || process->pgid != pgid || process->ignore_sigint ||
            task_states[pid] == TASK_ZOMBIE || task_states[pid] == TASK_UNUSED) continue;
        process->exit_requested = 1;
        // 唤醒阻塞进程，让它在返回用户态前退出。
        if (task_states[pid] == TASK_BLOCKED) {
            miCoreSchedulerForget(pid);
            miCoreReadyQueuePush(pid);
        }
    }
    miCoreSchedulerUnlock(flags);
}

void miCoreCheckExitRequest(void) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    if (process && process->exit_requested) miCoreSchedulerExit(130);
}

void miCoreSchedulerOnTimer(void) {
    pid_t current_pid;
    pid_t next_pid;

    scheduler_ticks++;
    if (!scheduler_started) {
        return;
    }

    // 已切离退出进程的栈和页目录后才释放资源。
    for (pid_t pid = 0; pid < MAX_PROCESS_COUNT; pid++) {
        if (task_states[pid] != TASK_ZOMBIE || pid == miCoreGetPid()) continue;
        ProcessControlBlock* process = miCoreGetProcess(pid);
        if (!process || miCoreReleaseProcessResources(pid) != 0) continue;
        if (process->parent_pid < 0 || !miCoreGetProcess(process->parent_pid))
            miCoreCleanProcess(pid);
    }

    current_pid = miCoreGetPid();
    if (current_pid >= 0 && task_states[current_pid] == TASK_RUNNING) {
        miCoreReadyQueuePush(current_pid);
    }

    next_pid = miCoreReadyQueuePop();
    if (next_pid < 0) {
        next_pid = SCHEDULER_IDLE_PID;
    } else {
        task_states[next_pid] = TASK_RUNNING;
    }

    if (current_pid >= 0 && next_pid == current_pid) {
        task_states[current_pid] = TASK_RUNNING;
        return;
    }

    miCoreSwitchToNextTask(next_pid);
}

uint32_t miCoreSchedulerGetTicks(void) {
    return scheduler_ticks;
}
