#include "offroad_scheduler_matching.h"
extern s32 D_8008DF3C;
extern void *D_8008DF48;
extern void func_8005746C(void *);

void func_8005B668(void)
{
#ifdef OFFROAD_HOST_TEST
    s32 count;
    s32 one = 1;
#else
    register s32 count __asm__("$2");
    register s32 one __asm__("$1") = 1;
#endif
    count = D_8008DF3C;
    if (count == one) {
        func_8005746C(D_8008DF48);
        count = D_8008DF3C;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : "=r"(count) : "0"(count));
#endif
    }
    if (count > 0) D_8008DF3C = count - 1;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
