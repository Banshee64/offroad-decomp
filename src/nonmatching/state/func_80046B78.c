#include "offroad_dma_matching.h"
extern s32 func_800469E0(s32);
extern void func_8004DC50(s32, s32, s32, s32, s32, s32, s32, s32, s32);
void func_80046B78(s32 id)
{
    s32 handle = func_800469E0(id);
    if (handle != -1) func_8004DC50(handle, 10, 6, 2, 1, 1, 1, 1, 1);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
