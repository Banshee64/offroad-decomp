/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCoinSettings, *gCurrentTask;
extern u32 gCredits, gExtraCredits;
extern u32 D_80101D58; /* write-only: set to -1 here and in 80033BDC, never read */
extern u32 gCreditsAvail, gCreditsNeeded;
extern void ContinueStep(void), TaskSetNext(u32, s32);
void ContinueTask(void)
{
    u32 cost, total;
    u32 *context;
    total = gCredits + gExtraCredits;
    cost = gCoinSettings[9];
    context = gCurrentTask;
    D_80101D58 = -1;
    context[5] = total;
    context[6] = 20;
    gCreditsAvail = total;
    gCreditsNeeded = cost;
    TaskSetNext((u32)ContinueStep, 1);
}
