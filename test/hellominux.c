/* hellominux 的测试逻辑: 通过 stdout 调用 write 系统调用。 */
#include "kernel/base.h"
#include "user/lib/stdio.h"
#include "user/lib/threads.h"

void mi_int_to_string(int num, char* str)
{
    int i = 0;
    int negative = 0;

    if (num < 0) {
        negative = 1;
        num = -num;
    }

    do {
        str[i++] = num % 10 + '0';
        num /= 10;
    } while (num > 0);

    if (negative) {
        str[i++] = '-';
    }

    str[i] = '\0';

    for (int j = 0; j < i / 2; j++) {
        char temp = str[j];
        str[j] = str[i - j - 1];
        str[i - j - 1] = temp;
    }
}


int main(void) {
    puts("hello minux\n");
    puts("ok, i know\n");
    pid_t old_pid = get_pid();
    puts("i will fork a new process, curr pid=");
    char pid_s[16] = "\0";
    mi_int_to_string(old_pid, pid_s);
    puts(pid_s);
    puts("\n");

    const char* args[] = {"fibonacci", 0};
    exec("/apps/fibonacci", args);        // 运行斐波那契数列程序

    // pid_t pid = fork();
    // if (pid != 0) {
    //     // 当前进程
    //     write("curr process is old process\n");
    // }
    // else {
    //     // 新进程
    //     write("curr process is new process\n");
    // }
    return 0;
}
