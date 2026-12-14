/* kmc-flags: -g */
#include "offroad_race.h"
extern u32 *gCoinSettings;
extern ContinueCtx *gCurrentTask;
extern u32 gCredits, gExtraCredits;
extern u32 D_80101D58; /* write-only: set to -1 here and in CreditsStartWatchTask, never read */
extern u32 gCreditsAvail, gCreditsNeeded;
extern void ContinueStep(void), TaskSetNext(u32, s32);
/* Continue screen task: store the available credits (gCredits +
 * gExtraCredits) in creditsAtStart and gCreditsAvail, 20 in blinkTimer, the
 * continue cost (coin setting 9) in gCreditsNeeded, then run ContinueStep. */
void ContinueTask(void)
{
    u32 cost, total;
    ContinueCtx *context;
    total = gCredits + gExtraCredits;
    cost = gCoinSettings[9];
    context = gCurrentTask;
    D_80101D58 = -1;
    context->creditsAtStart = total;
    context->blinkTimer = 20;
    gCreditsAvail = total;
    gCreditsNeeded = cost;
    TaskSetNext((u32)ContinueStep, 1);
}
