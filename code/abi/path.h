#pragma once

#define MI_PATH_SIZE 256

typedef struct MiDiskStat {
    unsigned int block_size;
    unsigned int total_blocks;
    unsigned int free_blocks;
    unsigned int total_inodes;
    unsigned int free_inodes;
} MiDiskStat;
