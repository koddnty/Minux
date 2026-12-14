# 镜像和工具配置。
IMAGE ?= ../nvme0virtual
QEMU ?= qemu-system-x86_64
SHELL := /bin/bash
BIN := bin

# 引导链在镜像中的固定位置。
SECTOR_MBR := 0
SECTOR_LOADER := 3
SECTOR_KERNEL := 32
KERNEL_SECTORS := 64
KERNEL_BASE := 0x100000
IMAGE_MB := 128

# 宿主机编译使用 glibc，内核使用项目自己的 freestanding libc。
NASM := nasm
CC := gcc
NASMFLAGS := -f bin
CFLAGS := -O2 -Wall -D_FILE_OFFSET_BITS=64 -I code -I host

# 内核和用户程序的编译参数。
KERNEL_INC := $(sort $(addsuffix /,$(shell find code/kernel -type d)))
KERNEL_SUPPORT_C := code/tools/cstring.c
KCFLAGS := -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin \
           -fno-asynchronous-unwind-tables -I code -I code/tools \
           $(addprefix -I ,$(KERNEL_INC))

USER_APP_BIN := $(BIN)/user/fibonacci.bin
USER_APP_CFLAGS := -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin \
                   -fno-asynchronous-unwind-tables -O2 -I code

# 宿主机工具共用磁盘扇区 API 和文件复制 API。
HOST_SUPPORT := host/fsSys.c host/copyFs.c
HOST_SRCS := $(filter-out $(HOST_SUPPORT),$(wildcard host/*.c))
HOST_TOOLS := $(patsubst host/%.c,$(BIN)/%,$(HOST_SRCS))

# 这些文件由构建产物更新，image-root 中的其他文件会被一并安装。
FS_STAGING := image-root
FS_STAGING_FILES := $(FS_STAGING)/root/kernel/kernel \
                    $(FS_STAGING)/test/hellominux \
                    $(FS_STAGING)/apps/fibonacci

$(BIN):
	@mkdir -p $@
