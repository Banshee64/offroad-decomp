#include "offroad_types.h"

typedef struct {
    s16 field00;
    s16 field02;
    s16 field04;
    s16 field06;
    s16 field08;
    u8 pad0A[2];
    float value0C;
} OffroadRuntimeSlot;

extern OffroadRuntimeSlot D_80103380[];

/* Initialize the six runtime slots consumed by the adjacent state update. */
void func_80046E3C(void) {
    s32 index;
#ifdef OFFROAD_HOST_TEST
    s16 negative = -1;
    float one = 1.0f;
#else
    register s16 negative __asm__("$4") = -1;
    register float one __asm__("$f0") = 1.0f;
    __asm__ volatile("nop" : : "f"(one));
#endif
    for (index = 0; index < 6; index++) {
        D_80103380[index].field00 = 0;
        D_80103380[index].field04 = 0;
        D_80103380[index].field02 = negative;
        D_80103380[index].field06 = 0;
        D_80103380[index].field08 = 0;
        D_80103380[index].value0C = one;
    }
}
