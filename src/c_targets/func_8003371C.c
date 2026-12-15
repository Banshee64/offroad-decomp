/* kmc-flags: -g */
#include "offroad_race.h"
extern void ContinueStep(void);
/* Continue screen task: store the available credits (gCredits +
 * gExtraCredits) in creditsAtStart and gCreditsAvail, 20 in blinkTimer, the
 * continue cost (coin setting 9) in gCreditsNeeded, then run ContinueStep. */
void ContinueTask(void)
{
    u32 cost, total;
    ContinueCtx *context;
    total = gCredits + gExtraCredits;
    cost = gCoinSettings[9];
    context = TASK_CTX(ContinueCtx);
    D_80101D58 = -1;
    context->creditsAtStart = total;
    context->blinkTimer = 20;
    gCreditsAvail = total;
    gCreditsNeeded = cost;
    TaskSetNext((u32)ContinueStep, 1);
}
