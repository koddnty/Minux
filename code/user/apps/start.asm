; 用户程序通用入口：读取 argc 和 argv，调用 main 后退出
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

    mov eax, [esp]             ; argc
    lea edx, [esp + 4]         ; argv
    and esp, 0xFFFFFFF0
    sub esp, 8
    push edx
    push eax
    call main

    mov ebx, eax
    xor eax, eax
    int 0x80

.hang:
    jmp .hang


section .note.GNU-stack noalloc noexec nowrite progbits
