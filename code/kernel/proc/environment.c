#include "environment.h"
#include "kernel/proc/kfork.h"
#include "kernel/memory/kheap.h"
#include <string.h>

static int envNameValid(const char* name) {
    if (!name || !name[0]) return 0;
    for (unsigned int i = 0; i < MI_ENV_NAME_SIZE; i++) {
        if (!name[i]) return 1;
        if (name[i] == '=') return 0;
    }
    return 0;
}

int miCoreCloneEnvironment(const ProcessEnvironment* parent,
                           ProcessEnvironment** child) {
    *child = 0;
    if (!parent) return 0;
    *child = kmalloc(sizeof(**child));
    if (!*child) return -1;
    memcpy(*child, parent, sizeof(**child));
    return 0;
}

void miCoreFreeEnvironment(ProcessEnvironment* environment) {
    kfree(environment);
}

int kernel_getenv(const char* name, char* value, unsigned int capacity) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    if (!process || !process->environment || !envNameValid(name) ||
        !value || !capacity) return -1;
    for (unsigned int i = 0; i < MI_ENV_MAX_ENTRIES; i++) {
        ProcessEnvironmentEntry* entry = &process->environment->entries[i];
        if (strcmp(entry->name, name) != 0) continue;
        unsigned int length = strlen(entry->value);
        if (length >= capacity) return -1;
        memcpy(value, entry->value, length + 1);
        return 0;
    }
    return -1;
}

int kernel_setenv(const char* name, const char* value, int overwrite) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    if (!process || !envNameValid(name) || !value) return -1;
    unsigned int length = 0;
    while (length < MI_ENV_VALUE_SIZE && value[length]) length++;
    if (length == MI_ENV_VALUE_SIZE) return -1;
    if (!process->environment) {
        process->environment = kmalloc(sizeof(*process->environment));
        if (!process->environment) return -1;
        memset(process->environment, 0, sizeof(*process->environment));
    }
    ProcessEnvironmentEntry* available = 0;
    for (unsigned int i = 0; i < MI_ENV_MAX_ENTRIES; i++) {
        ProcessEnvironmentEntry* entry = &process->environment->entries[i];
        if (!entry->name[0] && !available) available = entry;
        if (strcmp(entry->name, name) != 0) continue;
        if (overwrite) memcpy(entry->value, value, length + 1);
        return 0;
    }
    if (!available) return -1;
    memcpy(available->name, name, strlen(name) + 1);
    memcpy(available->value, value, length + 1);
    return 0;
}

int kernel_environ(unsigned int index, char* name, unsigned int size) {
    ProcessControlBlock* process = miCoreCurrentProcess();
    if (!process || !name || !size) return -1;
    if (!process->environment || index >= MI_ENV_MAX_ENTRIES) return 0;
    const char* key = process->environment->entries[index].name;
    if (!*key) return 0;
    if (strlen(key) >= size) return -1;
    memcpy(name, key, strlen(key) + 1);
    return 1;
}
