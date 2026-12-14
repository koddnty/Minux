//
// Created by koddnty on 2026/11/1.
//
#include "user/lib/stdio.h"
// 一个简单的斐波那契数列打印程序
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



int main() {
    int a = 1;
    int b = 1;
    char buffer[16] = "\0";
    write("current task: fibonacci num generator\n");
    write("1 1 ");
    for (int i = 0; i < 1000; i++) {
        int temp = a + b;
        a = b;
        b = temp;
        mi_int_to_string(temp, buffer);
        write(buffer);
        write(" ");
    }
}
