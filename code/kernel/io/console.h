#pragma once

#include <stdint.h>
#include "kernel/input/inputEvent.h"

class Tty;

#define MI_CONSOLE_COLUMNS 80
#define MI_CONSOLE_ROWS 25

class Console {
public:
    /* 初始化虚拟屏幕并显示空白内容。 */
    void initialize();
    /* 切换物理显示和键盘输入到此 Console。 */
    void activate();
    /* 设置此 Console 内的焦点 TTY。 */
    void focusTty(Tty* tty);
    /* 仅当 tty 为当前焦点时释放焦点。 */
    void blurTty(Tty* tty);
    /* 将按键交给焦点 TTY。 */
    void handleKeyEvent(KeyEvent event);
    /* 清空虚拟屏幕。 */
    void clear();

    /**
     * @brief 向上滚动虚拟屏幕内容。
     * @param count 要滚动的行数，0 表示按当前光标位置自动计算。
     */
    void scroll(uint32_t count);
    /* 向虚拟屏幕写入一个字符。 */
    void putChar(char c);

    /**
     * @brief 向虚拟屏幕写入一段字符流。
     * @param buffer 字符串缓冲区。
     * @param size 缓冲区长度。
     * @return 成功写入的字节数，失败返回 -1。
     */
    int write(const void* buffer, uint32_t size);

private:
    void render();
    void renderCell(uint32_t index);
    void scrollIfNeeded();

    uint16_t cells_[MI_CONSOLE_COLUMNS * MI_CONSOLE_ROWS];
    uint32_t row_;
    uint32_t column_;
    bool active_;
    Tty* focused_tty_;
};

/* 初始化默认 Console。 */
extern "C" int miConsoleInitialize(void);
/* 访问默认 Console 的 C 接口。 */
extern "C" void miConsoleScroll(uint32_t count);
extern "C" void miConsoleClear(void);
extern "C" void miConsolePutChar(char c);
/* 返回默认 Console。 */
extern "C" Console* miCoreGetConsole0(void);
