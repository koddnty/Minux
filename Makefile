# ============================================================================
#  Minux 构建入口
#
#    make            只编译（MBR / loader / kernel / host 工具 / test 里的测试程序），不碰磁盘
#    make build      重新构建磁盘镜像（清零 + dd 引导链 + 建文件系统 + 装入 /test 里的测试程序）⚠ 会清掉手动加的文件
#    make run        用【当前】磁盘启动 QEMU（不重建，保留你手动增量加的文件）
#    make debug      同上，带异常日志（qemu.log）
#    make tools      只编宿主机侧工具（host/*.c → bin/*）
#    make test       只编 test/ 下的测试程序（裸二进制，产物 test/bin/*.bin）
#    make fs         只重建文件系统部分（引导链不动）
#    make kernel-src 列出内核会编哪些文件 / include 路径
#    make clean      删掉编译产物
#    make help       打印这段说明
#
#  典型用法：
#    make && make build && make run      # 改了代码，重建磁盘再跑
#    make && ./bin/fshell ../nvme0virtual  # 只重编工具，然后手动往盘里加文件
#
#  常用覆盖：make IMAGE=../other.img  /  make QEMU=qemu-system-i386
# ============================================================================

IMAGE          ?= ../nvme0virtual
QEMU           ?= qemu-system-x86_64
SHELL          := /bin/bash     # check 目标里用了 $((16#..))，dash 不认，必须 bash

BIN            := bin

# 磁盘布局：只在这里写一次 ----------------------------------------
#   loader.asm 里的 LOADER_START_SECTOR / KERNEL_SECTOR_BEGIN / KERNEL_SECTOR_COUNT
#   必须和下面这几个值一致（check 目标已经不在了，只能靠手动对齐）。
#
#   repair: KERNEL_SECTORS 必须 >= ceil(kernel.bin 字节数 / 512)，否则 loader 读到的
#   repair: 是半个内核，表现是进内核后随机跑飞。加完新模块记得看一眼 bin/kernel.bin 大小。
SECTOR_MBR     := 0
SECTOR_LOADER  := 3
SECTOR_KERNEL  := 32
KERNEL_SECTORS := 64
KERNEL_BASE    := 0x100000
IMAGE_MB       := 128

NASM      := nasm
CC        := gcc
NASMFLAGS := -f bin

# 宿主机侧（有 glibc）
CFLAGS    := -O2 -Wall -D_FILE_OFFSET_BITS=64 -I code -I host

# 内核源码：递归收 code/kernel 下所有 .c / .asm
#   子目录（lib/、syscall/ …）自动包含 —— 想加新模块就在 code/kernel/ 下建个子目录，
#   比如把系统调用放 code/kernel/syscall/{syscall.c,syscall.h}，Makefile 不用改。
KERNEL_C    := $(shell find code/kernel -name '*.c')
KERNEL_ASM  := $(shell find code/kernel -name '*.asm')

# asm 之间共享的 %include 文件（选择子、Descriptor 宏这类）。
# repair: 之前 .asm.o 规则只依赖 .asm 自己，加个 .inc 进去 make 不会重编。
KERNEL_ASM_INC := $(shell find code/kernel -name '*.inc')

# 内核也要用的 minFs 部分：文件系统树 + 磁盘读扇区（miCoreProgramLoader 要从盘上读程序）。
#   fsTree.c 里写的是 #include <string.h>，靠 KCFLAGS 里的 -I code/tools 换成内核那份，
#   实现由 code/tools/cstring.c 提供（strcpy/strcmp/strlen/memcpy/memset），所以它一行不用改。
#   readSector.asm 提供内核侧的 miReadSector / miWriteSector（宿主侧那份在 host/fsSys.c）。
KERNEL_FS_C   := $(shell find code/minFs -name '*.c')
KERNEL_FS_ASM := code/minFs/readSector.asm

# 每个内核子目录都进 include 路径，代码里可以直接 #include "kprintf.h"
# repair: 原来写的是 $(dir $(shell find … -type d))，而 $(dir) 是"取文件所在目录"的，
# repair: 对目录用它会把最后一段吃掉（code/kernel/syscall → code/kernel/），子目录其实没进搜索路径。
KERNEL_INC  := $(sort $(addsuffix /,$(shell find code/kernel -type d)))

