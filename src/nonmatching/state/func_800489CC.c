#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern s32 D_8006DA10;
extern u32 D_80096A48[], D_80105978[];
extern void func_80048A50(u32, s32, u32), func_80048C14(void);
void func_800489CC(void)
{
    s32 i;
    for (i = 0; i < D_8006DA10; i++)
        func_80048A50(D_80096A48[i], i, D_80105978[i]);
    func_80048C14();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
