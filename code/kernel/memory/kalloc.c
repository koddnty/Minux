#include "kalloc.h"
#include "kmemory_internal.h"

#define KALLOC_MAX 256

typedef struct {
    addr_type addr;
    size_t size;
} KAllocEntry;

// 按虚拟地址排序的已分配段。
static KAllocEntry allocs[KALLOC_MAX];
static size_t alloc_count;

static uint32_t miCoreKernelHeapLock(void) {
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    return flags;
}

static void miCoreKernelHeapUnlock(uint32_t flags) {
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

static void miCoreReleaseKernelPages(addr_type base, size_t size) {
    uint32_t directory = miCoreGetCR3();
    for (size_t offset = 0; offset < size; offset += PAGE_SIZE) {
        addr_type va = base + offset;
        phys_addr_type pa = miCorePageGetPhysical(directory, va);
        if (!pa) continue;
        miCorePageMapErase(directory, va);
        miCoreMemoryFreePage(pa);
    }
}

void* miCoreKernelAllocPage(size_t size) {
    if (!size || size > END_OF_CORE_HEAP - BEGIN_OF_CORE_HEAP) return 0;
    size = (size + PAGE_SIZE - 1) & ~(size_t)(PAGE_SIZE - 1);
    uint32_t flags = miCoreKernelHeapLock();
    if (alloc_count == KALLOC_MAX) {
        miCoreKernelHeapUnlock(flags);
        return 0;
    }

    // 从堆起点查找足够大的连续虚拟空闲段。
    addr_type base = BEGIN_OF_CORE_HEAP;
    size_t index = 0;
    while (index < alloc_count) {
        if (size <= allocs[index].addr - base) break;
        base = allocs[index].addr + allocs[index].size;
        index++;
    }
    if (size > END_OF_CORE_HEAP - base) {
        miCoreKernelHeapUnlock(flags);
        return 0;
    }

    // 逐页建立映射，失败时归还本次已申请的页。
    uint32_t directory = miCoreGetCR3();
    size_t mapped = 0;
    while (mapped < size) {
        addr_type va = base + mapped;
        uint32_t pa = miCoreMemoryAllocPage();
        if (!pa) break;
        miCorePageMap(directory, va, pa, PAGE_PRESENT | PAGE_WRITE);
        if (miCorePageGetPhysical(directory, va) != pa) {
            miCoreMemoryFreePage(pa);
            break;
        }
        memset((void*)va, 0, PAGE_SIZE);
        mapped += PAGE_SIZE;
    }
    if (mapped != size) {
        miCoreReleaseKernelPages(base, mapped);
        miCoreKernelHeapUnlock(flags);
        return 0;
    }

    for (size_t i = alloc_count; i > index; i--) allocs[i] = allocs[i - 1];
    allocs[index].addr = base;
    allocs[index].size = size;
    alloc_count++;
    miCoreKernelHeapUnlock(flags);
    return (void*)base;
}

void miCoreKernelFreePage(void* ptr) {
    if (!ptr) return;
    addr_type addr = (addr_type)ptr;
    uint32_t flags = miCoreKernelHeapLock();
    for (size_t i = 0; i < alloc_count; i++) {
        if (allocs[i].addr != addr) continue;
        // 解除映射并归还物理页后移除虚拟段记录。
        miCoreReleaseKernelPages(addr, allocs[i].size);
        for (size_t j = i + 1; j < alloc_count; j++) allocs[j - 1] = allocs[j];
        alloc_count--;
        break;
    }
    miCoreKernelHeapUnlock(flags);
}