# 内核也要用的 libc 子集：实现在 code/tools，声明在 code/tools/string.h
# （内核是 freestanding，没有 glibc，memset/memcpy 这些得自己链进来）
KERNEL_SUPPORT_C := code/tools/cstring.c

# 用户应用: 斐波那契程序, 由 /apps/fibonacci 加载
USER_APP_BIN := $(BIN)/user/fibonacci.bin
USER_APP_CFLAGS := -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin \
                   -fno-asynchronous-unwind-tables -O2 -I code

KERNEL_OBJS := $(patsubst code/kernel/%.asm,$(BIN)/kernel/%.asm.o,$(KERNEL_ASM)) \
               $(patsubst code/minFs/%.asm,$(BIN)/kernel/minFs/%.asm.o,$(KERNEL_FS_ASM)) \
               $(patsubst code/kernel/%.c,$(BIN)/kernel/%.c.o,$(KERNEL_C)) \
               $(patsubst code/minFs/%.c,$(BIN)/kernel/minFs/%.c.o,$(KERNEL_FS_C)) \
               $(patsubst code/tools/%.c,$(BIN)/kernel/tools/%.c.o,$(KERNEL_SUPPORT_C))

# 内核侧（freestanding，不能用 glibc；<string.h> 取自 code/tools）
KCFLAGS   := -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin \
             -fno-asynchronous-unwind-tables -I code -I code/tools \
             $(addprefix -I ,$(KERNEL_INC))

