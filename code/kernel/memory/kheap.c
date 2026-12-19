#include "kheap.h"
#include "kalloc.h"
#include "kmemory.h"

#define KHEAP_ALIGNMENT 16u

typedef struct __attribute__((aligned(KHEAP_ALIGNMENT))) HeapBlock {
    size_t size;                 // 数据区长度
    struct HeapBlock* next;      // 下一块
    struct HeapBlock* prev;      // 上一块
    size_t region_size;          // 页段首块记录原始页段长度，其余为 0
    uint32_t free;               // 非零表示空闲
} HeapBlock;

static HeapBlock* heap_head;
static HeapBlock* heap_tail;

static uint32_t miCoreHeapLock(void) {
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    return flags;
}

static void miCoreHeapUnlock(uint32_t flags) {
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

static void miCoreHeapSplit(HeapBlock* block, size_t size) {
    if (block->size - size < sizeof(HeapBlock) + KHEAP_ALIGNMENT) return;
    HeapBlock* rest = (HeapBlock*)((uint8_t*)(block + 1) + size);
    rest->size = block->size - size - sizeof(HeapBlock);
    rest->free = 1;
    rest->region_size = 0;
    rest->prev = block;
    rest->next = block->next;
    if (rest->next) rest->next->prev = rest;
    else heap_tail = rest;
    block->next = rest;
    block->size = size;
}

static HeapBlock* miCoreHeapExtend(size_t size) {
    size_t bytes = size + sizeof(HeapBlock);
    HeapBlock* block = (HeapBlock*)miCoreKernelAllocPage(bytes);
    if (!block) return 0;
    size_t pages = (bytes + PAGE_SIZE - 1) & ~(size_t)(PAGE_SIZE - 1);
    block->size = pages - sizeof(HeapBlock);
    block->region_size = pages;
    block->free = 1;
    block->next = 0;
    block->prev = heap_tail;
    if (heap_tail) heap_tail->next = block;
    else heap_head = block;
    heap_tail = block;
    return block;
}

static void miCoreHeapMergeNext(HeapBlock* block) {
    HeapBlock* next = block->next;
    if (!next || !next->free || next->region_size ||
        (uint8_t*)(block + 1) + block->size != (uint8_t*)next) return;
    block->size += sizeof(HeapBlock) + next->size;
    block->next = next->next;
    if (block->next) block->next->prev = block;
    else heap_tail = block;
}

void* kmalloc(size_t size) {
    // 限制长度并对齐数据区。
    if (!size || size > END_OF_CORE_HEAP - BEGIN_OF_CORE_HEAP - sizeof(HeapBlock))
        return 0;
    size = (size + KHEAP_ALIGNMENT - 1) & ~(size_t)(KHEAP_ALIGNMENT - 1);
    uint32_t flags = miCoreHeapLock();
    HeapBlock* block = heap_head;
    while (block && (!block->free || block->size < size)) block = block->next;
    if (!block) block = miCoreHeapExtend(size);
    if (block) {
        miCoreHeapSplit(block, size);
        block->free = 0;
    }
    miCoreHeapUnlock(flags);
    return block ? (void*)(block + 1) : 0;
}

void kfree(void* ptr) {
    if (!ptr) return;
    uint32_t flags = miCoreHeapLock();
    HeapBlock* block = heap_head;
    while (block && (void*)(block + 1) != ptr) block = block->next;
    if (!block || block->free) {
        miCoreHeapUnlock(flags);
        return;
    }
    block->free = 1;
    if (block->prev && block->prev->free && !block->region_size) {
        block = block->prev;
    }
    while (block->next && block->next->free && !block->next->region_size &&
           (uint8_t*)(block + 1) + block->size == (uint8_t*)block->next)
        miCoreHeapMergeNext(block);

    // 整个原始页段空闲时，从链表移除并归还页。
    if (block->region_size && block->free &&
        (!block->next || block->next->region_size)) {
        HeapBlock* prev = block->prev;
        HeapBlock* next = block->next;
        if (prev) prev->next = next;
        else heap_head = next;
        if (next) next->prev = prev;
        else heap_tail = prev;
        miCoreKernelFreePage(block);
    }
    miCoreHeapUnlock(flags);
}
