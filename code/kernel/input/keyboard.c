#include "inputEvent.h"

static uint8_t extended;
static uint8_t pause_bytes;
static uint8_t shift_mask;
static uint8_t ctrl_mask;
static uint8_t caps_lock;
static uint8_t caps_pressed;

static uint8_t miCoreKeyboardModifiers(uint16_t key, uint8_t pressed) {
    if (key == 0x1d || key == 0x11d) {
        uint8_t bit = key == 0x1d ? 1 : 2;
        if (pressed) ctrl_mask |= bit;
        else ctrl_mask &= (uint8_t)~bit;
    } else if (key == 0x2a || key == 0x36) {
        uint8_t bit = key == 0x2a ? 1 : 2;
        if (pressed) shift_mask |= bit;
        else shift_mask &= (uint8_t)~bit;
    } else if (key == 0x3a) {
        if (pressed && !caps_pressed) caps_lock ^= 1;
        caps_pressed = pressed;
    }

    return (shift_mask ? KEY_MOD_SHIFT : 0) |
           (caps_lock ? KEY_MOD_CAPS_LOCK : 0) | (ctrl_mask ? KEY_MOD_CTRL : 0);
}

void miCoreKeyboardInterrupt(void) {
    uint8_t code;
    asm volatile("inb %1, %0" : "=a"(code) : "Nd"((uint16_t)0x60));

    if (pause_bytes) {
        pause_bytes--;
    } else if (code == 0xe1) {
        pause_bytes = 5;
        extended = 0;
    } else if (code == 0xe0) {
        extended = 1;
    } else {
        KeyEvent event;
        event.key = (code & 0x7f) | (extended ? 0x100 : 0);
        event.pressed = !(code & 0x80);
        event.modifiers = miCoreKeyboardModifiers(event.key, event.pressed);
        extended = 0;
        miCoreDispatchKeyEvent(event);
    }

    asm volatile("outb %0, $0x20" : : "a"((uint8_t)0x20));
}
