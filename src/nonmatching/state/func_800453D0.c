#include "offroad_scheduler_matching.h"
extern u32 D_800970C4[];
extern void func_800454B4(u32, u32 *, s32);
void func_800453D0(s32 axis)
{
    func_800454B4(0, D_800970C4, axis);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
