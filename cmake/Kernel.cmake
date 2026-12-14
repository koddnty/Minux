# 内核对象不能按普通程序链接，需要手动调用 nasm、gcc/g++、ld 和 objcopy。
function(minux_kernel_object output source language)
    get_filename_component(output_directory "${output}" DIRECTORY)

    # 每个源文件对应一个对象文件，并依赖所有内核头文件。
    if(language STREQUAL "ASM")
        add_custom_command(
            OUTPUT "${output}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_directory}"
            COMMAND "${MINUX_NASM}" -f elf32 ${MINUX_NASM_INCLUDE_FLAGS}
                    "${source}" -o "${output}"
            DEPENDS "${source}" ${MINUX_KERNEL_HEADERS}
            VERBATIM)
    elseif(language STREQUAL "CPP")
        add_custom_command(
            OUTPUT "${output}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_directory}"
            COMMAND "${CMAKE_CXX_COMPILER}" ${MINUX_KERNEL_CPP_FLAGS}
                    -c "${source}" -o "${output}"
            DEPENDS "${source}" ${MINUX_KERNEL_HEADERS}
            VERBATIM)
    else()
        add_custom_command(
            OUTPUT "${output}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_directory}"
            COMMAND "${CMAKE_C_COMPILER}" ${MINUX_KERNEL_C_FLAGS}
                    -c "${source}" -o "${output}"
            DEPENDS "${source}" ${MINUX_KERNEL_HEADERS}
            VERBATIM)
    endif()
endfunction()

set(MINUX_KERNEL_OBJECTS)

# 按源文件所在目录生成对象文件，避免同名文件互相覆盖。
foreach(source IN LISTS MINUX_KERNEL_ASM)
    file(RELATIVE_PATH relative "${CMAKE_SOURCE_DIR}/code/kernel" "${source}")
    set(output "${MINUX_BIN_DIR}/kernel/${relative}.o")
    minux_kernel_object("${output}" "${source}" ASM)
    list(APPEND MINUX_KERNEL_OBJECTS "${output}")
endforeach()
foreach(source IN LISTS MINUX_KERNEL_CPP)
    file(RELATIVE_PATH relative "${CMAKE_SOURCE_DIR}/code/kernel" "${source}")
    set(output "${MINUX_BIN_DIR}/kernel/${relative}.o")
    minux_kernel_object("${output}" "${source}" CPP)
    list(APPEND MINUX_KERNEL_OBJECTS "${output}")
endforeach()
foreach(source IN LISTS MINUX_KERNEL_C)
    file(RELATIVE_PATH relative "${CMAKE_SOURCE_DIR}/code/kernel" "${source}")
    set(output "${MINUX_BIN_DIR}/kernel/${relative}.o")
    minux_kernel_object("${output}" "${source}" C)
    list(APPEND MINUX_KERNEL_OBJECTS "${output}")
endforeach()
foreach(source IN LISTS MINUX_KERNEL_FS_C)
    file(RELATIVE_PATH relative "${CMAKE_SOURCE_DIR}/code/minFs" "${source}")
    set(output "${MINUX_BIN_DIR}/kernel/minFs/${relative}.o")
    minux_kernel_object("${output}" "${source}" C)
    list(APPEND MINUX_KERNEL_OBJECTS "${output}")
endforeach()

# readSector.asm 和 cstring.c 是内核额外使用的底层支持文件。
minux_kernel_object("${MINUX_BIN_DIR}/kernel/minFs/readSector.asm.o"
    "${MINUX_KERNEL_FS_ASM}" ASM)
list(APPEND MINUX_KERNEL_OBJECTS "${MINUX_BIN_DIR}/kernel/minFs/readSector.asm.o")
minux_kernel_object("${MINUX_BIN_DIR}/kernel/tools/cstring.c.o"
    "${MINUX_KERNEL_SUPPORT_C}" C)
list(APPEND MINUX_KERNEL_OBJECTS "${MINUX_BIN_DIR}/kernel/tools/cstring.c.o")

set(MINUX_KERNEL_ELF "${MINUX_BIN_DIR}/kernel.elf")
set(MINUX_KERNEL_BIN "${MINUX_BIN_DIR}/kernel.bin")

# 先链接 ELF，再转成 loader 能直接读取的裸二进制，并检查大小上限。
add_custom_command(
    OUTPUT "${MINUX_KERNEL_BIN}"
    COMMAND "${MINUX_LD}" -m elf_i386 -T
            "${CMAKE_SOURCE_DIR}/code/kernel/kernel.ld"
            -o "${MINUX_KERNEL_ELF}" ${MINUX_KERNEL_OBJECTS}
    COMMAND "${MINUX_OBJCOPY}" -O binary "${MINUX_KERNEL_ELF}"
            "${MINUX_KERNEL_BIN}"
    COMMAND "${CMAKE_COMMAND}" -Dkernel=${MINUX_KERNEL_BIN}
            -Dlimit=32768 -P "${CMAKE_SOURCE_DIR}/cmake/check_size.cmake"
    DEPENDS ${MINUX_KERNEL_OBJECTS} "${CMAKE_SOURCE_DIR}/code/kernel/kernel.ld"
    VERBATIM)
add_custom_target(kernel DEPENDS "${MINUX_KERNEL_BIN}")
