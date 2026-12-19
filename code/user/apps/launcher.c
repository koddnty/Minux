#include "user/lib/unistd.h"
#include "user/lib/threads.h"

int main(void) {
    static const char prompt[] = "Press Enter to start shell.\n";
    write(1, prompt, sizeof(prompt) - 1);

    char c;
    while (read(0, &c, 1) == 1) {
        if (c == '\n') {
            const char* args[] = {"/apps/shell/shell", 0};
            exec(args[0], args);
            static const char error[] = "Failed to start shell.\n";
            write(1, error, sizeof(error) - 1);
            return 1;
        }
    }
    return 1;
}
