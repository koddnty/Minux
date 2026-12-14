#include "tty.h"

void Tty::initialize(Console* console) {
    console_ = console;
}

int Tty::read(void*, uint32_t) {
    return 0;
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
