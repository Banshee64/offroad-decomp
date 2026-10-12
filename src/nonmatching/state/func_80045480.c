#include "offroad_scheduler_matching.h"
extern u32 D_800970B0[], D_8007F994;
extern void func_800454B4(u32, u32 *, s32);
void func_80045480(s32 axis)
{
    func_800454B4(D_8007F994, D_800970B0, axis);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
