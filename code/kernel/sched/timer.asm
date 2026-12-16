[section .text]
[bits 32]

extern SelectorKernelData32
extern miCoreTimerInterrupt

global timer_interrupt_entry

timer_interrupt_entry:
    ; 保存被中断任务的段寄存器和通用寄存器。
    push ds
    push es
    push fs
    push gs
    pushad

    ; C 处理函数统一使用内核数据段。
    mov ax, SelectorKernelData32
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    call miCoreTimerInterrupt

    ; 如果发生了切换，下面的栈已经是下一个任务的中断现场。
    popad
    pop gs
    pop fs
    pop es
    pop ds
    iretd

section .note.GNU-stack noalloc noexec nowrite progbits
