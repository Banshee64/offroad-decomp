#include "offroad_scheduler_matching.h"
extern u32 D_801067B8[];
extern void func_800454B4(u32, u32 *, s32);
void func_80045454(s32 axis)
{
    func_800454B4(0, D_801067B8, axis);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
