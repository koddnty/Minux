#pragma once

#include <stdint.h>
#include "console.h"
#include "file.h"
#include "kernel/input/inputEvent.h"
#include "kernel/sched/scheduler.h"

#define MI_TTY_HISTORY_ROWS 256
#define MI_TTY_INPUT_CAPACITY 256

class Tty {
public:
    constexpr Tty() : console_(0), history_(0), first_(0), rows_(0), row_(0),
                      column_(0), view_(0), input_(0), head_(0), tail_(0), committed_(0),
                      read_waiters_{-1, -1}, foreground_pgid_(-1), echo_(false) {}

    /**
     * @brief 分配 TTY 输出历史并绑定 Console。
     * @param console 显示设备。
     * @return 成功返回 0，失败返回 -1。
     */
    int initialize(Console* console);
    /* 释放 TTY 缓冲区。 */
    void destroy();

    /* 进程读写接口 */
    /* 无输入时阻塞当前进程。 */
    int read(void* buffer, uint32_t size);
    /**
     * @brief 写入输出历史。
     * @param buffer 字符缓冲区。
     * @param size 字节数。
     * @return 写入字节数，失败返回 -1。
     */
    int write(const void* buffer, uint32_t size);

    /* 键盘输入接口 */
    /* 处理键盘事件。 */
    void handleKeyEvent(KeyEvent event);
    /* 写入键盘字符。 */
    void input(char c);

    /* Console 接口 */
    /* 检查 Console 绑定。 */
    bool isBoundTo(const Console* console) const;
    /* 获取键盘焦点。 */
    void focus();
    /* 释放键盘焦点。 */
    void blur();
    /* 向上翻正数行，向下翻负数行。 */
    void page(int32_t lines);
    /* 获取可见行，空行返回空指针。 */
    const uint16_t* viewRow(uint32_t row) const;
    /* 获取可见光标的位置。 */
    bool viewCursor(uint16_t* position) const;

    /* 终端控制接口 */
    /* 设置前台进程组，返回原组号。 */
    pid_t setForeground(pid_t pgid);
    pid_t getForeground() const { return foreground_pgid_; }
    /* 设置输入回显。 */
    void setEcho(bool enabled);
    /* 清空输出历史。 */
    void clear();

private:
    uint16_t* rowAt(uint32_t row) const;
    uint32_t bottom() const;
    void nextRow();
    void putChar(char c);

    Console* console_;
    uint16_t* history_;
    uint32_t first_;
    uint32_t rows_;
    uint32_t row_;
    uint32_t column_;
    uint32_t view_;
    char* input_;
    uint32_t head_;
    uint32_t tail_;
    uint32_t committed_;  // 已提交输入的结束位置
    SchedulerWaitQueue read_waiters_;
    pid_t foreground_pgid_;
    bool echo_;
};

class TtyFile : public File {
public:
    /* 创建指向 TTY 的文件对象。 */
    explicit TtyFile(Tty* tty);
    /* 转发读取操作。 */
    int read(void* buffer, uint32_t size) override;
    /* 转发写入操作。 */
    int write(const void* buffer, uint32_t size) override;

private:
    Tty* tty_;
};
