/* kmc-flags: -g */
#include "offroad_sound.h"
extern s32 gCreditsAvail, gCreditsNeeded, gCoins, gCredits, gExtraCredits;
extern s32 *gCoinSettings;
extern u32 *gCurrentTask;
extern s32 gPlayerCash[];
extern s16 gContinuePlayer;
extern void ArcadeStubCount(s32), ArcadeStubSet(s32, s32);

/* Spend the current cost from the player's funds (whole units in gCredits
   and gExtraCredits, change in gCoins); returns 0 when they can't afford it. */
s32 CreditsSpendCoins(void)
{
    u32 *child;
    s32 whole;

    if (gCreditsAvail >= gCreditsNeeded) {
        gCoins -= gCreditsNeeded;
        if (gCoins < 0) {
            gCredits--;
            if (gCredits < 0) {
                gExtraCredits += gCredits;
                gCredits = 0;
            }
            gCoins += gCoinSettings[5];
    }
    ArcadeStubCount(0x6A);
    whole = gCredits;
    gCreditsAvail = (whole + gExtraCredits) * gCoinSettings[5] + gCoins;
    ArcadeStubSet(0xF5, whole);
    ArcadeStubSet(0xF6, gCoins);
    ArcadeStubSet(0xF7, gExtraCredits);
    ArcadeStubCount(0x6D);
    gPlayerCash[gContinuePlayer] += 20;
    SoundPlay(0x43B);
    child = (u32 *)gCurrentTask[6];
    if (child) child[5] = 0;
    return 1;
    }
    return 0;
}
