#include "scheduler.h"

#include "kernel/memory/kmemory.h"
#include "kernel/proc/kfork.h"

#define SCHEDULER_IDLE_PID (-1)

typedef enum SchedulerTaskState {
    TASK_UNUSED = 0,
    TASK_READY,
    TASK_RUNNING,
    TASK_BLOCKED
} SchedulerTaskState;

static pid_t ready_queue[MAX_PROCESS_COUNT];                // 就绪任务队列
static SchedulerTaskState task_states[MAX_PROCESS_COUNT];
static uint32_t ready_head;
static uint32_t ready_tail;
static uint32_t ready_count;
static uint32_t scheduler_ticks;
static int scheduler_started;

/* idle 任务不进入就绪队列，只在队列为空时作为调度兜底。 */
static uint32_t idle_stack[CORE_STACK_SIZE / sizeof(uint32_t)]
    __attribute__((aligned(16)));
static uint32_t idle_context_esp;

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
        next_page_directory = miCoreGetCR3();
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
    }

    ready_head = 0;
    ready_tail = 0;
    ready_count = 0;
    scheduler_ticks = 0;
    scheduler_started = 0;
    miCoreInitializeIdleContext();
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
    scheduler_started = 1;
    return miCoreSwitchProcess(next_pid);
}

void miCoreSchedulerOnTimer(void) {
    pid_t current_pid;
    pid_t next_pid;

    scheduler_ticks++;
    if (!scheduler_started) {
        return;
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
