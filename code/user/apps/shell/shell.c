#include "user/lib/stdio.h"
#include "user/lib/stdlib.h"
#include "user/lib/threads.h"
#include "user/lib/path.h"
#include "user/lib/unistd.h"
#include "abi/environment.h"
#include "abi/exec.h"

static int containsSlash(const char* text) {
    while (*text) if (*text++ == '/') return 1;
    return 0;
}

static void execProgram(const char* const argv[]) {
    const char* name = argv[0];
    if (containsSlash(name)) {
        exec(name, argv);
        return;
    }

    const char* path = getenv("PATH");
    if (!path) return;
    char* candidate = malloc(256);
    if (!candidate) return;
    while (*path) {
        unsigned int length = 0;
        while (*path && *path != ':') {
            if (length < 255) candidate[length++] = *path;
            else length = 255;
            path++;
        }
        unsigned int n = 0;
        while (name[n]) n++;
        if (length && length + 1 + n < 256) {
            candidate[length] = '/';
            for (unsigned int i = 0; i <= n; i++) candidate[length + 1 + i] = name[i];
            exec(candidate, argv);
        }
        if (*path == ':') path++;
    }
    free(candidate);
}

static void runProgram(const char* const argv[]) {
    pid_t shell_group = getpgid(0);
    pid_t child = fork();
    if (child < 0) {
        puts("fork failed\n");
        return;
    }
    if (child == 0) {
        setpgid(0, 0);
        sigintignore(0);
        execProgram(argv);
        puts("command not found\n");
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

static void executeLine(char* line) {
    while (*line == ' ') line++;
    const char export_prefix[] = "export ";
    unsigned int i = 0;
    while (export_prefix[i] && line[i] == export_prefix[i]) i++;
    if (!export_prefix[i]) {
        char* name = line + i;
        char* value = name;
        while (*value && *value != '=') value++;
        if (!*value) {
            puts("usage: export NAME=value\n");
            return;
        }
        *value++ = 0;
        if (setenv(name, value, 1) != 0) puts("export failed\n");
        return;
    }
    if (line[0] == 'e' && line[1] == 'c' && line[2] == 'h' &&
        line[3] == 'o' && line[4] == ' ') {
        const char* value = line + 5;
        if (*value == '$') {
            const char* env = getenv(value + 1);
            value = env ? env : "";
        }
        puts(value);
        puts("\n");
        return;
    }
    if (line[0] == 'e' && line[1] == 'n' && line[2] == 'v' && !line[3]) {
        char name[MI_ENV_NAME_SIZE];
        for (unsigned int i = 0; i < MI_ENV_MAX_ENTRIES; i++) {
            int result = environkey(i, name, sizeof(name));
            if (result < 0) break;
            if (result == 1) {
                const char* value = getenv(name);
                if (value) printf("%s=%s\n", name, value);
            }
        }
        return;
    }
    if (line[0] == 'c' && line[1] == 'l' && line[2] == 'e' &&
        line[3] == 'a' && line[4] == 'r' && !line[5]) {
        ttyclear();
        return;
    }
    if (line[0] == 'h' && line[1] == 'e' && line[2] == 'l' &&
        line[3] == 'p' && !line[4]) {
        puts("Builtins: cd pwd echo export env clear help\n"
             "Programs: ls cat rm df mkdir touch rmdir cp mv wc head tail\n");
        return;
    }
    const char* argv[MI_EXEC_MAX_ARGS + 1];
    unsigned int argc = 0;
    char* cursor = line;
    while (*cursor) {
        while (*cursor == ' ') cursor++;
        if (!*cursor) break;
        if (argc == MI_EXEC_MAX_ARGS) {
            puts("too many arguments\n");
            return;
        }
        argv[argc++] = cursor;
        while (*cursor && *cursor != ' ') cursor++;
        if (*cursor) *cursor++ = 0;
    }
    argv[argc] = 0;
    if (!argc) return;
    if (argv[0][0] == 'c' && argv[0][1] == 'd' && !argv[0][2]) {
        if (argc > 2 || chdir(argc == 2 ? argv[1] : "/") != 0)
            puts("cd: cannot change directory\n");
        return;
    }
    if (argv[0][0] == 'p' && argv[0][1] == 'w' &&
        argv[0][2] == 'd' && !argv[0][3]) {
        char cwd[MI_PATH_SIZE];
        if (getcwd(cwd, sizeof(cwd)) == 0) { puts(cwd); puts("\n"); }
        else puts("pwd: failed\n");
        return;
    }
    runProgram(argv);
}

int main(void) {
    char line[128];
    unsigned int length = 0;
    sigintignore(1);
    tcsetpgrp(0, getpgid(0));
    if (setenv("PATH", "/apps", 0) != 0) puts("PATH initialization failed\n");
    puts("Minux shell. Enter a program path or name.\n> ");

    for (;;) {
        char c;
        if (read(0, &c, 1) <= 0) continue;
        if (c == '\b') {
            if (length) length--;
        } else if (c == '\n') {
            line[length] = 0;
            if (length) executeLine(line);
            length = 0;
            puts("> ");
        } else if (length + 1 < sizeof(line)) {
            line[length++] = c;
        }
    }
}
