#include "offroad_scheduler_matching.h"

extern int D_8008B6B0[2];

void func_800573BC(int value) {
#ifdef OFFROAD_HOST_TEST
    register int *values = D_8008B6B0;
#else
    register unsigned int base __asm__("$3");
    register int *values __asm__("$2");
    __asm__ volatile("lui %0, 0x8009" : "=r"(base));
    __asm__ volatile("addiu %0, %1, -0x4950" : "=r"(values) : "r"(base));
#endif
    values[0] = value;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(values) : "0"(values) : "memory");
#endif
    values[1] = value;
}
