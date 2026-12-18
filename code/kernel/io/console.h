#pragma once

#include <stdint.h>
#include "kernel/input/inputEvent.h"

class Tty;

#define MI_CONSOLE_COLUMNS 80
#define MI_CONSOLE_ROWS 25

class Console {
public:
    /* 初始化显示设备。 */
    void initialize();
    /* 切换物理显示和键盘输入。 */
    void activate();
    /* 设置焦点 TTY。 */
    void focusTty(Tty* tty);
    /* 释放焦点。 */
    void blurTty(Tty* tty);
    /* 将按键交给焦点 TTY。 */
    void handleKeyEvent(KeyEvent event);
    /* 刷新指定 TTY 的可见区域。 */
    void refresh(Tty* tty);
    /* 刷新默认 TTY 的当前光标行。 */
    void refreshRow(Tty* tty, uint32_t row);

private:
    void render();
    void renderRow(uint32_t row);
    void updateCursor();

    bool active_;
    Tty* focused_tty_;
};

/* 初始化默认 Console。 */
extern "C" int miConsoleInitialize(void);
/* 返回默认 Console。 */
extern "C" Console* miCoreGetConsole0(void);
