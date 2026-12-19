extern "C" {
#include "user/lib/stdio.h"
}

int main(void) {
    for (;;) {
        int a = 0;
        int b = 0;
        printf("input first number: ");
        if (scanf("%d", &a) != 1) return 1;
        printf("input second number: ");
        if (scanf("%d", &b) != 1) return 1;
        printf("%d + %d = %d\n", a, b, a + b);
    }
}
