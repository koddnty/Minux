#pragma once

#include <stdint.h>

class File {
public:
    File();

    /* 默认拒绝读取。 */
    virtual int read(void* buffer, uint32_t size);
    /* 默认拒绝写入。 */
    virtual int write(const void* buffer, uint32_t size);
    /* 修改文件偏移。 */
    virtual int seek(int offset, int whence);
    /* 关闭文件对象。 */
    virtual int close();

    /* 增加文件对象引用。 */
    void retain();
    /* 减少文件对象引用。 */
    void release();

private:
    uint32_t reference_count_;
};
