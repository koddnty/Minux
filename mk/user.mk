# 构建裸用户程序，输出文件由文件系统安装到 /apps/。
$(USER_APP_BIN): code/user/apps/fibonacci.c code/user/apps/start.asm \
                 code/user/apps/user.ld code/user/lib/stdio.c | $(BIN)
	@mkdir -p $(BIN)/user
	$(NASM) -f elf32 code/user/apps/start.asm -o $(BIN)/user/start.o
	$(CC) $(USER_APP_CFLAGS) -c code/user/apps/fibonacci.c -o $(BIN)/user/fibonacci.o
	$(CC) $(USER_APP_CFLAGS) -c code/user/lib/stdio.c -o $(BIN)/user/stdio.o
	ld -m elf_i386 -T code/user/apps/user.ld -o $(BIN)/user/fibonacci.elf \
	    $(BIN)/user/start.o $(BIN)/user/fibonacci.o $(BIN)/user/stdio.o
	objcopy -O binary $(BIN)/user/fibonacci.elf $@

user-apps: $(USER_APP_BIN)
