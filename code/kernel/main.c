/* 内核 C 主体。
 * kernel_entry.asm 已经把 CS/DS/SS 拉平、栈切好、.bss 清零，然后 call 到这里。
 */
#include "syscall/kprintf.h"
#include <stdbool.h>
#include <stdint.h>
#include "memory/kmemory.h"
#include "proc/kfork.h"
#include "minFs/fsTree.h"
#include "io/io.h"
#include "sched/scheduler.h"
#include "sched/timer.h"


int kernel_main(void) {
    if (miIoInitialize() != 0) {
        while (1);
    }

    kVagprintf("success: init gdt\n");
    kVagprintf("success: init tss\n");
    miCoreMemoryInit();     // 初始化物理内存位图
    kVagprintf("success: init physical memory\n");

    // 初始化页表专区, 并把 0-1GB 的二级页表全部建好(900MB-1GB 窗口 + 0-900MB 内核页表)
    if (miCorePageArenaInit() != 0) {
        kVagprintf("failed: init page table arena\n");
        while (1);
    }
    kVagprintf("success: init page table arena\n");

    if (miCoreMountFileSystem() != 0) {
        kVagprintf("failed: mount file system\n");
        while (1);
    }
    kVagprintf("success: mount file system\n");

    miCoreSchedulerInitialize();

    // 创建第一个进程并交给调度器。
    pid_t pid = miCoreCreateProcess();
    if (pid < 0) {
        kVagprintf("failed: create process\n");
        while (1);
    }
    kVagprintf("start process: %d\n", pid);

    if (miCoreSchedulerAddReady(pid) != 0) {
        kVagprintf("failed: add process to ready queue\n");
        while (1);
    }

    // 先配置 PIT/PIC，再启动调度器；启动后不会返回到这里。
    miCoreTimerInitialize();
    kVagprintf("success: init scheduler and timer\n");
    if (miCoreSchedulerStart() != 0) {
        kVagprintf("failed: start scheduler\n");
        while (1);
    }

    for (;;) {
        asm volatile("cli; hlt");
    }
}
