#include "offroad_types.h"

extern u32 D_80084A7C;

void func_800513F0(void)
{
    register u32 *state __asm__("$2");
    register u32 current __asm__("$14");
    register u32 one __asm__("$15");

    state = &D_80084A7C;
    current = *state;
    one = 1;
    __asm__ volatile("" : : "r"(one));
    if (current == 0) {
        *state = one;
    }
}
