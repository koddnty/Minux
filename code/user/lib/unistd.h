#pragma once

#include "abi/fcntl.h"

/* 从描述符读取数据。 */
int read(int fd, void* buffer, unsigned int size);
/* 向描述符写入数据。 */
int write(int fd, const void* buffer, unsigned int size);
/* 关闭描述符。 */
int close(int fd);
/* 修改文件偏移，失败返回 -1。 */
int lseek(int fd, int offset, int whence);
