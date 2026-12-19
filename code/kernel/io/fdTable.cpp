#include "cppSupport.h"
#include "fdTable.h"

#include "kernel/base.h"
#include "kernel/proc/kfork.h"
#include "tty.h"
#include "diskFile.h"

static ProcessFileTable process_file_tables[MAX_PROCESS_COUNT];
static Tty tty0_storage;
static uint8_t tty_file_storage[sizeof(TtyFile)] __attribute__((aligned(4)));
static TtyFile* tty_file;
static int io_initialized;


void ProcessFileTable::initialize() {
    for (uint32_t fd = 0; fd < MI_PROCESS_MAX_FD; fd++) {
        entries_[fd] = 0;
    }
}

int ProcessFileTable::install(uint32_t fd, File* file) {
    if (fd >= MI_PROCESS_MAX_FD || file == 0) {
        return -1;
    }

    if (entries_[fd] != 0) {
        entries_[fd]->release();
    }

    entries_[fd] = file;
    file->retain();
    return (int)fd;
}

File* ProcessFileTable::get(uint32_t fd) const {
    if (fd >= MI_PROCESS_MAX_FD) {
        return 0;
    }

    return entries_[fd];
}

int ProcessFileTable::available() const {
    for (uint32_t fd = 0; fd < MI_PROCESS_MAX_FD; fd++)
        if (!entries_[fd]) return (int)fd;
    return -1;
}

int ProcessFileTable::close(uint32_t fd) {
    File* file = get(fd);
    if (!file) return -1;
    entries_[fd] = 0;
    file->release();
    return 0;
}

void ProcessFileTable::inherit(const ProcessFileTable& parent) {
    release();
    initialize();

    for (uint32_t fd = 0; fd < MI_PROCESS_MAX_FD; fd++) {
        File* file = parent.entries_[fd];
        entries_[fd] = file;

        if (file != 0) {
            file->retain();
        }
    }
}

void ProcessFileTable::release() {
    for (uint32_t fd = 0; fd < MI_PROCESS_MAX_FD; fd++) {
        if (entries_[fd] != 0) {
            entries_[fd]->release();
            entries_[fd] = 0;
        }
    }
}

extern "C" int miIoInitialize(void) {
    if (io_initialized) {
        return 0;
    }

    Console* console0 = miCoreGetConsole0();
    console0->initialize();
    if (tty0_storage.initialize(console0) != 0) return -1;
    console0->activate();
    tty_file = new (tty_file_storage) TtyFile(&tty0_storage);
    tty0_storage.focus();
    io_initialized = 1;
    return 0;
}

extern "C" int miCoreInitializeFileTable(pid_t pid, void** table) {
    if (!io_initialized || table == 0 || pid < 0 ||
        pid >= MAX_PROCESS_COUNT) {
        return -1;
    }

    ProcessFileTable* file_table = &process_file_tables[pid];
    file_table->initialize();

    if (file_table->install(MI_STDIN_FD, tty_file) < 0 ||
        file_table->install(MI_STDOUT_FD, tty_file) < 0) {
        file_table->release();
        return -1;
    }

    *table = file_table;
    return 0;
}

extern "C" int miCoreCloneFileTable(void* parent, void* child) {
    if (parent == 0 || child == 0) {
        return -1;
    }

    ProcessFileTable* parent_table = (ProcessFileTable*)parent;
    ProcessFileTable* child_table = (ProcessFileTable*)child;
    child_table->inherit(*parent_table);
    return 0;
}

extern "C" void miCoreReleaseFileTable(void* table) {
    if (table != 0) {
        ((ProcessFileTable*)table)->release();
    }
}

extern "C" int miCoreFileRead(void* table, int fd, void* buffer,
                              uint32_t size) {
    if (table == 0 || fd < 0) {
        return -1;
    }

    File* file = ((ProcessFileTable*)table)->get((uint32_t)fd);
    return file == 0 ? -1 : file->read(buffer, size);
}

extern "C" int miCoreFileWrite(void* table, int fd, const void* buffer,
                               uint32_t size) {
    if (table == 0 || fd < 0) {
        return -1;
    }

    File* file = ((ProcessFileTable*)table)->get((uint32_t)fd);
    return file == 0 ? -1 : file->write(buffer, size);
}

extern "C" int kernel_write(int fd, const void* buffer, uint32_t size) {
    ProcessControlBlock* process = miCoreCurrentProcess();

    if (process == 0) {
        return -1;
    }

    return miCoreFileWrite(process->file_table, fd, buffer, size);
}

extern "C" int kernel_read(int fd, void* buffer, uint32_t size) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    if (process == 0) return -1;
    return miCoreFileRead(process->file_table, fd, buffer, size);
}

extern "C" int kernel_open(const char* path, int flags) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    if (!process || !path) return -1;
    ProcessFileTable* table = (ProcessFileTable*)process->file_table;
    int fd = table->available();
    if (fd < 0) return -1;
    char name[256];
    uint32_t i = 0;
    while (i < sizeof(name) - 1 && path[i]) {
        name[i] = path[i];
        i++;
    }
    if (path[i]) return -1;
    name[i] = 0;
    File* file = miCoreOpenDiskFile(name, flags);
    return file ? table->install((uint32_t)fd, file) : -1;
}

extern "C" int kernel_close(int fd) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    return !process || fd < 0 ? -1 :
        ((ProcessFileTable*)process->file_table)->close((uint32_t)fd);
}

extern "C" int kernel_lseek(int fd, int offset, int whence) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    if (!process || fd < 0) return -1;
    File* file = ((ProcessFileTable*)process->file_table)->get((uint32_t)fd);
    return file ? file->seek(offset, whence) : -1;
}

extern "C" void miConsolePutChar(char c) {
    tty0_storage.write(&c, 1);
}

extern "C" void miConsoleClear(void) {
    tty0_storage.clear();
}

extern "C" void miConsoleScroll(uint32_t count) {
    tty0_storage.page(count > 0x7fffffffU ? 0x7fffffff : (int32_t)count);
}
