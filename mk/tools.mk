# 编译 host/ 下的 mkfs、fsinstall 和 fshell。
tools: $(HOST_TOOLS)

$(BIN)/%: host/%.c $(KERNEL_FS_C) $(HOST_SUPPORT) | $(BIN)
	$(CC) $(CFLAGS) -o $@ $^
