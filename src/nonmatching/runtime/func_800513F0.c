#include "offroad_types.h"
extern volatile s32 D_80084A7C;

void func_800513F0(void)
{
    register s32 *state __asm__("$2") = &D_80084A7C;
    register s32 value __asm__("$14");
    register s32 one __asm__("$15");
    value = *state;
    one = 1;
    __asm__ volatile("" : "=r"(value), "=r"(one) : "0"(value), "1"(one));
    if (value != 0) {
        __asm__ volatile("" : : : "memory");
    } else {
        *state = one;
    }
}
