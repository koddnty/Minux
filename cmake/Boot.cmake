# BIOS 引导链是两个 raw binary，不能使用普通 CMake 链接目标。
add_custom_command(
    OUTPUT "${MINUX_BIN_DIR}/MBR.bin"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_BIN_DIR}"
    COMMAND "${MINUX_NASM}" -f bin "${CMAKE_SOURCE_DIR}/code/boot/MBR.asm"
            -o "${MINUX_BIN_DIR}/MBR.bin"
    DEPENDS "${CMAKE_SOURCE_DIR}/code/boot/MBR.asm"
    VERBATIM)
add_custom_target(mbr DEPENDS "${MINUX_BIN_DIR}/MBR.bin")

add_custom_command(
    OUTPUT "${MINUX_BIN_DIR}/loader.bin"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_BIN_DIR}"
    COMMAND "${MINUX_NASM}" -f bin "-I${CMAKE_SOURCE_DIR}/"
            "${CMAKE_SOURCE_DIR}/code/boot/loader.asm"
            -o "${MINUX_BIN_DIR}/loader.bin"
    DEPENDS "${CMAKE_SOURCE_DIR}/code/boot/loader.asm"
    VERBATIM)
add_custom_target(loader DEPENDS "${MINUX_BIN_DIR}/loader.bin")
