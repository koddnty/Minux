# test/ 使用自己的 Makefile 构建裸测试程序。
test-progs:
	@$(MAKE) --no-print-directory -C test

test: test-progs
