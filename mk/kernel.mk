# 自动收集内核、minFs 和内核 libc 源文件。
KERNEL_C := $(shell find code/kernel -name '*.c')
KERNEL_ASM := $(shell find code/kernel -name '*.asm')
KERNEL_ASM_INC := $(shell find code/kernel -name '*.inc')
KERNEL_FS_C := $(shell find code/minFs -name '*.c')
KERNEL_FS_ASM := code/minFs/readSector.asm

# 内核对象按源文件目录映射到 bin/kernel/。
KERNEL_OBJS := $(patsubst code/kernel/%.asm,$(BIN)/kernel/%.asm.o,$(KERNEL_ASM)) \
               $(patsubst code/minFs/%.asm,$(BIN)/kernel/minFs/%.asm.o,$(KERNEL_FS_ASM)) \
               $(patsubst code/kernel/%.c,$(BIN)/kernel/%.c.o,$(KERNEL_C)) \
               $(patsubst code/minFs/%.c,$(BIN)/kernel/minFs/%.c.o,$(KERNEL_FS_C)) \
               $(patsubst code/tools/%.c,$(BIN)/kernel/tools/%.c.o,$(KERNEL_SUPPORT_C))

$(BIN)/kernel/%.asm.o: code/kernel/%.asm $(KERNEL_ASM_INC)
	@mkdir -p $(dir $@)
	$(NASM) -f elf32 $(addprefix -I,$(KERNEL_INC)) $< -o $@

$(BIN)/kernel/%.c.o: code/kernel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(KCFLAGS) -c $< -o $@

$(BIN)/kernel/minFs/%.asm.o: code/minFs/%.asm $(KERNEL_ASM_INC)
	@mkdir -p $(dir $@)
	$(NASM) -f elf32 $(addprefix -I,$(KERNEL_INC)) $< -o $@

$(BIN)/kernel/minFs/%.c.o: code/minFs/%.c
	@mkdir -p $(dir $@)
	$(CC) $(KCFLAGS) -c $< -o $@

$(BIN)/kernel/tools/%.c.o: code/tools/%.c
	@mkdir -p $(dir $@)
	$(CC) $(KCFLAGS) -c $< -o $@

# 内核超过 loader 的读取上限时直接停止构建。
$(BIN)/kernel.bin: $(KERNEL_OBJS) code/kernel/kernel.ld | $(BIN)
	ld -m elf_i386 -T code/kernel/kernel.ld -o $(BIN)/kernel.elf $(KERNEL_OBJS)
	objcopy -O binary $(BIN)/kernel.elf $@
	@size=$$(stat -c %s $@); max=$$(( $(KERNEL_SECTORS) * 512 )); \
	if [ $$size -gt $$max ]; then \
		echo "错误: 内核大小 $$size 超过上限 $$max"; exit 1; \
	fi; \
	echo "内核大小: $$size / $$max 字节"

kernel-src:
	@echo "kernel C:"; for file in $(KERNEL_C); do echo "  $$file"; done
	@echo "kernel asm:"; for file in $(KERNEL_ASM); do echo "  $$file"; done
	@echo "minFs:"; for file in $(KERNEL_FS_C) $(KERNEL_FS_ASM); do echo "  $$file"; done
