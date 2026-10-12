#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u8 D_80105DA8[];
extern u32 *D_80103AFC;
extern void func_8004C7E4(u32, u32);
void func_80048B88(void)
{
    s32 i;
    for (i = 0; i < 256; i++) {
        u32 flags = D_80105DA8[i];
        if (flags & 1) {
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=r"(flags) : "0"(flags));
#endif
            if (!(flags & 2)) {
                SCHEDULER_RESULT(u32 *, base);
#ifdef OFFROAD_HOST_TEST
                u32 *record;
#else
                register u32 *record __asm__("$3");
#endif
                base = D_80103AFC;
#ifndef OFFROAD_HOST_TEST
                __asm__ volatile("" : "=r"(base) : "0"(base));
#endif
                record = (u32 *)((unsigned long)(i * 16) + (unsigned long)base);
#ifndef OFFROAD_HOST_TEST
                __asm__ volatile("" : "=r"(record) : "0"(record));
#endif
                func_8004C7E4((record[1] << 16) | 0x8000, 0x00ff8000);
                D_80105DA8[i] = 0;
            }
        }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
