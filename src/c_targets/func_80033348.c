/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gFreePlay;
extern s32 D_8009615C, D_800D4264;
extern s32 gCredits, D_80101F58, gCoins;
extern void ArcadeStubCount(s32), ArcadeStubSet(s32, s32);

/* Finish the race when the alternate mode (gFreePlay) is set or the total
   D_8009615C has reached D_800D4264: run the alternate step, or deduct the
   limit from the counter (moving a deficit to D_80101F58) and refresh the
   total, then display the three counters. Returns 1 when finished. The
   inner re-test of gFreePlay is retail's: jump threading only shortens the
   taken || branch. */
s32 CreditsSpend(void)
{
    if (gFreePlay != 0 || D_8009615C >= D_800D4264) {
        if (gFreePlay != 0) {
            ArcadeStubCount(0x6C);
        } else {
            gCredits -= D_800D4264;
            if (gCredits < 0) {
                D_80101F58 += gCredits;
                gCredits = 0;
            }
            ArcadeStubCount(0x6A);
            D_8009615C = gCredits + D_80101F58;
        }
        ArcadeStubSet(0xF5, gCredits);
        ArcadeStubSet(0xF6, gCoins);
        ArcadeStubSet(0xF7, D_80101F58);
        return 1;
    }
    return 0;
}
