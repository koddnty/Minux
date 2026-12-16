#pragma once

#include <stdint.h>

/* 初始化 PIC、PIT，并打开 IRQ0。 */
void miCoreTimerInitialize(void);

/* 返回 PIT 配置的时钟频率。 */
uint32_t miCoreTimerGetFrequency(void);

/* IRQ0 汇编入口调用的 C 处理函数。 */
void miCoreTimerInterrupt(void);
