# 宿主机工具运行在 Linux 上，使用普通 gcc；它们共享文件系统实现代码。
set(MINUX_FS_C ${MINUX_KERNEL_FS_C})
set(MINUX_HOST_SUPPORT
    "${CMAKE_SOURCE_DIR}/host/fsSys.c"
    "${CMAKE_SOURCE_DIR}/host/copyFs.c")

function(minux_host_tool name source)
    add_executable("${name}" "${source}" ${MINUX_FS_C} ${MINUX_HOST_SUPPORT})
    set_target_properties("${name}" PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${MINUX_BIN_DIR}")
    target_compile_options("${name}" PRIVATE -O2 -Wall -D_FILE_OFFSET_BITS=64)
    target_include_directories("${name}" PRIVATE
        "${CMAKE_SOURCE_DIR}/code"
        "${CMAKE_SOURCE_DIR}/host")
endfunction()

minux_host_tool(mkfs "${CMAKE_SOURCE_DIR}/host/mkfs.c")
minux_host_tool(fsinstall "${CMAKE_SOURCE_DIR}/host/fsinstall.c")
minux_host_tool(fshell "${CMAKE_SOURCE_DIR}/host/fshell.c")
add_custom_target(tools DEPENDS mkfs fsinstall fshell)
