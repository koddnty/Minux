#pragma once

#include <stdint.h>

#include "console.h"
#include "file.h"
#include "kernel/input/inputEvent.h"

class Tty {
public:
    /* 绑定 TTY 的输出 Console。 */
    void initialize(Console* console);
    /* 检查 TTY 是否绑定到指定 Console。 */
    bool isBoundTo(const Console* console) const;
    /* 获取键盘输入焦点。 */
    void focus();
    /* 释放键盘输入焦点。 */
    void blur();
    /* 处理发给此 TTY 的按键事件。 */
    void handleKeyEvent(KeyEvent event);
    /* 非阻塞读取 TTY 输入。 */
    int read(void* buffer, uint32_t size);
    /* 将键盘字符加入输入缓冲区。 */
    void input(char c);
    /* 将字符流写入绑定的 Console。 */
    int write(const void* buffer, uint32_t size);

private:
    Console* console_;
    char input_[256];
    uint32_t head_;
    uint32_t tail_;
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
