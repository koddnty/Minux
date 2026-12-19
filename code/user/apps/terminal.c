#include "user/lib/stdio.h"
#include "user/lib/stdlib.h"
#include "user/lib/threads.h"

static void runProgram(const char* path) {
    pid_t shell_group = getpgid(0);
    pid_t child = fork();
    if (child < 0) {
        puts("fork failed\n");
        return;
    }
    if (child == 0) {
        setpgid(0, 0);
        sigintignore(0);
        exec(path);
        puts("exec failed\n");
        exit(127);
    }

    // 父子进程都设置组号，避免调度顺序影响结果。
    if (setpgid(child, child) != 0 && getpgid(child) != child) {
        puts("setpgid failed\n");
        waitpid(child);
        return;
    }
    tcsetpgrp(0, child);
    int status = waitpid(child);
    tcsetpgrp(0, shell_group);
    if (status == 130) puts("^C\n");
}

int main(void) {
    char line[128];
    unsigned int length = 0;
    sigintignore(1);
    tcsetpgrp(0, getpgid(0));
    puts("Minux shell. Enter a program path or name.\n> ");

    for (;;) {
        char c;
        if (read(0, &c, 1) <= 0) continue;
        if (c == '\b') {
            if (length) length--;
        } else if (c == '\n') {
            line[length] = 0;
            if (length) {
                if (line[0] == '/') runProgram(line);
                else {
                    char path[sizeof(line) + 6] = "/apps/";
                    for (unsigned int i = 0; i <= length; i++) path[6 + i] = line[i];
                    runProgram(path);
                }
            }
            length = 0;
            puts("> ");
        } else if (length + 1 < sizeof(line)) {
            line[length++] = c;
        }
    }
}
