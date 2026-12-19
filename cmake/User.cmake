# 用户程序和测试程序共用的 32 位裸机编译参数。
add_library(user_options INTERFACE)
target_compile_options(user_options INTERFACE
    $<$<COMPILE_LANGUAGE:C,CXX>:-m32;-ffreestanding;-fno-pie;-fno-stack-protector;-fno-builtin;-fno-asynchronous-unwind-tables;-O2>
    $<$<COMPILE_LANGUAGE:ASM_NASM>:-I${CMAKE_SOURCE_DIR}/>)
target_include_directories(user_options INTERFACE "${CMAKE_SOURCE_DIR}/code")

add_library(fibonacci_objects OBJECT
    code/user/apps/start.asm code/user/apps/fibonacci.c code/user/lib/stdio.c
    code/user/lib/unistd.c code/user/lib/threads.c code/user/lib/malloc.c
    code/user/lib/environment.c)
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
add_library(shell_objects OBJECT
    code/user/apps/start.asm code/user/apps/shell/shell.c code/user/lib/stdio.c
    code/user/lib/unistd.c code/user/lib/threads.c code/user/lib/malloc.c
    code/user/lib/environment.c)
target_link_libraries(shell_objects PRIVATE user_options)

set(MINUX_SHELL_BIN "${MINUX_BIN_DIR}/user/shell.bin")
set(MINUX_SHELL_ELF "${MINUX_BIN_DIR}/user/shell.elf")
add_custom_command(
    OUTPUT "${MINUX_SHELL_BIN}"
    BYPRODUCTS "${MINUX_SHELL_ELF}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_BIN_DIR}/user"
    COMMAND "${MINUX_LD}" -m elf_i386 -T "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
            -o "${MINUX_SHELL_ELF}" $<TARGET_OBJECTS:shell_objects>
    COMMAND "${MINUX_OBJCOPY}" -O binary "${MINUX_SHELL_ELF}" "${MINUX_SHELL_BIN}"
    DEPENDS shell_objects $<TARGET_OBJECTS:shell_objects>
            "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
    COMMAND_EXPAND_LISTS
    VERBATIM)
# 启动程序等待终端回车，再执行 Shell。
add_library(launcher_objects OBJECT
    code/user/apps/start.asm code/user/apps/launcher.c
    code/user/lib/unistd.c code/user/lib/threads.c code/user/lib/environment.c)
target_link_libraries(launcher_objects PRIVATE user_options)

set(MINUX_LAUNCHER_BIN "${MINUX_BIN_DIR}/user/launcher.bin")
set(MINUX_LAUNCHER_ELF "${MINUX_BIN_DIR}/user/launcher.elf")
add_custom_command(
    OUTPUT "${MINUX_LAUNCHER_BIN}"
    BYPRODUCTS "${MINUX_LAUNCHER_ELF}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_BIN_DIR}/user"
    COMMAND "${MINUX_LD}" -m elf_i386 -T "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
            -o "${MINUX_LAUNCHER_ELF}" $<TARGET_OBJECTS:launcher_objects>
    COMMAND "${MINUX_OBJCOPY}" -O binary "${MINUX_LAUNCHER_ELF}" "${MINUX_LAUNCHER_BIN}"
    DEPENDS launcher_objects $<TARGET_OBJECTS:launcher_objects>
            "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
    COMMAND_EXPAND_LISTS
    VERBATIM)
add_library(ls_objects OBJECT
    code/user/apps/start.asm code/user/apps/ls/ls.c code/user/lib/dirent.c
    code/user/lib/stdio.c code/user/lib/unistd.c code/user/lib/malloc.c
    code/user/lib/environment.c)
target_link_libraries(ls_objects PRIVATE user_options)

set(MINUX_LS_BIN "${MINUX_BIN_DIR}/user/ls.bin")
set(MINUX_LS_ELF "${MINUX_BIN_DIR}/user/ls.elf")
add_custom_command(
    OUTPUT "${MINUX_LS_BIN}"
    BYPRODUCTS "${MINUX_LS_ELF}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_BIN_DIR}/user"
    COMMAND "${MINUX_LD}" -m elf_i386 -T "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
            -o "${MINUX_LS_ELF}" $<TARGET_OBJECTS:ls_objects>
    COMMAND "${MINUX_OBJCOPY}" -O binary "${MINUX_LS_ELF}" "${MINUX_LS_BIN}"
    DEPENDS ls_objects $<TARGET_OBJECTS:ls_objects>
            "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld"
    COMMAND_EXPAND_LISTS
    VERBATIM)
add_custom_target(user-apps DEPENDS "${MINUX_USER_BIN}" "${MINUX_SHELL_BIN}"
    "${MINUX_LAUNCHER_BIN}" "${MINUX_LS_BIN}")
