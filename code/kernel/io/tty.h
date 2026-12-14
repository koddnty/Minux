#pragma once

#include <stdint.h>

#include "console.h"
#include "file.h"

class Tty {
public:
    /* 绑定 TTY 的输出 Console。 */
    void initialize(Console* console);
    /* 读取 TTY 输入，当前暂未接入键盘。 */
    int read(void* buffer, uint32_t size);
    /* 将字符流写入绑定的 Console。 */
    int write(const void* buffer, uint32_t size);

private:
    Console* console_;
};

class TtyFile : public File {
public:
    /* 创建一个指向 TTY 的文件对象。 */
    explicit TtyFile(Tty* tty);

    /* 转发 TTY 的读取操作。 */
    int read(void* buffer, uint32_t size) override;
    /* 转发 TTY 的写入操作。 */
    int write(const void* buffer, uint32_t size) override;

private:
    Tty* tty_;
};
