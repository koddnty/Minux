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

/* 调整用户堆末端，返回调整前的地址，失败返回 (void*)-1。 */
void* sbrk(int increment);

/* 创建目录，失败返回 -1。 */
int mkdir(const char* path);
/* 删除普通文件，失败返回 -1。 */
int unlink(const char* path);
/* 删除空目录，失败返回 -1。 */
int rmdir(const char* path);

/* 移动或重命名，不覆盖已有目标。 */
int rename(const char* source, const char* destination);
/* 清空当前终端显示。 */
int ttyclear(void);
/* 获取指定位置的环境变量名，存在返回 1，结束返回 0。 */
int environkey(unsigned int index, char* name, unsigned int size);
