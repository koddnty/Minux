# 把构建产物放入可读的镜像源目录。
fs-staging: test-progs user-apps $(FS_STAGING_FILES)

$(FS_STAGING)/root/kernel/kernel: $(BIN)/kernel.bin
	@mkdir -p $(dir $@)
	cp $< $@

$(FS_STAGING)/test/hellominux: test/bin/hellominux.bin
	@mkdir -p $(dir $@)
	cp $< $@

$(FS_STAGING)/apps/fibonacci: $(USER_APP_BIN)
	@mkdir -p $(dir $@)
	cp $< $@

# 只重建文件系统，不改动 MBR、loader 和 kernel 区域。
fs: $(BIN)/mkfs $(BIN)/fsinstall fs-staging
	$(BIN)/mkfs $(IMAGE)
	$(BIN)/fsinstall $(IMAGE) $(FS_STAGING)
