#include "offroad_scheduler_matching.h"
extern u32 D_80095988[];
extern void func_800454B4(u32, u32 *, s32);
void func_800453FC(s32 axis)
{
    func_800454B4(0, D_80095988, axis);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
