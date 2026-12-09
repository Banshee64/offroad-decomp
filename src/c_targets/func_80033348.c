/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gFreePlay;
extern s32 gCreditsAvail, gCreditsNeeded;
extern s32 gCredits, gExtraCredits, gCoins;
extern void ArcadeStubCount(s32), ArcadeStubSet(s32, s32);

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
            ArcadeStubCount(0x6C);
        } else {
            gCredits -= gCreditsNeeded;
            if (gCredits < 0) {
                gExtraCredits += gCredits;
                gCredits = 0;
            }
            ArcadeStubCount(0x6A);
            gCreditsAvail = gCredits + gExtraCredits;
        }
        ArcadeStubSet(0xF5, gCredits);
        ArcadeStubSet(0xF6, gCoins);
        ArcadeStubSet(0xF7, gExtraCredits);
        return 1;
    }
    return 0;
}
