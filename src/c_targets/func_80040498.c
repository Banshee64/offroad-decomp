#include "offroad_scheduler_matching.h"

extern s32 D_8009714C;
extern void func_800404C4(void *context);

/* Alternate scan stride for the shared context-processing helper. */
void func_80040498(void *context) {
    D_8009714C = 0x18;
#ifndef OFFROAD_HOST_TEST
    /* Keep the store before the intentionally empty call delay slot. */
    __asm__ volatile("nop" : : : "memory");
#endif
    func_800404C4(context);
    SCHEDULER_VOID_RETURN_BARRIER();
}

SCHEDULER_RETURN_TAIL();
