# 测试程序也必须输出裸二进制，内核加载器不会解析 ELF 文件头。
set(MINUX_TEST_C_FLAGS
    -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin
    -fno-asynchronous-unwind-tables -O2 -Wall -I${CMAKE_SOURCE_DIR}/code)
set(MINUX_TEST_BIN "${MINUX_TEST_BIN_DIR}/hellominux.bin")
set(MINUX_TEST_ELF "${MINUX_TEST_BIN_DIR}/hellominux.elf")

# 测试程序额外链接用户态 stdio 和 threads 运行时。
add_custom_command(
    OUTPUT "${MINUX_TEST_BIN}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_TEST_BIN_DIR}"
    COMMAND "${MINUX_NASM}" -f elf32
            "${CMAKE_SOURCE_DIR}/test/hellominux.asm"
            -o "${MINUX_TEST_BIN_DIR}/hellominux.asm.o"
    COMMAND "${CMAKE_C_COMPILER}" ${MINUX_TEST_C_FLAGS} -c
            "${CMAKE_SOURCE_DIR}/code/user/lib/stdio.c"
            -o "${MINUX_TEST_BIN_DIR}/hellominux.rt.stdio.o"
    COMMAND "${CMAKE_C_COMPILER}" ${MINUX_TEST_C_FLAGS} -c
            "${CMAKE_SOURCE_DIR}/code/user/lib/threads.c"
            -o "${MINUX_TEST_BIN_DIR}/hellominux.rt.threads.o"
    COMMAND "${CMAKE_C_COMPILER}" ${MINUX_TEST_C_FLAGS} -c
            "${CMAKE_SOURCE_DIR}/test/hellominux.c"
            -o "${MINUX_TEST_BIN_DIR}/hellominux.c.o"
    COMMAND "${MINUX_LD}" -m elf_i386 -T "${CMAKE_SOURCE_DIR}/test/test.ld"
            -o "${MINUX_TEST_ELF}"
            "${MINUX_TEST_BIN_DIR}/hellominux.asm.o"
            "${MINUX_TEST_BIN_DIR}/hellominux.rt.stdio.o"
            "${MINUX_TEST_BIN_DIR}/hellominux.rt.threads.o"
            "${MINUX_TEST_BIN_DIR}/hellominux.c.o"
    COMMAND "${MINUX_OBJCOPY}" -O binary "${MINUX_TEST_ELF}"
            "${MINUX_TEST_BIN}"
    DEPENDS
        "${CMAKE_SOURCE_DIR}/test/hellominux.asm"
        "${CMAKE_SOURCE_DIR}/test/hellominux.c"
        "${CMAKE_SOURCE_DIR}/test/test.ld"
        "${CMAKE_SOURCE_DIR}/code/user/lib/stdio.c"
        "${CMAKE_SOURCE_DIR}/code/user/lib/threads.c"
    VERBATIM)
add_custom_target(test-progs DEPENDS "${MINUX_TEST_BIN}")
add_custom_target(test DEPENDS test-progs)

# 检查 _start 地址和输出格式，防止误把 ELF 交给内核加载器。
add_custom_target(check-entry
    COMMAND "${CMAKE_COMMAND}" -Delf=${MINUX_TEST_ELF}
            -Dbinary=${MINUX_TEST_BIN}
            -P "${CMAKE_SOURCE_DIR}/cmake/check_entry.cmake"
    DEPENDS test-progs
    VERBATIM)
