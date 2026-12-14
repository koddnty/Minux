# 裸测试程序必须从固定地址开始，且不能保留 ELF 文件头。
execute_process(
    COMMAND nm "${elf}"
    OUTPUT_VARIABLE symbols
    RESULT_VARIABLE nm_result)
if(nm_result)
    message(FATAL_ERROR "无法读取测试程序符号")
endif()
string(REGEX MATCH "(^|\n)40000000[ \t]+T[ \t]+_start(\n|$)" entry "${symbols}")
if(NOT entry)
    message(FATAL_ERROR "_start 不在 0x40000000")
endif()
file(READ "${binary}" header LIMIT 4 HEX)
if(header STREQUAL "7f454c46")
    message(FATAL_ERROR "测试程序是 ELF，不是裸二进制")
endif()
message(STATUS "测试程序入口和裸二进制格式检查通过")
