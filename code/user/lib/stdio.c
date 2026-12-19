#include "stdio.h"
#include "stdlib.h"
#include <stdarg.h>

static int pending = -2;

int getchar(void) {
    if (pending != -2) {
        int c = pending;
        pending = -2;
        return c;
    }
    unsigned char c;
    return read(0, &c, 1) == 1 ? c : EOF;
}

static int peek(void) {
    if (pending == -2) {
        int c = getchar();
        if (c != EOF) pending = c;
        return c;
    }
    return pending;
}

int putchar(int c) {
    unsigned char byte = (unsigned char)c;
    return write(1, &byte, 1) == 1 ? byte : EOF;
}

int puts(const char* str) {
    if (!str) return -1;
    unsigned int size = 0;
    while (str[size]) size++;
    return write(1, str, size);
}

#define OUTPUT_BUFFER_SIZE 128u

typedef struct {
    char* data;
    unsigned int used;
    int count;
    int failed;
} Output;

static void flush(Output* out) {
    unsigned int sent = 0;
    while (!out->failed && sent < out->used) {
        int n = write(1, out->data + sent, out->used - sent);
        if (n <= 0) out->failed = 1;
        else sent += (unsigned int)n;
    }
    out->used = 0;
}

static void emit(Output* out, char c) {
    if (out->failed) return;
    out->data[out->used++] = c;
    out->count++;
    if (out->used == OUTPUT_BUFFER_SIZE) flush(out);
}

static void number(Output* out, unsigned int value, unsigned int base, int negative) {
    char digits[32];
    unsigned int n = 0;
    do {
        unsigned int d = value % base;
        digits[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
        value /= base;
    } while (value);
    if (negative) emit(out, '-');
    while (n) emit(out, digits[--n]);
}

int printf(const char* format, ...) {
    if (!format) return -1;
    Output out = {malloc(OUTPUT_BUFFER_SIZE), 0, 0, 0};
    if (!out.data) return -1;
    va_list args;
    va_start(args, format);
    for (; !out.failed && *format; format++) {
        if (*format != '%') { emit(&out, *format); continue; }
        switch (*++format) {
        case '%': emit(&out, '%'); break;
        case 'c': emit(&out, (char)va_arg(args, int)); break;
        case 's': {
            const char* s = va_arg(args, const char*);
            if (!s) s = "(null)";
            while (*s) emit(&out, *s++);
            break;
        }
        case 'd': {
            int value = va_arg(args, int);
            number(&out, value < 0 ? 0u - (unsigned int)value : (unsigned int)value, 10, value < 0);
            break;
        }
        case 'u': number(&out, va_arg(args, unsigned int), 10, 0); break;
        case 'x': number(&out, va_arg(args, unsigned int), 16, 0); break;
        default: out.failed = 1; break;
        }
    }
    va_end(args);
    flush(&out);
    free(out.data);
    return out.failed ? -1 : out.count;
}

static int space(int c) {
    return c == ' ' || (c >= '\t' && c <= '\r');
}

static int digit(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static void skip_space(void) {
    while (space(peek())) getchar();
}

int scanf(const char* format, ...) {
    if (!format) return EOF;
    int assigned = 0;
    int failed = 0;
    va_list args;
    va_start(args, format);
    while (*format) {
        if (space(*format)) {
            while (space(*format)) format++;
            skip_space();
            continue;
        }
        if (*format != '%') {
            int c = peek();
            if (c != (unsigned char)*format) { failed = c == EOF; break; }
            getchar();
            format++;
            continue;
        }
        format++;
        unsigned int width = 0;
        while (*format >= '0' && *format <= '9') {
            if (width < 1000000) width = width * 10 + (unsigned int)(*format - '0');
            format++;
        }
        if (!width) width = *format == 'c' ? 1 : 0x7fffffffu;
        char spec = *format;
        if (!spec) break;
        format++;
        if (spec == '%') {
            int c = peek();
            if (c != '%') { failed = c == EOF; break; }
            getchar();
            continue;
        }
        if (spec != 'c' && spec != 's' && spec != 'd' && spec != 'u' && spec != 'x') break;
        if (spec != 'c') skip_space();
        if (peek() == EOF) { failed = 1; break; }
        if (spec == 's' || spec == 'c') {
            char* dst = va_arg(args, char*);
            unsigned int n = 0;
            while (n < width && peek() != EOF && (spec == 'c' || !space(peek())))
                dst[n++] = (char)getchar();
            if (!n || (spec == 'c' && n < width)) { failed = peek() == EOF; break; }
            if (spec == 's') dst[n] = 0;
            assigned++;
            continue;
        }
        unsigned int base = spec == 'x' ? 16 : 10;
        int negative = 0;
        if (width && (peek() == '+' || peek() == '-')) {
            negative = getchar() == '-';
            width--;
        }
        unsigned int value = 0, n = 0;
        while (width && digit(peek()) >= 0 && (unsigned int)digit(peek()) < base) {
            value = value * base + (unsigned int)digit(getchar());
            width--;
            n++;
        }
        if (!n) break;
        if (negative) value = 0u - value;
        if (spec == 'd') *va_arg(args, int*) = (int)value;
        else *va_arg(args, unsigned int*) = value;
        assigned++;
    }
    va_end(args);
    return failed && !assigned ? EOF : assigned;
}
