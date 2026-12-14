# 检查 loader 可读取的内核大小上限。
if(NOT EXISTS "${kernel}")
    message(FATAL_ERROR "内核产物不存在: ${kernel}")
endif()
file(SIZE "${kernel}" actual)
if(actual GREATER limit)
    message(FATAL_ERROR "内核大小 ${actual} 超过上限 ${limit} 字节")
endif()
message(STATUS "内核大小: ${actual} / ${limit} 字节")
