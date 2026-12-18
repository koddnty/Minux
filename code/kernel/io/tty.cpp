#include "tty.h"

extern "C" char miCoreTtyTranslateKey(KeyEvent event);

void Tty::focus() {
    if (console_) console_->focusTty(this);
}

void Tty::blur() {
    if (console_) console_->blurTty(this);
}

void Tty::handleKeyEvent(KeyEvent event) {
    char c = miCoreTtyTranslateKey(event);
    if (c) input(c);
}

void Tty::initialize(Console* console) {
    console_ = console;
    head_ = 0;
    tail_ = 0;
}

bool Tty::isBoundTo(const Console* console) const {
    return console_ == console;
}

int Tty::read(void* buffer, uint32_t size) {
    if (size == 0) return 0;
    if (buffer == 0) return -1;

    uint32_t flags;
    asm volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
    char* output = (char*)buffer;
    uint32_t count = 0;
    while (count < size && head_ != tail_) {
        output[count++] = input_[head_];
        head_ = (head_ + 1) % sizeof(input_);
    }
    asm volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
    return (int)count;
}

void Tty::input(char c) {
    uint32_t next = (tail_ + 1) % sizeof(input_);
    if (next == head_) return;
    input_[tail_] = c;
    tail_ = next;
}

int Tty::write(const void* buffer, uint32_t size) {
    if (console_ == 0) {
        return -1;
    }

    return console_->write(buffer, size);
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
