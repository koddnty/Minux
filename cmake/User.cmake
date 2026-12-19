# 用户程序和测试程序共用的 32 位裸机编译参数。
add_library(user_options INTERFACE)
target_compile_options(user_options INTERFACE
    $<$<COMPILE_LANGUAGE:C,CXX>:-m32;-ffreestanding;-fno-pie;-fno-stack-protector;-fno-builtin;-fno-asynchronous-unwind-tables;-O2>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fno-use-cxa-atexit;-fno-threadsafe-statics>
    $<$<COMPILE_LANGUAGE:ASM_NASM>:-I${CMAKE_SOURCE_DIR}/>)
target_include_directories(user_options INTERFACE "${CMAKE_SOURCE_DIR}/code")

# 用户库只编译一次，各程序按需链接。
add_library(minux_libc STATIC
    code/user/lib/stdio.c
    code/user/lib/unistd.c
    code/user/lib/malloc.c
    code/user/lib/threads.c
    code/user/lib/environment.c
    code/user/lib/dirent.c
    code/user/lib/path.c)
target_link_libraries(minux_libc PRIVATE user_options)

# 构建用户程序，INSTALL_PATH 默认为 apps/<程序名>。
function(add_minux_app name source)
    cmake_parse_arguments(APP "" "INSTALL_PATH" "SOURCES" ${ARGN})
    if(NOT APP_INSTALL_PATH)
        set(APP_INSTALL_PATH "apps/${name}")
    endif()
    set(objects "${name}_objects")
    set(binary "${MINUX_BIN_DIR}/user/${name}.bin")
    set(elf "${MINUX_BIN_DIR}/user/${name}.elf")
    set(script "${CMAKE_SOURCE_DIR}/code/user/apps/user.ld")

    add_library(${objects} OBJECT
        code/user/apps/start.asm "${source}" ${APP_SOURCES})
    target_link_libraries(${objects} PRIVATE user_options)

    add_custom_command(
        OUTPUT "${binary}"
        BYPRODUCTS "${elf}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_BIN_DIR}/user"
        COMMAND "${MINUX_LD}" -m elf_i386 -T "${script}" -o "${elf}"
                $<TARGET_OBJECTS:${objects}> $<TARGET_FILE:minux_libc>
        COMMAND "${MINUX_OBJCOPY}" -O binary "${elf}" "${binary}"
        DEPENDS ${objects} $<TARGET_OBJECTS:${objects}> minux_libc "${script}"
        COMMAND_EXPAND_LISTS
        VERBATIM)
    add_custom_target(minux_app_${name} DEPENDS "${binary}")
    add_dependencies(user-apps minux_app_${name})
    set_property(GLOBAL APPEND PROPERTY MINUX_APP_NAMES "${name}")
    set_property(GLOBAL PROPERTY MINUX_APP_INSTALL_${name} "${APP_INSTALL_PATH}")
endfunction()

add_custom_target(user-apps)

add_minux_app(fibonacci code/user/apps/fibonacci.c)
add_minux_app(launcher code/user/apps/launcher.c)
add_minux_app(shell code/user/apps/shell/shell.c INSTALL_PATH apps/shell/shell)
add_minux_app(ls code/user/apps/ls/ls.c)
add_minux_app(cat code/user/apps/cat/cat.c)
add_minux_app(rm code/user/apps/rm/rm.c)
add_minux_app(df code/user/apps/df/df.c)
add_minux_app(adder code/user/demos/adder.cc)
add_minux_app(mkdir code/user/apps/mkdir/mkdir.c)
add_minux_app(touch code/user/apps/touch/touch.c)
add_minux_app(rmdir code/user/apps/rmdir/rmdir.c)
add_minux_app(cp code/user/apps/cp/cp.c)
add_minux_app(mv code/user/apps/mv/mv.c)
add_minux_app(wc code/user/apps/wc/wc.c)
add_minux_app(head code/user/apps/head/head.c)
add_minux_app(tail code/user/apps/tail/tail.c)
