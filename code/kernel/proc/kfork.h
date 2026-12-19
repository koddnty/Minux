#pragma once
#include "kernel/syscall/kprintf.h"
#include "minFs/fsTree.h"
#include "kernel/memory/kmemory.h"
#include "kernel/base.h"
#include "kernel/proc/environment.h"
#include "abi/path.h"
#define USER_VIDEO_VADDR 0xB8000

#define MAX_PROCESS_COUNT 128


// 内核内存段默认值(都在 0-1GB 内核区内, 使用时再建立映射)
#define CORE_STACK_SIZE     0x4000           // 每进程内核栈 16KB, 从内核堆分配

// 用户内存段默认设置(都在 1-3GB 用户区内)
#define USER_CODE_VADDR     0x40000000       // 1GB, 用户代码段
#define BEGIN_OF_USER_STACK 0x80000000       // 2GB, 用户栈底
#define END_OF_USER_STACK   0x80008000       // 2GB + 64KB, 用户栈顶
#define BEGIN_OF_USER_HEAP  0xB0000000       // 2.75GB, 用户堆起始
#define END_OF_USER_HEAP    0xC0000000       // 3GB, 用户堆最大结束

// 栈从高地址往低地址长, 初始只映射栈顶一页
#define USER_STACK_TOP      END_OF_USER_STACK
#define USER_STACK_VADDR    (USER_STACK_TOP - MI_CORE_PAGE_SIZE)



extern void enter_user_mode(uint32_t eip, uint32_t esp);
extern void miCoreSetTSSEsp0(uint32_t esp0);

// 进程相关 --------------------------------------------------
typedef struct ProcessMemoryPartition {
    addr_type begin_of_core_stack;      // 进程内核栈顶
    addr_type end_of_core_stack;        // 进程内核栈底
    addr_type begin_of_user_stack;      // 用户栈底
    addr_type end_of_user_stack;        // 用户栈顶
    addr_type begin_of_user_heap;       // 用户堆起始
    addr_type end_of_user_heap;         // 用户堆当前结束地址
} ProcessMemoryPartition;

typedef struct ProcessControlBlock {
    pid_t pid;          // 进程pid
    pid_t parent_pid;    // 父进程 PID，-1 表示无父进程
    pid_t pgid;          // 进程组编号
    int execed;          // 是否已成功执行新程序
    int ignore_sigint;   // 是否忽略 SIGINT
    int exit_status;     // 退出码
    int exit_requested;  // 前台中断退出请求
    ProcessMemoryPartition pmpa;      // 进程内存分区
    phys_addr_type phys_page_directory;           // 顶级页表指针（物理地址）
    addr_type page_directory;           // 顶级页表指针（虚拟地址）
    addr_type kernel_esp;               // 切走时保存的内核栈 ESP, 0 表示还没有上下文
    char cwd[MI_PATH_SIZE];          // 当前工作目录
    ProcessEnvironment* environment;  // 进程环境变量
    void* file_table;                   // 进程文件描述符表，由 C++ I/O 层管理
} ProcessControlBlock;

#ifdef __cplusplus
extern "C" {
#endif


extern void mi_core_switch_process_to(
    uint32_t* current_context_esp,          // 当前esp
    uint32_t next_context_esp,              // 下一个上下文esp
    uint32_t next_page_directory            // 下一个页表
);

// 进程创建, 返回进程pid(与索引对应)，不切换
pid_t miCoreCreateProcess();
// 切换进程到 pid进程，不存在则返回-1
int miCoreSwitchProcess(pid_t pid);
/* 释放已切离进程的运行资源，保留退出记录。 */
int miCoreReleaseProcessResources(pid_t pid);
// 清理进程数据（页表等）
int miCoreCleanProcess(pid_t pid);

// fork: 复制当前进程地址空间, 返回子进程 pid(父) / 0(子, 由子进程上下文恢复)
pid_t miCoreFork(uint32_t* parent_frame);

// 系统调用返回路径, 供子进程初始上下文 ret 进去
extern void syscall_return(void);

// 当前进程 PCB, 没有当前进程返回 0
ProcessControlBlock* miCoreCurrentProcess(void);

// 当前进程 pid, 没有当前进程返回 -1
pid_t miCoreGetPid(void);

// 返回指定 pid 的进程控制块，不存在时返回 0。
ProcessControlBlock* miCoreGetProcess(pid_t pid);

/**
 * @brief 从调度器切换到普通进程或 idle 任务。
 * @param next_pid 目标进程 pid，负数表示 idle 任务。
 * @param idle_context_esp idle 任务保存上下文的地址。
 * @param next_context 目标任务的内核栈上下文地址。
 * @param next_page_directory 目标任务页目录物理地址。
 * @param next_kernel_stack 目标任务的内核栈顶。
 * @return 成功返回 0，参数无效时返回 -1。
 */
int miCoreSwitchSchedulerTask(
    pid_t next_pid,
    uint32_t* idle_context_esp,
    uint32_t next_context,
    uint32_t next_page_directory,
    uint32_t next_kernel_stack
);

// 加载并直接执行 path 指向的程序; 成功不返回, 失败返回 -1
pid_t miCoreExec(const char* path, const char* const argv[]);

// 非法缺页: 打印 segfault, 标记当前进程退出并停机
void miCoreHandleSegfault(uint32_t addr);




// 程序加载（编译时把入口放在0位置，加载到USER_CODE_VADDR（用户态开始)位置
void miCoreProgramLoader(const char* path);



// 进程创建

// 程序退出
void exit(int status);

#ifdef __cplusplus
}
#endif
