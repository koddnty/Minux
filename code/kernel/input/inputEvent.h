#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KEY_MOD_SHIFT 0x01
#define KEY_MOD_CAPS_LOCK 0x02
#define KEY_MOD_CTRL 0x04

/* key 使用扫描码集 1 的键编号，扩展键带 0x100 标记。 */
typedef struct KeyEvent {
    uint16_t key;
    uint8_t pressed;
    uint8_t modifiers; /* 处理当前按键后的修饰键状态。 */
} KeyEvent;

typedef void (*KeyEventHandler)(KeyEvent event);

/* 设置当前键盘事件接收方。 */
void miCoreSetKeyEventHandler(KeyEventHandler handler);
/* 仅在当前接收方匹配时取消注册。 */
void miCoreClearKeyEventHandler(KeyEventHandler handler);
/* 将按键事件交给当前接收方。 */
void miCoreDispatchKeyEvent(KeyEvent event);

#ifdef __cplusplus
}
#endif
