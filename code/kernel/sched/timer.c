#include "timer.h"

#include "scheduler.h"

#define PIT_INPUT_FREQUENCY 1193182u
#define PIT_FREQUENCY 100u

#define PIC_MASTER_COMMAND 0x20
#define PIC_MASTER_DATA 0x21
#define PIC_SLAVE_COMMAND 0xA0
#define PIC_SLAVE_DATA 0xA1
#define PIC_END_OF_INTERRUPT 0x20

#define PIT_COMMAND 0x43
#define PIT_CHANNEL0 0x40
#define PIT_MODE_RATE_GENERATOR 0x34

static inline void miCoreOutByte(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline void miCoreIoWait(void) {
    asm volatile("outb %%al, $0x80" : : "a"((uint8_t)0));
}

static void miCorePicInitialize(void) {
    miCoreOutByte(PIC_MASTER_COMMAND, 0x11);
    miCoreIoWait();
    miCoreOutByte(PIC_SLAVE_COMMAND, 0x11);
    miCoreIoWait();

    miCoreOutByte(PIC_MASTER_DATA, 0x20);
    miCoreIoWait();
    miCoreOutByte(PIC_SLAVE_DATA, 0x28);
    miCoreIoWait();

    miCoreOutByte(PIC_MASTER_DATA, 0x04);
    miCoreIoWait();
    miCoreOutByte(PIC_SLAVE_DATA, 0x02);
    miCoreIoWait();

    miCoreOutByte(PIC_MASTER_DATA, 0x01);
    miCoreIoWait();
    miCoreOutByte(PIC_SLAVE_DATA, 0x01);
    miCoreIoWait();

    /* 只打开 IRQ0，键盘 IRQ1 等待后续实现。 */
    miCoreOutByte(PIC_MASTER_DATA, 0xFE);
    miCoreOutByte(PIC_SLAVE_DATA, 0xFF);
}

static void miCorePitInitialize(void) {
    uint16_t divisor = PIT_INPUT_FREQUENCY / PIT_FREQUENCY;

    miCoreOutByte(PIT_COMMAND, PIT_MODE_RATE_GENERATOR);
    miCoreOutByte(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));
    miCoreOutByte(PIT_CHANNEL0, (uint8_t)(divisor >> 8));
}

void miCoreTimerInitialize(void) {
    miCorePicInitialize();
    miCorePitInitialize();
    asm volatile("sti");
}

uint32_t miCoreTimerGetFrequency(void) {
    return PIT_FREQUENCY;
}

void miCoreTimerInterrupt(void) {
    /* 先通知 PIC 本次 IRQ0 已处理，再让调度器选择任务。 */
    miCoreOutByte(PIC_MASTER_COMMAND, PIC_END_OF_INTERRUPT);
    miCoreSchedulerOnTimer();
}
