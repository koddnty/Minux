add_library(hellominux_objects OBJECT
    test/hellominux.asm test/hellominux.c
    code/user/lib/stdio.c code/user/lib/unistd.c code/user/lib/threads.c
    code/user/lib/malloc.c code/user/lib/environment.c)
target_link_libraries(hellominux_objects PRIVATE user_options)
target_compile_options(hellominux_objects PRIVATE $<$<COMPILE_LANGUAGE:C>:-Wall>)

set(MINUX_TEST_BIN "${MINUX_TEST_BIN_DIR}/hellominux.bin")
set(MINUX_TEST_ELF "${MINUX_TEST_BIN_DIR}/hellominux.elf")
add_custom_command(
    OUTPUT "${MINUX_TEST_BIN}"
    BYPRODUCTS "${MINUX_TEST_ELF}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MINUX_TEST_BIN_DIR}"
    COMMAND "${MINUX_LD}" -m elf_i386 -T "${CMAKE_SOURCE_DIR}/test/test.ld"
            -o "${MINUX_TEST_ELF}" $<TARGET_OBJECTS:hellominux_objects>
    COMMAND "${MINUX_OBJCOPY}" -O binary "${MINUX_TEST_ELF}" "${MINUX_TEST_BIN}"
    DEPENDS hellominux_objects $<TARGET_OBJECTS:hellominux_objects>
            "${CMAKE_SOURCE_DIR}/test/test.ld"
    COMMAND_EXPAND_LISTS
    VERBATIM)
add_custom_target(test-progs DEPENDS "${MINUX_TEST_BIN}")
add_custom_target(test DEPENDS test-progs)

# 检查入口地址和裸二进制格式。
add_custom_target(check-entry
    COMMAND "${CMAKE_COMMAND}" -Delf=${MINUX_TEST_ELF}
            -Dbinary=${MINUX_TEST_BIN}
            -P "${CMAKE_SOURCE_DIR}/cmake/check_entry.cmake"
    DEPENDS test-progs
    VERBATIM)
