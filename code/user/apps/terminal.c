#include "user/lib/stdio.h"

int main(void) {
    char line[128];
    unsigned int length = 0;

    puts("Minux TTY test. Type a line and press Enter.\n> ");
    for (;;) {
        char c;
        int count = read(0, &c, 1);

        if (count <= 0) continue;
        if (c == '\b') {
            if (length) length--;
        } else if (c == '\n') {
            puts("Received: ");
            write(1, line, length);
            puts("\n> ");
            length = 0;
        } else if (length < sizeof(line)) {
            line[length++] = c;
        }
    }
}
