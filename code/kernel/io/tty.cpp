#include "tty.h"

extern "C" {
#include "kernel/memory/kalloc.h"
}

extern "C" char miCoreTtyTranslateKey(KeyEvent event);
#include "kernel/proc/kfork.h"

void Tty::focus() {
    if (console_) console_->focusTty(this);
}

void Tty::blur() {
    if (console_) console_->blurTty(this);
}

pid_t Tty::setForeground(pid_t pgid) {
    pid_t previous = foreground_pgid_;
    foreground_pgid_ = pgid;
    miCoreSchedulerWakeAll(&read_waiters_);
    return previous;
}

void Tty::handleKeyEvent(KeyEvent event) {
    if (event.pressed && (event.modifiers & KEY_MOD_CTRL) && event.key == 0x2e) {
        miCoreSignalGroup(foreground_pgid_);
        return;
    }
    if (event.pressed && (event.modifiers & KEY_MOD_SHIFT)) {
        // 翻页逻辑
        if (event.key == 0x149) {
            page(MI_CONSOLE_ROWS);
            return;
        }
        if (event.key == 0x151) {
            page(-MI_CONSOLE_ROWS);
            return;
        }
    }
    char c = miCoreTtyTranslateKey(event);
    if (c) input(c);
}

int Tty::initialize(Console* console) {
    if (!console || history_) return -1;
    history_ = (uint16_t*)miCoreKernelAllocPage(
        MI_TTY_HISTORY_ROWS * MI_CONSOLE_COLUMNS * sizeof(uint16_t) +
        MI_TTY_INPUT_CAPACITY);
    if (!history_) return -1;
    input_ = (char*)(history_ + MI_TTY_HISTORY_ROWS * MI_CONSOLE_COLUMNS);
    console_ = console;
    head_ = 0;
    tail_ = 0;
    committed_ = 0;
    miCoreWaitQueueInitialize(&read_waiters_);
    echo_ = true;
    clear();
    return 0;
}

