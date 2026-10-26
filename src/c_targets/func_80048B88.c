/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 D_80105DA8[];
extern u32 *D_80103AFC;
extern void func_8004C7E4(u32, u32);
void func_80048B88(void)
{
    s32 i;
    for (i = 0; i < 256; i++) {
        u32 flags = D_80105DA8[i];
        if (flags & 1) {
            if (!(flags & 2)) {
                u32 * base;
                u32 *record;
                base = D_80103AFC;
                record = (u32 *)((unsigned long)(i * 16) + (unsigned long)base);
                func_8004C7E4((record[1] << 16) | 0x8000, 0x00ff8000);
                D_80105DA8[i] = 0;
            }
        }
    }
}
