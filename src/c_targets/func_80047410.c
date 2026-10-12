#include "offroad_scheduler_matching.h"

extern void **D_8008182C;
extern u8 D_800D5927;
extern void func_80047A08(void *handler, u8 mode);

/* Normalize a six-entry selection and dispatch it with the active mode. */
void func_80047410(s32 index) {
#ifdef OFFROAD_HOST_TEST
    void **table;
    u8 mode;
    void *handler;
#else
    register void **table __asm__("$3");
    register u32 address __asm__("$2");
    register u8 mode __asm__("$5");
    register void *handler __asm__("$4");
#endif
    if (index >= 6) index -= 6;
    table = D_8008182C;
#ifdef OFFROAD_HOST_TEST
    mode = D_800D5927;
    handler = table[index];
#else
    __asm__ volatile("sll %0,%1,2" : "=r"(address) : "r"(index));
    mode = D_800D5927;
    address += (u32)table;
    handler = *(void **)address;
#endif
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : : "r"(handler));
#endif
    func_80047A08(handler, mode);
#ifndef OFFROAD_HOST_TEST
    SCHEDULER_VOID_RETURN_BARRIER();
#endif
}
SCHEDULER_RETURN_TAIL();
