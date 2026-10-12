#include "offroad_scheduler_matching.h"

extern s32 D_80090428;
extern s32 D_8012C2D0;
extern s32 D_8015E5B8;
extern void func_80046ED0(void);

/* Advance the bounded runtime parameter, clear its pending flag, then update state. */
void func_80047104(void) {
#ifdef OFFROAD_HOST_TEST
    s32 raw = D_80090428;
    s32 value = raw + 8;
#else
    register s32 raw __asm__("$2") = D_80090428;
    register s32 value __asm__("$4") = raw + 8;
#endif
    D_8012C2D0 = 0;
    if (value >= 0x100) value = 0xFF;
    D_8015E5B8 = value;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : : "r"(value));
#endif
    func_80046ED0();
#ifndef OFFROAD_HOST_TEST
    SCHEDULER_VOID_RETURN_BARRIER();
#endif
}
SCHEDULER_RETURN_TAIL();
