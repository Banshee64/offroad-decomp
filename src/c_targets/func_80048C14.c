#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u8 D_80105DA8[];
extern u32 *D_80103AFC;
extern void func_800493CC(u32, u32);
void func_80048C14(void)
{
    s32 i;
    for (i = 0; i < 256; i++) {
        u32 flags = D_80105DA8[i];
        if (flags & 2) {
            if (!(flags & 1)) {
                SCHEDULER_RESULT(u32 *, record);
                record = (u32 *)((unsigned long)(i * 16) + (unsigned long)D_80103AFC);
#ifndef OFFROAD_HOST_TEST
                __asm__ volatile("" : "=r"(record) : "0"(record));
#endif
                func_800493CC(record[3], record[1]);
            }
            D_80105DA8[i] = 1;
        }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
