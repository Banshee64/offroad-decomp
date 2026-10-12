#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern s32 D_8012C2D0, D_800969AC;
extern volatile u32 D_800903BC[], D_801021FC[];
extern void func_80047104(void), func_8004719C(void);

void func_80047030(void)
{
    s32 elapsed = (s32)((u32)D_8012C2D0 + (u32)D_800969AC);
    D_8012C2D0 = elapsed;
    if (D_800903BC[0] & 0x200) {
        D_800903BC[0] &= ~0x200U;
        func_80047104();
    } else if ((D_801021FC[0] & 0x200) && elapsed >= 15) {
        func_80047104();
    } else if (!(D_800903BC[0] & 0x100)) {
        func_8004719C();
    } else {
        D_800903BC[0] &= ~0x100U;
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
