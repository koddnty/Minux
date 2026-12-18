#include "console.h"
#include "tty.h"

static volatile uint16_t* const video_memory = (volatile uint16_t*)0xB8000;
static const uint16_t blank_cell = ' ' | (0x07 << 8);
static Console console0;
static Console* active_console;

static void consoleKeyEventHandler(KeyEvent event) {
    if (active_console) active_console->handleKeyEvent(event);
}

static void writeCrt(uint8_t reg, uint8_t value) {
    asm volatile("outb %0, %w1" : : "a"(reg), "Nd"((uint16_t)0x3d4));
    asm volatile("outb %0, %w1" : : "a"(value), "Nd"((uint16_t)0x3d5));
}

void Console::updateCursor() {
    if (!active_) return;
    uint16_t position;
    if (!focused_tty_ || !focused_tty_->viewCursor(&position)) {
        writeCrt(0x0a, 0x20);
        return;
    }
    writeCrt(0x0a, 0x0e);
    writeCrt(0x0f, (uint8_t)position);
    writeCrt(0x0e, (uint8_t)(position >> 8));
}

void Console::initialize() {
    active_ = false;
    focused_tty_ = 0;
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
    render();
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

void Console::blurTty(Tty* tty) {
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    if (focused_tty_ == tty) {
        focused_tty_ = 0;
        render();
    }
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

void Console::handleKeyEvent(KeyEvent event) {
    if (focused_tty_) focused_tty_->handleKeyEvent(event);
}

void Console::renderRow(uint32_t row) {
    const uint16_t* cells = focused_tty_ ? focused_tty_->viewRow(row) : 0;
    for (uint32_t col = 0; col < MI_CONSOLE_COLUMNS; col++) {
        video_memory[row * MI_CONSOLE_COLUMNS + col] = cells ? cells[col] : blank_cell;
    }
}

void Console::render() {
    if (!active_) return;
    for (uint32_t row = 0; row < MI_CONSOLE_ROWS; row++) renderRow(row);
    updateCursor();
}

void Console::refresh(Tty* tty) {
    if (active_ && focused_tty_ == tty) render();
}

void Console::refreshRow(Tty* tty, uint32_t row) {
    if (!active_ || focused_tty_ != tty) return;
    if (row < MI_CONSOLE_ROWS) renderRow(row);
    updateCursor();
}

extern "C" int miConsoleInitialize(void) {
    console0.initialize();
    return 0;
}

Console* miCoreGetConsole0(void) {
    return &console0;
}
