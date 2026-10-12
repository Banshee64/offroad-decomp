#include "offroad_scheduler_matching.h"
extern u32 D_800839CC[], D_800827F4[];
extern u8 D_801067D8[], D_801037C0[][104];
extern short D_80102250[];
extern int func_800605D0(void *, void *, u32), func_800602B0(void *);
extern void func_800440E8(u32, u32);
void func_8004DB7C(int index) {
    u32 id;
    if (!D_800839CC[index]) {
        D_800827F4[index] = 0;
#ifndef OFFROAD_HOST_TEST
        /* Preserve the ROM's empty branch delay slot after the clear. */
        __asm__ volatile("nop");
#endif
    } else {
        func_800605D0(D_801067D8, D_801037C0[index], index);
        func_800602B0(D_801037C0[index]);
        id = 0x5A000000 | ((u32)(index + 1) << 16);
        D_800827F4[index] = 0;
        D_80102250[index] = -1;
        func_800440E8(id, id);
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
