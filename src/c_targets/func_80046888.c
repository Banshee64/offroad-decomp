#include "offroad_types.h"

extern u32 D_80102238;
extern float D_80080720[];

/* Read one sample from the second 1024-entry ring and advance its cursor. */
float func_80046888(void) {
#ifdef OFFROAD_HOST_TEST
    u32 index = D_80102238;
#else
    register u32 index __asm__("$2") = D_80102238;
#endif
    float sample = D_80080720[index];
    index = (index + 1) & 0x3FF;
    D_80102238 = index;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : : "r"(index));
#endif
    return sample;
}
