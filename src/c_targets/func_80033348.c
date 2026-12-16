/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"

extern s32 gFreePlay;
extern s32 gCoins;

/* Finish the race when the alternate mode (gFreePlay) is set or the total
   gCreditsAvail has reached gCreditsNeeded: run the alternate step, or deduct the
   limit from the counter (moving a deficit to gExtraCredits) and refresh the
   total, then display the three counters. Returns 1 when finished. The
   inner re-test of gFreePlay is retail's: jump threading only shortens the
   taken || branch. */
s32 CreditsSpend(void)
{
    if (gFreePlay != 0 || gCreditsAvail >= gCreditsNeeded) {
        if (gFreePlay != 0) {
            ArcadeStubCount(AUDIT_FREE_PLAY_CREDITS);
        } else {
            gCredits -= gCreditsNeeded;
            if (gCredits < 0) {
                gExtraCredits += gCredits;
                gCredits = 0;
            }
            ArcadeStubCount(AUDIT_PAID_CREDITS);
            gCreditsAvail = gCredits + gExtraCredits;
        }
        ArcadeStubSet(AUDIT_CREDITS, gCredits);
        ArcadeStubSet(AUDIT_PARTIAL_CREDITS, gCoins);
        ArcadeStubSet(AUDIT_BONUS_CREDITS, gExtraCredits);
        return 1;
    }
    return 0;
}
