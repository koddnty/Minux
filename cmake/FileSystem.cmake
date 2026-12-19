# 先复制静态 image-root，再把本次构建的内核和程序覆盖进去。
add_custom_target(fs-staging
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${MINUX_STAGING_DIR}"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_SOURCE_DIR}/image-root" "${MINUX_STAGING_DIR}"
    # Git 忽略规则只用于宿主机。
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${MINUX_STAGING_DIR}/.gitignore"
    COMMAND "${CMAKE_COMMAND}" -E make_directory
            "${MINUX_STAGING_DIR}/root/kernel"
            "${MINUX_STAGING_DIR}/test"
            "${MINUX_STAGING_DIR}/apps/shell"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${MINUX_KERNEL_BIN}"
            "${MINUX_STAGING_DIR}/root/kernel/kernel"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${MINUX_TEST_BIN}"
            "${MINUX_STAGING_DIR}/test/hellominux"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${MINUX_USER_BIN}"
            "${MINUX_STAGING_DIR}/apps/fibonacci"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${MINUX_SHELL_BIN}"
            "${MINUX_STAGING_DIR}/apps/shell/shell"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${MINUX_LAUNCHER_BIN}"
            "${MINUX_STAGING_DIR}/apps/launcher"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${MINUX_LS_BIN}"
            "${MINUX_STAGING_DIR}/apps/ls"
    DEPENDS kernel test-progs user-apps
    VERBATIM)

# 只格式化并安装文件系统，不改写 MBR、loader 和 kernel 区域。
add_custom_target(fs
    COMMAND "$<TARGET_FILE:mkfs>" "${MINUX_IMAGE}"
    COMMAND "$<TARGET_FILE:fsinstall>" "${MINUX_IMAGE}" "${MINUX_STAGING_DIR}"
    DEPENDS mkfs fsinstall fs-staging
    VERBATIM)

set(MINUX_SECTOR_LOADER 3)
set(MINUX_SECTOR_KERNEL 32)
set(MINUX_IMAGE_MB 128)

# 完整镜像按固定扇区写入引导链和内核，再格式化并安装文件。
# 这是显式构建目标，每次调用都会重写目标镜像，避免使用旧镜像。
add_custom_target(build
    COMMAND "${MINUX_DD}" if=/dev/zero of=${MINUX_IMAGE}
            bs=1M count=${MINUX_IMAGE_MB} status=none
    COMMAND "${MINUX_DD}" if=${MINUX_BIN_DIR}/MBR.bin
            of=${MINUX_IMAGE} bs=512 seek=0 count=1 conv=notrunc status=none
    COMMAND "${MINUX_DD}" if=${MINUX_BIN_DIR}/loader.bin
            of=${MINUX_IMAGE} bs=512 seek=${MINUX_SECTOR_LOADER}
            conv=notrunc status=none
    COMMAND "${MINUX_DD}" if=${MINUX_KERNEL_BIN}
            of=${MINUX_IMAGE} bs=512 seek=${MINUX_SECTOR_KERNEL}
            conv=notrunc status=none
    COMMAND "$<TARGET_FILE:mkfs>" "${MINUX_IMAGE}"
    COMMAND "$<TARGET_FILE:fsinstall>" "${MINUX_IMAGE}" "${MINUX_STAGING_DIR}"
    DEPENDS mbr loader kernel mkfs fsinstall fs-staging
    VERBATIM)
