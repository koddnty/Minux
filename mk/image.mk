# 创建完整镜像：清空镜像、写入引导链、格式化并安装文件。
build: all fs-staging
	@echo "清零镜像: $(IMAGE) ($(IMAGE_MB)MB)"
	@dd if=/dev/zero of=$(IMAGE) bs=1M count=$(IMAGE_MB) status=none
	@dd if=$(BIN)/MBR.bin of=$(IMAGE) bs=512 seek=$(SECTOR_MBR) count=1 conv=notrunc status=none
	@dd if=$(BIN)/loader.bin of=$(IMAGE) bs=512 seek=$(SECTOR_LOADER) conv=notrunc status=none
	@dd if=$(BIN)/kernel.bin of=$(IMAGE) bs=512 seek=$(SECTOR_KERNEL) conv=notrunc status=none
	$(BIN)/mkfs $(IMAGE)
	$(BIN)/fsinstall $(IMAGE) $(FS_STAGING)

# QEMU 启动和清理目标。
check-image:
	@test -f $(IMAGE) || { echo "镜像不存在: $(IMAGE)"; exit 1; }

run: check-image
	$(QEMU) -drive file=$(IMAGE),format=raw

debug: check-image
	$(QEMU) -drive file=$(IMAGE),format=raw -no-reboot -no-shutdown \
		-d int,cpu_reset -D qemu.log

clean:
	rm -f $(BIN)/MBR.bin $(BIN)/loader.bin $(BIN)/loader.o $(BIN)/loader.elf \
	      $(BIN)/kernel.bin $(BIN)/kernel.elf $(BIN)/build $(HOST_TOOLS) qemu.log
	rm -rf $(BIN)/kernel $(BIN)/user
	@$(MAKE) --no-print-directory -C test clean

help:
	@echo "make                 编译全部目标"
	@echo "make build           重建完整磁盘镜像"
	@echo "make fs              只重建文件系统"
	@echo "make run             启动 QEMU"
	@echo "make debug           启动 QEMU 并记录 qemu.log"
	@echo "make clean           清理编译产物"
