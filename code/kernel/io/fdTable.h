#pragma once

#include <stdint.h>

#include "kernel/base.h"
#include "file.h"
#include "io.h"

#define MI_PROCESS_MAX_FD 16
#define MI_STDIN_FD 0
#define MI_STDOUT_FD 1

class ProcessFileTable {
public:
    /* 清空文件描述符表。 */
    void initialize();
    /* 在指定描述符位置安装文件对象。 */
    int install(uint32_t fd, File* file);
    /* 查询文件描述符对应的文件对象。 */
    File* get(uint32_t fd) const;
    /* 查找最小的空闲描述符。 */
    int available() const;
    /* 关闭指定描述符。 */
    int close(uint32_t fd);

    /**
     * @brief 复制父进程的文件描述符表。
     * @param parent 父进程文件描述符表。
     */
    void inherit(const ProcessFileTable& parent);
    /* 释放表中所有文件对象引用。 */
    void release();

private:
    File* entries_[MI_PROCESS_MAX_FD];
};

/**
 * @brief 通过进程文件描述符读取数据。
 * @param table 进程文件描述符表。
 * @param fd 文件描述符。
 * @param buffer 数据缓冲区。
 * @param size 缓冲区长度。
 * @return 成功读取的字节数，失败返回 -1。
 */
extern "C" int miCoreFileRead(void* table, int fd, void* buffer,
                               uint32_t size);

/**
 * @brief 通过进程文件描述符写入数据。
 * @param table 进程文件描述符表。
 * @param fd 文件描述符。
 * @param buffer 数据缓冲区。
 * @param size 缓冲区长度。
 * @return 成功写入的字节数，失败返回 -1。
 */
extern "C" int miCoreFileWrite(void* table, int fd, const void* buffer,
                                uint32_t size);

/**
 * @brief 处理用户态 write 系统调用。
 * @param fd 文件描述符。
 * @param buffer 用户数据缓冲区。
 * @param size 数据长度。
 * @return 成功写入的字节数，失败返回 -1。
 */
extern "C" int kernel_write(int fd, const void* buffer, uint32_t size);
