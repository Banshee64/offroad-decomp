#include "offroad_scheduler_matching.h"

extern u8 D_80103338[4][10];
extern u8 D_80096134, D_80096135;
extern u32 D_80097120, D_80097124, D_8006D008;

void func_80010FB0(void) {
    int i;
#ifdef OFFROAD_HOST_TEST
    u8 count, *destination;
#else
    register u8 count __asm__("$3");
    register u8 *destination __asm__("$2");
#endif
    for (i = 0; i < 4; i++) {
        D_80103338[i][0] = 15;
        D_80103338[i][1] = 13;
        D_80103338[i][2] = 2;
        D_80103338[i][3] = 0;
        D_80103338[i][4] = 1;
        D_80103338[i][5] = 6;
        D_80103338[i][6] = 8;
        D_80103338[i][7] = 5;
        D_80103338[i][8] = 7;
        D_80103338[i][9] = 4;
    }
    D_80096135 = 4;
    __asm__ volatile("" : : : "memory");
    count = D_80096135;
    D_80097124 = 0x00400000;
    D_80097120 = 0x00400000;
    destination = &D_80096134;
    *destination = count;
    D_8006D008 = 0;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(destination));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

/* Adjacent return-only entry; boundary ownership still needs review. */
void func_800110A8(void) {}
