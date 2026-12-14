; 用户程序通用入口: 设置用户段, 调 main, 返回后 exit(0)
[BITS 32]

[section .text]
global _start
extern main

_start:
    mov ax, 0x23
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    and esp, 0xFFFFFFF0
    call main

    xor ebx, ebx
    xor eax, eax
    int 0x80

.hang:
    jmp .hang


section .note.GNU-stack noalloc noexec nowrite progbits
