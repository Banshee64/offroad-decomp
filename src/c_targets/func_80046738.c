#include "offroad_types.h"

extern u32 D_80101D6C;
extern float D_80080720[];

/* Read one sample from the 1024-entry ring and advance its cursor. */
float func_80046738(void) {
#ifdef OFFROAD_HOST_TEST
    u32 index = D_80101D6C;
#else
    register u32 index __asm__("$2") = D_80101D6C;
#endif
    float sample = D_80080720[index];
    index = (index + 1) & 0x3FF;
    D_80101D6C = index;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : : "r"(index));
#endif
    return sample;
}
