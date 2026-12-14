# 用户程序和内核一样是裸机代码，但入口和链接地址由 user.ld 决定。
set(MINUX_USER_C_FLAGS
    -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin
    -fno-asynchronous-unwind-tables -O2 -I${CMAKE_SOURCE_DIR}/code)
set(MINUX_USER_BIN "${MINUX_BIN_DIR}/user/fibonacci.bin")
set(MINUX_USER_ELF "${MINUX_BIN_DIR}/user/fibonacci.elf")

# start.asm 提供入口，stdio.c 提供用户态 write/puts 包装。
add_custom_command(
    OUTPUT "${MINUX_USER_BIN}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_BIN_DIR}/user"
    COMMAND "${MINUX_NASM}" -f elf32
            "${CMAKE_SOURCE_DIR}/code/user/apps/start.asm"
            -o "${MINUX_BIN_DIR}/user/start.o"
    COMMAND "${CMAKE_C_COMPILER}" ${MINUX_USER_C_FLAGS} -c
            "${CMAKE_SOURCE_DIR}/code/user/apps/fibonacci.c"
            -o "${MINUX_BIN_DIR}/user/fibonacci.o"
    COMMAND "${CMAKE_C_COMPILER}" ${MINUX_USER_C_FLAGS} -c
            "${CMAKE_SOURCE_DIR}/code/user/lib/stdio.c"
            -o "${MINUX_BIN_DIR}/user/stdio.o"
    COMMAND "${MINUX_LD}" -m elf_i386
            -T "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
            -o "${MINUX_USER_ELF}"
            "${MINUX_BIN_DIR}/user/start.o"
            "${MINUX_BIN_DIR}/user/fibonacci.o"
            "${MINUX_BIN_DIR}/user/stdio.o"
    COMMAND "${MINUX_OBJCOPY}" -O binary "${MINUX_USER_ELF}"
            "${MINUX_USER_BIN}"
    DEPENDS
        "${CMAKE_SOURCE_DIR}/code/user/apps/start.asm"
        "${CMAKE_SOURCE_DIR}/code/user/apps/fibonacci.c"
        "${CMAKE_SOURCE_DIR}/code/user/lib/stdio.c"
        "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
    VERBATIM)
add_custom_target(user-apps DEPENDS "${MINUX_USER_BIN}")
