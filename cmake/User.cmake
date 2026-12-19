# 用户程序和测试程序共用的 32 位裸机编译参数。
add_library(user_options INTERFACE)
target_compile_options(user_options INTERFACE
    $<$<COMPILE_LANGUAGE:C,CXX>:-m32;-ffreestanding;-fno-pie;-fno-stack-protector;-fno-builtin;-fno-asynchronous-unwind-tables;-O2>
    $<$<COMPILE_LANGUAGE:ASM_NASM>:-I${CMAKE_SOURCE_DIR}/>)
target_include_directories(user_options INTERFACE "${CMAKE_SOURCE_DIR}/code")

add_library(fibonacci_objects OBJECT
    code/user/apps/start.asm code/user/apps/fibonacci.c code/user/lib/stdio.c
    code/user/lib/unistd.c code/user/lib/threads.c code/user/lib/malloc.c)
target_link_libraries(fibonacci_objects PRIVATE user_options)

set(MINUX_USER_BIN "${MINUX_BIN_DIR}/user/fibonacci.bin")
set(MINUX_USER_ELF "${MINUX_BIN_DIR}/user/fibonacci.elf")
add_custom_command(
    OUTPUT "${MINUX_USER_BIN}"
    BYPRODUCTS "${MINUX_USER_ELF}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_BIN_DIR}/user"
    COMMAND "${MINUX_LD}" -m elf_i386 -T "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
            -o "${MINUX_USER_ELF}" $<TARGET_OBJECTS:fibonacci_objects>
    COMMAND "${MINUX_OBJCOPY}" -O binary "${MINUX_USER_ELF}" "${MINUX_USER_BIN}"
    DEPENDS fibonacci_objects $<TARGET_OBJECTS:fibonacci_objects>
            "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
    COMMAND_EXPAND_LISTS
    VERBATIM)
add_library(terminal_objects OBJECT
    code/user/apps/start.asm code/user/apps/terminal.c code/user/lib/stdio.c
    code/user/lib/unistd.c code/user/lib/threads.c code/user/lib/malloc.c)
target_link_libraries(terminal_objects PRIVATE user_options)

set(MINUX_TERMINAL_BIN "${MINUX_BIN_DIR}/user/terminal.bin")
set(MINUX_TERMINAL_ELF "${MINUX_BIN_DIR}/user/terminal.elf")
add_custom_command(
    OUTPUT "${MINUX_TERMINAL_BIN}"
    BYPRODUCTS "${MINUX_TERMINAL_ELF}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_BIN_DIR}/user"
    COMMAND "${MINUX_LD}" -m elf_i386 -T "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
            -o "${MINUX_TERMINAL_ELF}" $<TARGET_OBJECTS:terminal_objects>
    COMMAND "${MINUX_OBJCOPY}" -O binary "${MINUX_TERMINAL_ELF}" "${MINUX_TERMINAL_BIN}"
    DEPENDS terminal_objects $<TARGET_OBJECTS:terminal_objects>
            "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
    COMMAND_EXPAND_LISTS
    VERBATIM)
add_custom_target(user-apps DEPENDS "${MINUX_USER_BIN}" "${MINUX_TERMINAL_BIN}")
