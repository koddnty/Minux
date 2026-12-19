# OBJECT 库让 CMake 和 IDE 管理每个源文件的编译参数。
add_library(kernel_objects OBJECT
    ${MINUX_KERNEL_ASM} ${MINUX_KERNEL_CPP} ${MINUX_KERNEL_C}
    ${MINUX_KERNEL_FS_C} "${MINUX_KERNEL_FS_ASM}" "${MINUX_KERNEL_SUPPORT_C}")
target_compile_definitions(kernel_objects PRIVATE MINUX_KERNEL_FS)
target_include_directories(kernel_objects PRIVATE ${MINUX_KERNEL_INCLUDE_DIRS})
target_compile_options(kernel_objects PRIVATE
    $<$<COMPILE_LANGUAGE:C,CXX>:-m32;-ffreestanding;-fno-pie;-fno-stack-protector;-fno-builtin;-fno-asynchronous-unwind-tables>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fno-use-cxa-atexit;-fno-threadsafe-statics>
    $<$<COMPILE_LANGUAGE:ASM_NASM>:${MINUX_NASM_INCLUDE_FLAGS}>)

set(MINUX_KERNEL_ELF "${MINUX_BIN_DIR}/kernel.elf")
set(MINUX_KERNEL_BIN "${MINUX_BIN_DIR}/kernel.bin")

# 内核使用专用链接脚本，随后提取裸二进制。
add_custom_command(
    OUTPUT "${MINUX_KERNEL_BIN}"
    BYPRODUCTS "${MINUX_KERNEL_ELF}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_BIN_DIR}"
    COMMAND "${MINUX_LD}" -m elf_i386 -T "${CMAKE_SOURCE_DIR}/code/kernel/kernel.ld"
            -o "${MINUX_KERNEL_ELF}" $<TARGET_OBJECTS:kernel_objects>
    COMMAND "${MINUX_OBJCOPY}" -O binary "${MINUX_KERNEL_ELF}" "${MINUX_KERNEL_BIN}"
    COMMAND "${CMAKE_COMMAND}" -Dkernel=${MINUX_KERNEL_BIN}
            -Dlimit=49152 -P "${CMAKE_SOURCE_DIR}/cmake/check_size.cmake"
    DEPENDS kernel_objects $<TARGET_OBJECTS:kernel_objects>
            "${CMAKE_SOURCE_DIR}/code/kernel/kernel.ld"
            "${CMAKE_SOURCE_DIR}/cmake/check_size.cmake"
    COMMAND_EXPAND_LISTS
    VERBATIM)
add_custom_target(kernel DEPENDS "${MINUX_KERNEL_BIN}")
