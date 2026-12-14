cmake_minimum_required(VERSION 3.20)
project(minux C CXX ASM_NASM)

# 这些选项只描述语言标准；内核的 freestanding 参数在 Kernel.cmake 中配置。
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_ASM_NASM_OBJECT_FORMAT elf32)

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