# test_build.c 是【库】(没有 main)，由 build.c 调用，所以不能当工具单独编
HOST_SUPPORT := host/fsSys.c host/copyFs.c host/test_build.c
HOST_SRCS  := $(filter-out $(HOST_SUPPORT),$(wildcard host/*.c))
HOST_TOOLS := $(patsubst host/%.c,$(BIN)/%,$(HOST_SRCS))

.PHONY: all build run debug tools fs check clean help kernel-src check-image test-progs test user-apps

# 默认目标：只编译，不动磁盘（所以你别怕 make 一下就把盘里的文件冲了）
all: $(BIN)/MBR.bin $(BIN)/loader.bin $(BIN)/kernel.bin $(HOST_TOOLS) test-progs user-apps

# ---------------------------------------------------------------------------
# 测试程序（test/ 有自己的 Makefile，产物 test/bin/<名字>.bin 是【裸二进制】）
#   顶层只负责转调；build 依赖 all，所以跑 make build 时它一定先编好。
# ---------------------------------------------------------------------------
test-progs:
	@$(MAKE) --no-print-directory -C test

test: test-progs

# ---------------------------------------------------------------------------
# 用户应用: code/user/apps/*.c + 公共入口 + 用户库 -> 裸二进制
# ---------------------------------------------------------------------------
user-apps: $(USER_APP_BIN)

$(USER_APP_BIN): code/user/apps/fibonacci.c code/user/apps/start.asm \
                 code/user/apps/user.ld code/user/lib/stdio.c | $(BIN)
	@mkdir -p $(BIN)/user
	$(NASM) -f elf32 code/user/apps/start.asm -o $(BIN)/user/start.o
	$(CC) $(USER_APP_CFLAGS) -c code/user/apps/fibonacci.c -o $(BIN)/user/fibonacci.o
	$(CC) $(USER_APP_CFLAGS) -c code/user/lib/stdio.c -o $(BIN)/user/stdio.o
	ld -m elf_i386 -T code/user/apps/user.ld -o $(BIN)/user/fibonacci.elf \
	    $(BIN)/user/start.o $(BIN)/user/fibonacci.o $(BIN)/user/stdio.o
	objcopy -O binary $(BIN)/user/fibonacci.elf $@
	@echo "  用户应用 $@: $$(stat -c %s $@) 字节"

# ---------------------------------------------------------------------------
# 引导链
# ---------------------------------------------------------------------------
$(BIN)/MBR.bin: code/boot/MBR.asm | $(BIN)
	$(NASM) $(NASMFLAGS) $< -o $@

$(BIN)/loader.bin: code/boot/loader.asm | $(BIN)
	$(NASM) $(NASMFLAGS) $< -o $@


# ---------------------------------------------------------------------------
# 内核：code/kernel/**/*.asm + **/*.c  →  elf  →  裸二进制 kernel.bin
#
#   和你编用户程序（gcc -m32 -c / ld -m elf_i386）是同一套路，区别只有三点：
#     1) 加 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin（没有 libc）
#     2) 链接用内核自己的脚本 kernel.ld（决定加载地址 $(KERNEL_BASE) 和 __bss_* 符号）
#     3) 最后 objcopy -O binary 出裸二进制，由 loader 直接读到内存里跑
#
#   目标文件按源码目录结构放到 bin/kernel/ 下（如 bin/kernel/syscall/kprintf.c.o）
#
#   子目录里的 .asm（如 syscall/ksyscall.asm）由上面的 find 自动收进来，不用加规则；
#   跨文件引用符号用 global / extern，选择子这类常量已经导成 ABS 符号。
#   要共享宏或常量文件，放 code/kernel/*.inc 然后 %include 就行（-I 已经加好）。
# ---------------------------------------------------------------------------
$(BIN)/kernel/%.asm.o: code/kernel/%.asm $(KERNEL_ASM_INC)
	@mkdir -p $(dir $@)
	$(NASM) -f elf32 $(addprefix -I,$(KERNEL_INC)) $< -o $@

$(BIN)/kernel/%.c.o: code/kernel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(KCFLAGS) -c $< -o $@

# minFs 也编进内核（上面 KERNEL_FS_C / KERNEL_FS_ASM），规则和 code/kernel 那两条一样，
# 只是源码在 code/minFs 下，单独写两条；产物照样按目录结构落到 bin/kernel/minFs/。
$(BIN)/kernel/minFs/%.asm.o: code/minFs/%.asm $(KERNEL_ASM_INC)
	@mkdir -p $(dir $@)
	$(NASM) -f elf32 $(addprefix -I,$(KERNEL_INC)) $< -o $@

$(BIN)/kernel/minFs/%.c.o: code/minFs/%.c
	@mkdir -p $(dir $@)
	$(CC) $(KCFLAGS) -c $< -o $@

$(BIN)/kernel/tools/%.c.o: code/tools/%.c
	@mkdir -p $(dir $@)
	$(CC) $(KCFLAGS) -c $< -o $@

$(BIN)/kernel.bin: $(KERNEL_OBJS) code/kernel/kernel.ld | $(BIN)
	ld -m elf_i386 -T code/kernel/kernel.ld -o $(BIN)/kernel.elf $(KERNEL_OBJS)
	objcopy -O binary $(BIN)/kernel.elf $@
	@# repair: 内核超过 loader 能读的扇区数会被【静默截断】(现象是进内核后随机跑飞，
	@# repair: 不是明显报错)，所以在编译期就拦下来，并打印实际占用。
	@sz=$$(stat -c %s $@); max=$$(( $(KERNEL_SECTORS) * 512 )); \
	 if [ $$sz -gt $$max ]; then \
	   echo "错误: $@ 有 $$sz 字节，超过 loader 的 $(KERNEL_SECTORS) 扇区($$max 字节)上限"; \
	   echo "      改大时要同时改 code/boot/loader.asm 的 KERNEL_SECTOR_COUNT 和这里"; \
	   echo "      的 KERNEL_SECTORS（两边必须一致），然后 make build"; \
	   exit 1; \
	 fi; \
	 echo "内核大小: $$sz / $$max 字节 (用了 $$(( (sz + 511) / 512 )) / $(KERNEL_SECTORS) 扇区)"

# 列出内核实际会编哪些文件（排查"文件没被编进去"很有用）
kernel-src:
	@echo "内核 C   源文件:"; for f in $(KERNEL_C);     do echo "  $$f"; done
	@echo "内核 asm 源文件:"; for f in $(KERNEL_ASM);   do echo "  $$f"; done
	@echo "minFs   源文件:"; for f in $(KERNEL_FS_C) $(KERNEL_FS_ASM); do echo "  $$f"; done
	@echo "libc    子集:";   for f in $(KERNEL_SUPPORT_C); do echo "  $$f"; done
	@echo "asm 共享片段:";   for f in $(KERNEL_ASM_INC); do echo "  $$f"; done
	@echo "include 路径:";    for f in $(KERNEL_INC); do echo "  $$f"; done

# 用户程序（test/ 里那套）：交给 FS 装盘后由内核加载
#   参考命令就是我以前手动敲的那两条：
#     nasm -f elf32 xx.asm -o xx.o
#     gcc -m32 -c yy.c -o yy.o
#     ld -m elf_i386 -s -o prog xx.o yy.o

# ---------------------------------------------------------------------------
# 宿主机侧工具（文件系统读写、未来的 mkfs 都放 host/）
#   注意：宿主编译用 glibc 的 string.h，不要加 -I code/tools（那个是给内核用的）
# ---------------------------------------------------------------------------
tools: $(HOST_TOOLS)

# 规则：host/xxx.c  →  bin/xxx（自动带上 fsTree.c / fsSys.c / copyFs.c）
$(BIN)/%: host/%.c $(KERNEL_FS_C) $(HOST_SUPPORT) | $(BIN)
	$(CC) $(CFLAGS) -o $@ $^

# 只重建文件系统部分（引导链不动；内核照旧由 build.c 装进去）
fs: $(BIN)/build $(BIN)/kernel.bin
	$(BIN)/build $(IMAGE) $(BIN)/kernel.bin

$(BIN):
	@mkdir -p $(BIN)

# ---------------------------------------------------------------------------
# 重新构建磁盘：清零 + dd 写引导链 + host/build.c 建文件系统
#   这条命令会把整块盘清空重建，手动用 fshell 加的文件会没 —— 想保留就别跑它
# ---------------------------------------------------------------------------
build: all
	@echo "== 清零镜像 $(IMAGE) ($(IMAGE_MB)MB) =="
	@dd if=/dev/zero of=$(IMAGE) bs=1M count=$(IMAGE_MB) status=none
	@dd if=$(BIN)/MBR.bin    of=$(IMAGE) bs=512 seek=$(SECTOR_MBR)    count=1 conv=notrunc status=none
	@dd if=$(BIN)/loader.bin of=$(IMAGE) bs=512 seek=$(SECTOR_LOADER) conv=notrunc status=none
	@dd if=$(BIN)/kernel.bin of=$(IMAGE) bs=512 seek=$(SECTOR_KERNEL) conv=notrunc status=none
	@echo "引导链写入完成：MBR@$(SECTOR_MBR)、loader@$(SECTOR_LOADER)、kernel@$(SECTOR_KERNEL)"
	$(BIN)/build $(IMAGE) $(BIN)/kernel.bin

# 启动前先检查镜像在不在（run 故意不依赖 build：要保留手动加的文件时直接跑就行）
check-image:
	@test -f $(IMAGE) || { echo "镜像 $(IMAGE) 不存在，先跑一次：make build"; exit 1; }

run: check-image
	$(QEMU) -drive file=$(IMAGE),format=raw

debug: check-image
	@echo "== 启动 QEMU，异常日志写 qemu.log（Ctrl-C 结束）=="
	$(QEMU) -drive file=$(IMAGE),format=raw -no-reboot -no-shutdown \
	    -d int,cpu_reset -D qemu.log
	@echo "挂了就看：grep -nE 'v=0[0-9a-f]{2}|Triple fault' qemu.log | tail"

clean:
	rm -f $(BIN)/MBR.bin $(BIN)/loader.bin $(BIN)/loader.o $(BIN)/loader.elf \
	      $(BIN)/kernel.bin $(BIN)/kernel.elf $(HOST_TOOLS) qemu.log
	rm -rf $(BIN)/kernel $(BIN)/user
	@$(MAKE) --no-print-directory -C test clean

# ---------------------------------------------------------------------------
# 布局自检：Makefile 和 asm 里的三组常量必须对得上（以前踩过好几次）
#   不想要它就把 image 依赖里的 check 去掉，改成手动 `make check`。
# ---------------------------------------------------------------------------

help:
	@sed -n '2,19p' Makefile | sed 's/^# \{0,1\}//'
	@echo ""
	@echo "当前布局：镜像=$(IMAGE)"
	@echo "  MBR@$(SECTOR_MBR)  loader@$(SECTOR_LOADER)  kernel@$(SECTOR_KERNEL)（$(KERNEL_SECTORS) 扇区，加载到 $(KERNEL_BASE)）"
