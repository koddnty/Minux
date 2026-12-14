#include "test_build.h"

#include <stdio.h>

#include "copyFs.h"
#include "minFs/fsTree.h"

struct MiTestProgram {
    const char* local;
    const char* name;
};

static const struct MiTestProgram mi_test_programs[] = {
    { "test/bin/hellominux.bin", "hellominux" },
};

int miTestBuildInstall(void) {
    if (miCoreMakeDir("/", "test") != 0) {
        printf("创建 /test 失败\n");
        return -1;
    }
    for (size_t i = 0; i < sizeof(mi_test_programs) / sizeof(mi_test_programs[0]); i++) {
        if (miCopyFile(mi_test_programs[i].local, "/test", mi_test_programs[i].name) != 0) {
            printf("装入 /test/%s 失败\n", mi_test_programs[i].name);
            return -1;
        }
        printf("  /test/%-12s <- %s\n", mi_test_programs[i].name, mi_test_programs[i].local);
    }
    return 0;
}

int miAppsBuildInstall(void) {
    if (miCoreMakeDir("/", "apps") != 0) {
        printf("创建 /apps 失败\n");
        return -1;
    }
    if (miCopyFile("bin/user/fibonacci.bin", "/apps", "fibonacci") != 0) {
        printf("装入 /apps/fibonacci 失败\n");
        return -1;
    }
    printf("  /apps/fibonacci <- bin/user/fibonacci.bin\n");
    return 0;
}
