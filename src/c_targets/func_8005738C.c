#include "offroad_scheduler_matching.h"

extern int D_80084B24, D_80084B30;

void func_8005738C(void) {
#ifdef OFFROAD_HOST_TEST
    D_80084B30 = 0;
    D_80084B24 = 1;
#else
    register int *base __asm__("$1");
    register int one __asm__("$14");
    __asm__ volatile("lui %0, 0x8008" : "=r"(base));
    base[0x4B30 / sizeof(*base)] = 0;
    __asm__ volatile("lui %0, 0x8008" : "=r"(base));
    one = 1;
    base[0x4B24 / sizeof(*base)] = one;
#endif
}
