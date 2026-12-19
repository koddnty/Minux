#include "stdlib.h"
#include "unistd.h"
#include <stdint.h>

#define HEAP_ALIGNMENT 16u
#define HEAP_PAGE_SIZE 4096u

typedef struct __attribute__((aligned(HEAP_ALIGNMENT))) UserHeapBlock {
    size_t size;                    // 数据区长度
    struct UserHeapBlock* next;     // 下一块
    struct UserHeapBlock* prev;     // 上一块
    unsigned int free;              // 非零表示空闲
} UserHeapBlock;

static UserHeapBlock* heap_head;
static UserHeapBlock* heap_tail;

static uintptr_t blockEnd(UserHeapBlock* block) {
    return (uintptr_t)(block + 1) + block->size;
}

static void mergeNext(UserHeapBlock* block) {
    UserHeapBlock* next = block->next;
    if (!next || !next->free || blockEnd(block) != (uintptr_t)next) return;
    block->size += sizeof(*next) + next->size;
    block->next = next->next;
    if (block->next) block->next->prev = block;
    else heap_tail = block;
}

static void splitBlock(UserHeapBlock* block, size_t size) {
    if (block->size - size < sizeof(UserHeapBlock) + HEAP_ALIGNMENT) return;
    UserHeapBlock* rest = (UserHeapBlock*)((char*)(block + 1) + size);
    rest->size = block->size - size - sizeof(*rest);
    rest->free = 1;
    rest->prev = block;
    rest->next = block->next;
    if (rest->next) rest->next->prev = rest;
    else heap_tail = rest;
    block->next = rest;
    block->size = size;
}

static UserHeapBlock* extendHeap(size_t size) {
    void* current = sbrk(0);
    if (current == (void*)-1) return 0;
    uintptr_t address = (uintptr_t)current;
    unsigned int padding = (0u - address) & (HEAP_ALIGNMENT - 1);
    if (padding) {
        if (sbrk((int)padding) == (void*)-1) return 0;
        address += padding;
    }
    unsigned int inside = address & (HEAP_PAGE_SIZE - 1);
    if (size > 0x7fffffffu - sizeof(UserHeapBlock) - inside - HEAP_PAGE_SIZE) return 0;
    size_t bytes = (size + sizeof(UserHeapBlock) + inside + HEAP_PAGE_SIZE - 1) &
                   ~(size_t)(HEAP_PAGE_SIZE - 1);
    bytes -= inside;
    void* memory = sbrk((int)bytes);
    if (memory == (void*)-1) return 0;

    if (heap_tail && heap_tail->free && blockEnd(heap_tail) == (uintptr_t)memory) {
        heap_tail->size += bytes;
        return heap_tail;
    }
    UserHeapBlock* block = (UserHeapBlock*)memory;
    block->size = bytes - sizeof(*block);
    block->free = 1;
    block->prev = heap_tail;
    block->next = 0;
    if (heap_tail) heap_tail->next = block;
    else heap_head = block;
    heap_tail = block;
    return block;
}

void* malloc(size_t size) {
    if (!size || size > 0x7fffffffu - HEAP_ALIGNMENT) return 0;
    size = (size + HEAP_ALIGNMENT - 1) & ~(size_t)(HEAP_ALIGNMENT - 1);
    UserHeapBlock* block = heap_head;
    while (block && (!block->free || block->size < size)) block = block->next;
    if (!block) block = extendHeap(size);
    if (!block) return 0;
    splitBlock(block, size);
    block->free = 0;
    return block + 1;
}

static void trimHeap(UserHeapBlock* block) {
    if (block != heap_tail || blockEnd(block) != (uintptr_t)sbrk(0)) return;
    uintptr_t start = (uintptr_t)block;
    uintptr_t end = blockEnd(block);
    uintptr_t keep = start;
    if (start & (HEAP_PAGE_SIZE - 1))
        keep = (start + sizeof(*block) + HEAP_ALIGNMENT + HEAP_PAGE_SIZE - 1) &
               ~(uintptr_t)(HEAP_PAGE_SIZE - 1);
    if (keep >= end || end - keep > 0x7fffffffu) return;
    UserHeapBlock* prev = block->prev;
    if (sbrk(-(int)(end - keep)) == (void*)-1) return;
    if (keep == start) {
        heap_tail = prev;
        if (prev) prev->next = 0;
        else heap_head = 0;
    } else {
        block->size = keep - start - sizeof(*block);
    }
}

void free(void* ptr) {
    if (!ptr) return;
    UserHeapBlock* block = heap_head;
    while (block && (void*)(block + 1) != ptr) block = block->next;
    if (!block || block->free) return;
    block->free = 1;
    if (block->prev && block->prev->free && blockEnd(block->prev) == (uintptr_t)block)
        block = block->prev;
    while (block->next && block->next->free && blockEnd(block) == (uintptr_t)block->next)
        mergeNext(block);
    trimHeap(block);
}
