#include "offroad_scheduler_matching.h"

extern void func_800514B8(s32 state);
extern void func_8005C2FC(void *context);
extern u8 D_8008B524[];

void func_80050F80(void)
{
    func_800514B8(1);
    func_8005C2FC(D_8008B524);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
