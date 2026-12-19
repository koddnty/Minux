#include "kmemory_internal.h"
#include "kernel/proc/kfork.h"

void* miCoreSbrk(int increment) {
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    ProcessControlBlock* process = miCoreCurrentProcess();
    void* result = (void*)-1;
    if (process) {
        addr_type old = process->pmpa.end_of_user_heap;
        int64_t end = (int64_t)old + increment;
        if (end >= process->pmpa.begin_of_user_heap && end <= END_OF_USER_HEAP) {
            if (end < old) {
                addr_type first = ((addr_type)end + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
                for (addr_type va = first; va < old; va += PAGE_SIZE) {
                    phys_addr_type pa = miCorePageGetPhysical(process->phys_page_directory, va);
                    if (pa) {
                        miCorePageMapErase(process->phys_page_directory, va);
                        miCoreMemoryFreePage(pa);
                    }
                }
            }
            process->pmpa.end_of_user_heap = (addr_type)end;
            result = (void*)old;
        }
    }
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
    return result;
}
