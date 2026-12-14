# Minux 构建入口：具体规则按模块放在 mk/ 目录。
# 常用目标：make、make build、make fs、make run、make clean。
.DEFAULT_GOAL := all

include mk/config.mk
include mk/boot.mk
include mk/kernel.mk
include mk/user.mk
include mk/test.mk
include mk/tools.mk
include mk/fs.mk
include mk/image.mk

.PHONY: all build run debug tools fs fs-staging check-image clean help \
        kernel-src test-progs test user-apps

all: $(BIN)/MBR.bin $(BIN)/loader.bin $(BIN)/kernel.bin \
     $(HOST_TOOLS) test-progs user-apps
