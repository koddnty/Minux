#include "kprintf.h"

#include <stdarg.h>

extern void miConsoleScroll(uint32_t n);
extern void miConsoleClear(void);
extern void miConsolePutChar(char c);

void kVagScroll(uint32_t n) {
    miConsoleScroll(n);
}

void kVagclear(void) {
    miConsoleClear();
}

void kVagputc(char c) {
    miConsolePutChar(c);
}

void kVagputs(const char* s) {
    while (*s) {
        kVagputc(*s++);
    }
}

static void kPrintUint(uint32_t v, uint32_t base, int negative) {
    char buf[36];
    int i = 0;

    if (negative) {
        kVagputc('-');
    }

    if (v == 0) {
        kVagputc('0');
        return;
    }

    while (v > 0 && i < (int)sizeof(buf)) {
        uint32_t d = v % base;
        buf[i++] = (char)(d < 10 ? '0' + d : 'a' + (d - 10));
        v /= base;
    }

    while (i-- > 0) {
        kVagputc(buf[i]);
    }
}

void kVagprintf(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);

    for (const char* p = fmt; *p; p++) {
        if (*p != '%') {
            kVagputc(*p);
            continue;
        }

        p++;
        switch (*p) {
        case '%':
            kVagputc('%');
            break;
        case 'c':
            kVagputc((char)va_arg(ap, int));
            break;
        case 's': {
            const char* s = va_arg(ap, const char*);
            kVagputs(s ? s : "(null)");
            break;
        }
        case 'd': {
            int v = va_arg(ap, int);
            kPrintUint((uint32_t)(v < 0 ? -v : v), 10, v < 0);
            break;
        }
        case 'u':
            kPrintUint(va_arg(ap, uint32_t), 10, 0);
            break;
        case 'x':
            kPrintUint(va_arg(ap, uint32_t), 16, 0);
            break;
        default:                    /* 不认识的格式符原样打出来，方便发现笔误 */
            kVagputc('%');
            kVagputc(*p);
            break;
        }
    }

    va_end(ap);
}
