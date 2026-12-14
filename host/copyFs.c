#include "copyFs.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

int miCopyFile(const char* local_path, const char* disk_path, const char* name) {
    FILE* file = fopen(local_path, "rb");
    long file_size;
    uint32_t size;
    void* buffer = 0;

    if (file == 0 || fseek(file, 0, SEEK_END) != 0) {
        if (file != 0) fclose(file);
        return -1;
    }
    file_size = ftell(file);
    if (file_size < 0 || (uint64_t)file_size > UINT32_MAX) {
        fclose(file);
        return -1;
    }
    rewind(file);
    size = (uint32_t)file_size;
    if (size > 0) {
        buffer = malloc(size);
        if (buffer == 0 || fread(buffer, 1, size, file) != size) {
            free(buffer);
            fclose(file);
            return -1;
        }
    }
    fclose(file);
    int result = miCoreWriteFile(disk_path, name, buffer, size);
    free(buffer);
    return result;
}