void Tty::destroy() {
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    if (console_) blur();
    if (history_) miCoreKernelFreePage(history_);
    history_ = 0;
    input_ = 0;
    console_ = 0;
    miCoreSchedulerWakeAll(&read_waiters_);
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

uint16_t* Tty::rowAt(uint32_t row) const {
    return history_ + ((first_ + row) % MI_TTY_HISTORY_ROWS) * MI_CONSOLE_COLUMNS;
}

uint32_t Tty::bottom() const {
    return rows_ > MI_CONSOLE_ROWS ? rows_ - MI_CONSOLE_ROWS : 0;
}

void Tty::clear() {
    if (!history_) return;
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    first_ = 0;
    rows_ = 1;
    row_ = 0;
    column_ = 0;
    view_ = 0;
    for (uint32_t i = 0; i < MI_CONSOLE_COLUMNS; i++)
        history_[i] = ' ' | (0x07 << 8);
    if (console_) console_->refresh(this);
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

void Tty::nextRow() {
    column_ = 0;
    row_++;
    if (row_ < rows_) return;
    if (rows_ == MI_TTY_HISTORY_ROWS) {
        first_ = (first_ + 1) % MI_TTY_HISTORY_ROWS;
        row_--;
        if (view_) view_--;
    } else {
        rows_++;
    }
    uint16_t* cells = rowAt(row_);
    for (uint32_t i = 0; i < MI_CONSOLE_COLUMNS; i++)
        cells[i] = ' ' | (0x07 << 8);
}

void Tty::putChar(char c) {
    if (c == '\r') {
        column_ = 0;
    } else if (c == '\n') {
        nextRow();
    } else if (c == '\b') {
        if (column_) column_--;
        else if (row_) {
            row_--;
            column_ = MI_CONSOLE_COLUMNS - 1;
        } else return;
        rowAt(row_)[column_] = ' ' | (0x07 << 8);
    } else if (c == '\t') {
        uint32_t spaces = 4 - column_ % 4;
        while (spaces--) putChar(' ');
    } else {
        rowAt(row_)[column_++] = (uint8_t)c | (0x07 << 8);
        if (column_ == MI_CONSOLE_COLUMNS) nextRow();
    }
}

const uint16_t* Tty::viewRow(uint32_t row) const {
    if (!history_ || row >= MI_CONSOLE_ROWS || view_ + row >= rows_) return 0;
    return rowAt(view_ + row);
}

bool Tty::viewCursor(uint16_t* position) const {
    if (!history_ || row_ < view_ || row_ - view_ >= MI_CONSOLE_ROWS) return false;
    *position = (uint16_t)((row_ - view_) * MI_CONSOLE_COLUMNS + column_);
    return true;
}

void Tty::page(int32_t lines) {
    if (!history_) return;
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    if (lines > 0) {
        uint32_t amount = (uint32_t)lines;
        view_ = amount > view_ ? 0 : view_ - amount;
    } else {
        uint32_t amount = 0u - (uint32_t)lines;
        uint32_t end = bottom();
        view_ = amount > end - view_ ? end : view_ + amount;
    }
    if (console_) console_->refresh(this);
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

void Tty::setEcho(bool enabled) {
    echo_ = enabled;
}

bool Tty::isBoundTo(const Console* console) const {
    return console_ == console;
}

int Tty::read(void* buffer, uint32_t size) {
    if (size == 0) return 0;
    if (buffer == 0) return -1;

    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    // 检查输入和加入等待队列时保持中断关闭。
    while (input_ && (head_ == committed_ || miCoreGetPgid(0) != foreground_pgid_)) {
        if (miCoreSchedulerBlock(&read_waiters_) != 0) {
            asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
            return -1;
        }
    }
    if (!input_) {
        asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
        return -1;
    }
    char* output = (char*)buffer;
    uint32_t count = 0;
    while (count < size && head_ != committed_) {
        output[count++] = input_[head_];
        head_ = (head_ + 1) % MI_TTY_INPUT_CAPACITY;
    }
    if (head_ != committed_) miCoreSchedulerWakeAll(&read_waiters_);
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
    return (int)count;
}

void Tty::input(char c) {
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    if (!input_) {
        asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
        return;
    }
    if (c == '\b') {
        // 只删除尚未提交的输入。
        if (tail_ != committed_) {
            tail_ = (tail_ + MI_TTY_INPUT_CAPACITY - 1) % MI_TTY_INPUT_CAPACITY;
            if (echo_) write(&c, 1);
        }
    } else {
        uint32_t next = (tail_ + 1) % MI_TTY_INPUT_CAPACITY;
        uint32_t after_next = (next + 1) % MI_TTY_INPUT_CAPACITY;
        // 为回车保留一个位置。
        if (next != head_ && (c == '\n' || after_next != head_)) {
            input_[tail_] = c;
            tail_ = next;
            if (echo_) write(&c, 1);
            if (c == '\n') {
                committed_ = tail_;
                miCoreSchedulerWakeAll(&read_waiters_);
            }
        }
    }
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}

int Tty::write(const void* buffer, uint32_t size) {
    if (!history_ || (!buffer && size)) return -1;
    if (!size) return 0;
    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    bool follow = view_ == bottom();
    uint32_t old_view = view_;
    uint32_t old_first = first_;
    uint32_t old_row = row_;
    const char* text = (const char*)buffer;
    for (uint32_t i = 0; i < size; i++) putChar(text[i]);
    if (follow) view_ = bottom();
    if (console_) {
        if (size == 1 && old_view == view_ && old_first == first_ && old_row == row_ &&
            row_ >= view_ && row_ - view_ < MI_CONSOLE_ROWS)
            console_->refreshRow(this, row_ - view_);
        else
            console_->refresh(this);
    }
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
    return (int)size;
}

TtyFile::TtyFile(Tty* tty) : tty_(tty) {
}

int TtyFile::read(void* buffer, uint32_t size) {
    if (tty_ == 0) {
        return -1;
    }

    return tty_->read(buffer, size);
}

int TtyFile::write(const void* buffer, uint32_t size) {
    if (tty_ == 0) {
        return -1;
    }

    return tty_->write(buffer, size);
}
