cmake_minimum_required(VERSION 3.20)
set(CMAKE_ASM_NASM_OBJECT_FORMAT elf32)
project(minux C CXX ASM_NASM)

# 语言标准全局配置，裸机编译参数由各目标设置。
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)

# 每个模块负责一种产物，按依赖顺序加载即可。
include("${CMAKE_SOURCE_DIR}/cmake/MinuxConfig.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/Kernel.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/Boot.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/HostTools.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/User.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/Test.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/FileSystem.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/Help.cmake")

# 默认目标只编译程序，不自动覆盖用户指定的磁盘镜像。
add_custom_target(minux_default ALL DEPENDS mbr loader kernel tools test-progs user-apps)
