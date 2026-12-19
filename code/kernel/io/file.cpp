#include "file.h"

File::File() : reference_count_(0) {
}

int File::read(void*, uint32_t) {
    return -1;
}

int File::write(const void*, uint32_t) {
    return -1;
}

int File::seek(int, int) {
    return -1;
}

int File::close() {
    return 0;
}

void File::retain() {
    reference_count_++;
}

void File::release() {
    if (reference_count_ > 0) {
        reference_count_--;
        if (!reference_count_) close();
    }
}
