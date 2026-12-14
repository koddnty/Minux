# 这个模块集中放路径、工具和各类编译参数，其他模块只使用这里的变量。
set(MINUX_BIN_DIR "${CMAKE_BINARY_DIR}/bin")
set(MINUX_TEST_BIN_DIR "${CMAKE_BINARY_DIR}/test/bin")
set(MINUX_STAGING_DIR "${CMAKE_BINARY_DIR}/image-root")

# IMAGE 可以在配置时覆盖，例如 -DIMAGE=/tmp/minux.img。
set(IMAGE "${CMAKE_SOURCE_DIR}/../nvme0virtual" CACHE FILEPATH "磁盘镜像路径")
# 清掉旧版构建系统留下的 QEMU 缓存项，避免配置界面继续显示它。
unset(QEMU CACHE)
unset(MINUX_QEMU CACHE)
get_filename_component(MINUX_IMAGE "${IMAGE}" ABSOLUTE BASE_DIR "${CMAKE_SOURCE_DIR}")

# 构建裸机系统需要 nasm、ld、objcopy 和 dd；缺少时配置阶段直接报错。
find_program(MINUX_NASM nasm REQUIRED)
find_program(MINUX_LD ld REQUIRED)
find_program(MINUX_OBJCOPY objcopy REQUIRED)
find_program(MINUX_DD dd REQUIRED)

# CONFIGURE_DEPENDS 让新增源文件后，CMake 自动重新扫描这些目录。
file(GLOB_RECURSE MINUX_KERNEL_C CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/code/kernel/*.c")
file(GLOB_RECURSE MINUX_KERNEL_CPP CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/code/kernel/*.cpp")
file(GLOB_RECURSE MINUX_KERNEL_ASM CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/code/kernel/*.asm")
file(GLOB_RECURSE MINUX_KERNEL_FS_C CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/code/minFs/*.c")
set(MINUX_KERNEL_FS_ASM "${CMAKE_SOURCE_DIR}/code/minFs/readSector.asm")
set(MINUX_KERNEL_SUPPORT_C "${CMAKE_SOURCE_DIR}/code/tools/cstring.c")
file(GLOB_RECURSE MINUX_KERNEL_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/code/kernel/*.h"
    "${CMAKE_SOURCE_DIR}/code/kernel/*.inc"
    "${CMAKE_SOURCE_DIR}/code/minFs/*.h"
    "${CMAKE_SOURCE_DIR}/code/tools/*.h")

# 内核头文件可能位于多个子目录，统一生成 -I 和 NASM 的 -I 参数。
set(MINUX_KERNEL_INCLUDE_DIRS
    "${CMAKE_SOURCE_DIR}/code"
    "${CMAKE_SOURCE_DIR}/code/tools")
file(GLOB_RECURSE MINUX_KERNEL_INCLUDE_DIRS_EXTRA LIST_DIRECTORIES true
    "${CMAKE_SOURCE_DIR}/code/kernel/*")
foreach(directory IN LISTS MINUX_KERNEL_INCLUDE_DIRS_EXTRA)
    if(IS_DIRECTORY "${directory}")
        list(APPEND MINUX_KERNEL_INCLUDE_DIRS "${directory}")
    endif()
endforeach()
list(REMOVE_DUPLICATES MINUX_KERNEL_INCLUDE_DIRS)

# 内核、用户程序和测试程序都不依赖宿主机 libc。
set(MINUX_KERNEL_C_FLAGS
    -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin
    -fno-asynchronous-unwind-tables)
foreach(directory IN LISTS MINUX_KERNEL_INCLUDE_DIRS)
    list(APPEND MINUX_KERNEL_C_FLAGS "-I${directory}")
endforeach()
set(MINUX_KERNEL_CPP_FLAGS
    ${MINUX_KERNEL_C_FLAGS}
    -fno-exceptions -fno-rtti -fno-use-cxa-atexit
    -fno-threadsafe-statics)
set(MINUX_NASM_INCLUDE_FLAGS)
foreach(directory IN LISTS MINUX_KERNEL_INCLUDE_DIRS)
    list(APPEND MINUX_NASM_INCLUDE_FLAGS "-I${directory}/")
endforeach()
