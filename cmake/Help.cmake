# 辅助目标：查看 CMake 实际收集到的内核源文件。
add_custom_target(kernel-src
    COMMAND "${CMAKE_COMMAND}" -E echo "kernel C: ${MINUX_KERNEL_C}"
    COMMAND "${CMAKE_COMMAND}" -E echo "kernel C++: ${MINUX_KERNEL_CPP}"
    COMMAND "${CMAKE_COMMAND}" -E echo "kernel asm: ${MINUX_KERNEL_ASM}"
    COMMAND "${CMAKE_COMMAND}" -E echo "minFs: ${MINUX_KERNEL_FS_C};${MINUX_KERNEL_FS_ASM}"
    VERBATIM)

# CMake 自带 help 目标列出所有 target，这里提供 Minux 的常用命令说明。
add_custom_target(help-minux
    COMMAND "${CMAKE_COMMAND}" -E echo "cmake --build build                 编译常规目标"
    COMMAND "${CMAKE_COMMAND}" -E echo "cmake --build build --target build  构建完整磁盘镜像"
    COMMAND "${CMAKE_COMMAND}" -E echo "cmake --build build --target fs     重建文件系统"
    COMMAND "${CMAKE_COMMAND}" -E echo "cmake --build build --target check-entry  检查测试程序"
    VERBATIM)

add_custom_target(minux-help DEPENDS help-minux)
