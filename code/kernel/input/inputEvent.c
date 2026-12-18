#include "inputEvent.h"

static KeyEventHandler key_handler;

void miCoreSetKeyEventHandler(KeyEventHandler handler) {
    key_handler = handler;
}

void miCoreClearKeyEventHandler(KeyEventHandler handler) {
    if (key_handler == handler) key_handler = 0;
}

void miCoreDispatchKeyEvent(KeyEvent event) {
    if (key_handler) key_handler(event);
}
