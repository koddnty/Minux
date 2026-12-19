#include "diskFile.h"
#include "cppSupport.h"
#include "abi/fcntl.h"

extern "C" {
#include "kernel/memory/kheap.h"
#include "minFs/fsTree.h"
}

class DiskFile;
static DiskFile* open_files;

class DiskFile : public File {
public:
    DiskFile(uint32_t inode, int flags) : inode_(inode), flags_(flags), offset_(0), next_(open_files) { open_files = this; }
    bool matches(uint32_t inode) const { return inode_ == inode; }
    DiskFile* next() const { return next_; }
    int read(void* buffer, uint32_t size) override;
    int write(const void* buffer, uint32_t size) override;
    int seek(int offset, int whence) override;
    int close() override;

private:
    uint32_t inode_;
    int flags_;
    uint32_t offset_;
    DiskFile* next_;
};

int DiskFile::read(void* buffer, uint32_t size) {
    if ((flags_ & O_ACCMODE) == O_WRONLY || size > 0x7fffffffU) return -1;
    int count = miFsReadFileAt(inode_, buffer, offset_, size);
    if (count > 0) offset_ += (uint32_t)count;
    return count;
}

int DiskFile::write(const void* buffer, uint32_t size) {
    if ((flags_ & O_ACCMODE) == O_RDONLY || size > 0x7fffffffU) return -1;
    if (flags_ & O_APPEND) {
        FsInode inode;
        if (miFsReadInode(inode_, &inode) != 0) return -1;
        offset_ = inode.size;
    }
    int count = miFsWriteFileAt(inode_, buffer, offset_, size);
    if (count > 0) offset_ += (uint32_t)count;
    return count;
}

int DiskFile::seek(int offset, int whence) {
    int64_t base = 0;
    if (whence == SEEK_CUR) base = offset_;
    else if (whence == SEEK_END) {
        FsInode inode;
        if (miFsReadInode(inode_, &inode) != 0) return -1;
        base = inode.size;
    } else if (whence != SEEK_SET) return -1;
    int64_t result = base + offset;
    if (result < 0 || result > 0x7fffffff) return -1;
    offset_ = (uint32_t)result;
    return (int)offset_;
}

bool miCoreDiskFileIsOpen(uint32_t inode) {
    for (DiskFile* file = open_files; file; file = file->next())
        if (file->matches(inode)) return true;
    return false;
}

int DiskFile::close() {
    if (open_files == this) open_files = next_;
    else {
        for (DiskFile* file = open_files; file; file = file->next_) {
            if (file->next_ == this) {
                file->next_ = next_;
                break;
            }
        }
    }
    kfree(this);
    return 0;
}

File* miCoreOpenDiskFile(const char* path, int flags) {
    const int allowed = O_ACCMODE | O_CREAT | O_TRUNC | O_APPEND | O_EXCL;
    int mode = flags & O_ACCMODE;
    if (!path || (flags & ~allowed) || mode == O_ACCMODE ||
        ((flags & (O_TRUNC | O_APPEND)) && mode == O_RDONLY)) return 0;

    uint32_t inode_no;
    if (miFsLookupPath(path, &inode_no) == 0) {
        if (flags & O_EXCL) return 0;
    } else {
        if (!(flags & O_CREAT) || miFsCreateFile(path, &inode_no) != 0) return 0;
    }
    FsInode inode;
    if (miFsReadInode(inode_no, &inode) != 0 ||
        inode.magic != FS_INODE_MAGIC || inode.type != FS_INODE_FILE) return 0;

    void* storage = kmalloc(sizeof(DiskFile));
    if (!storage) return 0;
    if ((flags & O_TRUNC) && miFsTruncateFile(inode_no) != 0) {
        kfree(storage);
        return 0;
    }
    return new (storage) DiskFile(inode_no, flags);
}
