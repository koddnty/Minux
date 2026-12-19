global syscall_entry
global syscall_return

; 选择子在 kernel_entry.asm 里定义(GDT 是它的), 用 extern 引过来
extern SelectorKernelData32
extern kernel_write
extern kernel_read
extern kernel_open
extern kernel_close
extern kernel_lseek
extern kernel_mkdir
extern kernel_unlink
extern kernel_rmdir
extern miCoreSchedulerExit
extern miCoreWaitPid
extern miCoreSetPgid
extern miCoreGetPgid
extern miCoreSetForegroundGroup
extern miCoreGetForegroundGroup
extern miCoreSetSigintIgnore
extern miCoreCheckExitRequest
extern kernel_getenv
extern kernel_setenv
extern kernel_readdir
extern kernel_chdir
extern kernel_getcwd
extern kernel_rename
extern kernel_clear
extern kernel_environ
extern kernel_df
extern miCoreSbrk
extern miCoreFork
extern miCoreExec
extern miCoreGetPid

;EBX = arg1
;ECX = arg2
;EDX = arg3
;ESI = arg4
;EDI = arg5


[SECTION .text]
[BITS 32]


; 系统调用入口
syscall_entry:
    ; 上下文数据压栈
    push ds
    push es
    push fs
    push gs
    pushad
    ; 段切换
    mov ax, SelectorKernelData32
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    ; 进入系统调用

    ; 用 pushad 里保存的原始 eax: 压栈顺序是 EAX,ECX,EDX,EBX,ESP,EBP,ESI,EDI,
    ; eax 在最高地址 = [esp + 28]。用【间接跳转】连 edx(参数3) 都不碰。
    cmp dword [esp + 28], SYSCALL_COUNT
    jae syscall_bad                 ; 未知调用号: 返回 -1, 不跳飞

    mov eax, [esp + 28]             ; 取回调用号(eax 不是参数, 改它没关系)
    jmp dword [syscall_table + eax * 4]

syscall_bad:
    ; repair: 往 pushad 帧里的 eax 位置写 -1, popad 时就还给调用方了
    mov dword [esp + 28], -1

syscall_return:
    call miCoreCheckExitRequest
    ; 上下文恢复
    popad
    pop gs
    pop fs
    pop es
    pop ds
    iretd


; 系统调用入口汇编 ----------------------------------------
; kernel_write 系统调用
kernel_write_entry:
	push edx
	push ecx
	push ebx
	call kernel_write
	add esp, 12
	mov [esp + 28], eax
	jmp syscall_return


; 系统调用表 ----------------------------------------
[section .data]
; repair: 表项个数, syscall_entry 用它做越界检查(加新调用别忘了改这个数)
SYSCALL_COUNT equ 28

syscall_table:
    dd syscall_exit
    dd kernel_write_entry
    dd syscall_fork                         ; 进程创建
    dd syscall_exec                         ; 加载并执行
    dd syscall_get_pid                      ; 获取当前 pid
    dd kernel_read_entry
    dd kernel_open_entry
    dd kernel_close_entry
    dd kernel_lseek_entry
    dd syscall_sbrk
    dd syscall_mkdir
    dd syscall_unlink
    dd syscall_rmdir
    dd syscall_waitpid
    dd syscall_setpgid
    dd syscall_getpgid
    dd syscall_tcsetpgrp
    dd syscall_tcgetpgrp
    dd syscall_sigintignore
    dd syscall_getenv
    dd syscall_setenv
    dd syscall_readdir
    dd syscall_chdir
    dd syscall_getcwd
    dd syscall_df
    dd syscall_rename
    dd syscall_clear
    dd syscall_environ


; fork: 把当前 syscall 现场指针传给内核, 返回值写回保存的 EAX
[section .text]
syscall_sbrk:
    push ebx
    call miCoreSbrk
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

kernel_open_entry:
    push ecx
    push ebx
    call kernel_open
    add esp, 8
    mov [esp + 28], eax
    jmp syscall_return

kernel_close_entry:
    push ebx
    call kernel_close
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

kernel_lseek_entry:
    push edx
    push ecx
    push ebx
    call kernel_lseek
    add esp, 12
    mov [esp + 28], eax
    jmp syscall_return

kernel_read_entry:
    push edx
    push ecx
    push ebx
    call kernel_read
    add esp, 12
    mov [esp + 28], eax
    jmp syscall_return

syscall_fork:
    push esp
    call miCoreFork
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return


; exec: EBX 为路径，ECX 为参数数组
syscall_exec:
    push ecx
    push ebx
    call miCoreExec
    add esp, 8
    mov [esp + 28], eax
    jmp syscall_return


; get_pid: 没有参数
syscall_get_pid:
    call miCoreGetPid
    mov [esp + 28], eax
    jmp syscall_return


; 其他 ----------------------------------------
syscall_mkdir:
    push ebx
    call kernel_mkdir
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

syscall_unlink:
    push ebx
    call kernel_unlink
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

syscall_rmdir:
    push ebx
    call kernel_rmdir
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

syscall_waitpid:
    push ebx
    call miCoreWaitPid
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

syscall_setpgid:
    push ecx
    push ebx
    call miCoreSetPgid
    add esp, 8
    mov [esp + 28], eax
    jmp syscall_return

syscall_getpgid:
    push ebx
    call miCoreGetPgid
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

syscall_tcsetpgrp:
    push ebx
    call miCoreSetForegroundGroup
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

syscall_tcgetpgrp:
    call miCoreGetForegroundGroup
    mov [esp + 28], eax
    jmp syscall_return

syscall_sigintignore:
    push ebx
    call miCoreSetSigintIgnore
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

syscall_getenv:
    push edx
    push ecx
    push ebx
    call kernel_getenv
    add esp, 12
    mov [esp + 28], eax
    jmp syscall_return

syscall_setenv:
    push edx
    push ecx
    push ebx
    call kernel_setenv
    add esp, 12
    mov [esp + 28], eax
    jmp syscall_return

syscall_readdir:
    push edx
    push ecx
    push ebx
    call kernel_readdir
    add esp, 12
    mov [esp + 28], eax
    jmp syscall_return

syscall_chdir:
    push ebx
    call kernel_chdir
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

syscall_getcwd:
    push ecx
    push ebx
    call kernel_getcwd
    add esp, 8
    mov [esp + 28], eax
    jmp syscall_return

syscall_df:
    push ebx
    call kernel_df
    add esp, 4
    mov [esp + 28], eax
    jmp syscall_return

syscall_exit:
    push ebx
    call miCoreSchedulerExit
    add esp, 4
    mov dword [esp + 28], -1
    jmp syscall_return


syscall_rename:
    push ecx
    push ebx
    call kernel_rename
    add esp, 8
    mov [esp + 28], eax
    jmp syscall_return

syscall_clear:
    call kernel_clear
    mov [esp + 28], eax
    jmp syscall_return

syscall_environ:
    push edx
    push ecx
    push ebx
    call kernel_environ
    add esp, 12
    mov [esp + 28], eax
    jmp syscall_return

section .note.GNU-stack noalloc noexec nowrite progbits
