#include "console.h"
#include "tty.h"

static volatile uint8_t* const video_memory =
    (volatile uint8_t*)0xB8000;

static Console console0;
static Console* active_console;

static void consoleKeyEventHandler(KeyEvent event) {
    if (active_console) active_console->handleKeyEvent(event);
}

void Console::initialize() {
    row_ = 0;
    column_ = 0;
    active_ = false;
    focused_tty_ = 0;
    clear();
}

void Console::activate() {
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    if (active_console) active_console->active_ = false;
    active_console = this;
    active_ = true;
    miCoreSetKeyEventHandler(consoleKeyEventHandler);
    render();
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

void Console::focusTty(Tty* tty) {
    if (!tty || !tty->isBoundTo(this)) return;
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    focused_tty_ = tty;
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

void Console::blurTty(Tty* tty) {
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    if (focused_tty_ == tty) focused_tty_ = 0;
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

void Console::handleKeyEvent(KeyEvent event) {
    if (focused_tty_) focused_tty_->handleKeyEvent(event);
}

void Console::clear() {
    for (uint32_t i = 0;
         i < MI_CONSOLE_COLUMNS * MI_CONSOLE_ROWS;
         i++) {
        cells_[i] = (uint16_t)(' ' | (0x07 << 8));
    }

    row_ = 0;
    column_ = 0;
    render();
}

void Console::scroll(uint32_t count) {
    if (count == 0) {
        if (row_ < MI_CONSOLE_ROWS) {
            return;
        }

        count = row_ - MI_CONSOLE_ROWS + 1;
    }

    if (count > MI_CONSOLE_ROWS) {
        count = MI_CONSOLE_ROWS;
    }

    for (uint32_t row = 0; row < MI_CONSOLE_ROWS - count; row++) {
        for (uint32_t column = 0; column < MI_CONSOLE_COLUMNS; column++) {
            uint32_t dst = row * MI_CONSOLE_COLUMNS + column;
            uint32_t src = (row + count) * MI_CONSOLE_COLUMNS + column;
            cells_[dst] = cells_[src];
        }
    }

    for (uint32_t row = MI_CONSOLE_ROWS - count;
         row < MI_CONSOLE_ROWS;
         row++) {
        for (uint32_t column = 0; column < MI_CONSOLE_COLUMNS; column++) {
            cells_[row * MI_CONSOLE_COLUMNS + column] =
                (uint16_t)(' ' | (0x07 << 8));
        }
    }

    if (row_ >= count) {
        row_ -= count;
    } else {
        row_ = 0;
    }

    render();
}

void Console::putChar(char c) {
    if (c == '\n') {
        column_ = 0;
        row_++;
        scrollIfNeeded();
        return;
    }

    if (c == '\r') {
        column_ = 0;
        return;
    }

    uint32_t index = row_ * MI_CONSOLE_COLUMNS + column_;
    cells_[index] = (uint16_t)((uint8_t)c | (0x07 << 8));
    renderCell(index);

    column_++;
    if (column_ >= MI_CONSOLE_COLUMNS) {
        column_ = 0;
        row_++;
        scrollIfNeeded();
    }
}

int Console::write(const void* buffer, uint32_t size) {
    if (buffer == 0) {
        return -1;
    }

    const char* text = (const char*)buffer;
    for (uint32_t i = 0; i < size; i++) {
        putChar(text[i]);
    }

    return (int)size;
}

void Console::render() {
    if (!active_) {
        return;
    }

    for (uint32_t i = 0;
         i < MI_CONSOLE_COLUMNS * MI_CONSOLE_ROWS;
         i++) {
        renderCell(i);
    }
}

void Console::renderCell(uint32_t index) {
    if (!active_) {
        return;
    }

    video_memory[index * 2] = (uint8_t)(cells_[index] & 0xFF);
    video_memory[index * 2 + 1] = (uint8_t)(cells_[index] >> 8);
}

void Console::scrollIfNeeded() {
    scroll(0);
}

extern "C" int miConsoleInitialize(void) {
    console0.initialize();
    return 0;
}

extern "C" void miConsoleScroll(uint32_t count) {
    console0.scroll(count);
}

extern "C" void miConsoleClear(void) {
    console0.clear();
}

extern "C" void miConsolePutChar(char c) {
    console0.putChar(c);
}

Console* miCoreGetConsole0(void) {
    return &console0;
}
