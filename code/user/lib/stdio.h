#pragma once

#include "unistd.h"

#define EOF (-1)

/* 输出字符串，保留现有的不自动换行行为。 */
int puts(const char* str);
/* 格式化输出到标准输出。 */
int printf(const char* format, ...);
/* 从标准输入读取并转换数据。 */
int scanf(const char* format, ...);
/* 读取一个字符，失败返回 EOF。 */
int getchar(void);
/* 输出一个字符，失败返回 EOF。 */
int putchar(int c);
