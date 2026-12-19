[section .text]
[bits 32]
extern SelectorKernelData32
extern miCoreKeyboardInterrupt
extern miCoreCheckExitRequest
global keyboard_interrupt_entry

keyboard_interrupt_entry:
    ; 保存被中断任务的现场。
    push ds
    push es
    push fs
    push gs
    pushad
    mov ax, SelectorKernelData32
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    cld
    call miCoreKeyboardInterrupt
    ; 仅在返回用户态前检查退出请求。
    test byte [esp + 52], 3
    jz .restore
    call miCoreCheckExitRequest
.restore:
    popad
    pop gs
    pop fs
    pop es
    pop ds
    iretd

section .note.GNU-stack noalloc noexec nowrite progbits
