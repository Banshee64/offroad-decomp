/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCoinSettings, *gCurrentTask;
extern u32 gCredits, D_80101F58;
extern u32 D_80101D58, D_8009615C, D_800D4264;
extern void ContinueStep(void), TaskSetNext(u32, s32);
void ContinueTask(void)
{
    u32 cost, total;
    u32 *context;
    total = gCredits + D_80101F58;
    cost = gCoinSettings[9];
    context = gCurrentTask;
    D_80101D58 = -1;
    context[5] = total;
    context[6] = 20;
    D_8009615C = total;
    D_800D4264 = cost;
    TaskSetNext((u32)ContinueStep, 1);
}
