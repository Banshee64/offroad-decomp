#include "offroad_types.h"

extern u8 D_80084CE4;

/* Store the status byte while retaining the original argument home slot. */
void func_800534E4(u8 value)
{
#ifndef OFFROAD_HOST_TEST
    register u32 base __asm__("$1");

    __asm__ volatile("lui %0, 0x8008" : "=r"(base));
    __asm__ volatile("sw %0, 0($29)" : : "r"(value) : "memory");
    *(u8 *)(base + 0x4CE4) = value;
#else
    D_80084CE4 = value;
#endif
}
