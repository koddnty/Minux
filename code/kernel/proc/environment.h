#pragma once

#include "abi/environment.h"

typedef struct ProcessEnvironmentEntry {
    char name[MI_ENV_NAME_SIZE];      // 变量名，空名称表示空项
    char value[MI_ENV_VALUE_SIZE];    // 变量值
} ProcessEnvironmentEntry;

typedef struct ProcessEnvironment {
    ProcessEnvironmentEntry entries[MI_ENV_MAX_ENTRIES]; // 环境变量
} ProcessEnvironment;

/* 将父进程环境复制到子进程。 */
int miCoreCloneEnvironment(const ProcessEnvironment* parent,
                           ProcessEnvironment** child);
/* 释放环境变量。 */
void miCoreFreeEnvironment(ProcessEnvironment* environment);
