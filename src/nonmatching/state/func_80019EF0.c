#include "offroad_dma_matching.h"
extern u32 D_8006DA10, D_800D5310[], D_80103BF0[];
extern s32 func_80019F80(u32 *);
extern void func_800475FC(s32, s32, float, u32);
void func_80019EF0(u32 index)
{
    u32 skip = (D_8006DA10 == 1) & (index == 1);
    if (!skip) {
        u32 *model = D_80103BF0 + D_800D5310[index] * 189;
        if (func_80019F80(model)) func_800475FC(0x123, 0xEF, 1.0f, index);
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
