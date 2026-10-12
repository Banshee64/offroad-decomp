#include "offroad_scheduler_matching.h"

extern void **D_8008182C;
extern s32 D_801038A4;
extern void func_80047458(void *handler);

/* Normalize a six-entry selection, publish it, then dispatch its handler. */
void func_800473C4(s32 index) {
#ifdef OFFROAD_HOST_TEST
    s32 normalized = index;
    void **table;
    void *handler;
#else
    register s32 normalized __asm__("$5") = index;
    register void **table __asm__("$3");
    register void *handler __asm__("$4");
#endif
    if (normalized >= 6) normalized -= 6;
    table = D_8008182C;
    handler = table[normalized];
    D_801038A4 = normalized;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : : "r"(normalized));
#endif
    func_80047458(handler);
#ifndef OFFROAD_HOST_TEST
    SCHEDULER_VOID_RETURN_BARRIER();
#endif
}
SCHEDULER_RETURN_TAIL();
