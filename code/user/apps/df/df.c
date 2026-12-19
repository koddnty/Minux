#include "user/lib/path.h"
#include "user/lib/stdio.h"

int main(void) {
    MiDiskStat stat;
    if (dfstat(&stat) != 0) {
        puts("df: cannot read filesystem statistics\n");
        return 1;
    }
    puts("Filesystem  Blocks  Used  Free  BlockSize\n");
    printf("minFs  %u  %u  %u  %u\n", stat.total_blocks,
           stat.total_blocks - stat.free_blocks, stat.free_blocks, stat.block_size);
    printf("Inodes  %u  Used  %u  Free  %u\n", stat.total_inodes,
           stat.total_inodes - stat.free_inodes, stat.free_inodes);
    return 0;
}
