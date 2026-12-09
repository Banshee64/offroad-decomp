/* kmc-flags: -g */
#include "offroad_sound.h"
extern s32 D_8009615C, D_800D4264, gCoins, gCredits, D_80101F58;
extern s32 *gCoinSettings;
extern u32 *gCurrentTask;
extern s32 gPlayerCash[];
extern s16 D_8006DA14;
extern void ArcadeStubCount(s32), ArcadeStubSet(s32, s32);

/* Spend the current cost from the player's funds (whole units in gCredits
   and D_80101F58, change in gCoins); returns 0 when they can't afford it. */
s32 CreditsSpendCoins(void)
{
    u32 *child;
    s32 whole;

    if (D_8009615C >= D_800D4264) {
        gCoins -= D_800D4264;
        if (gCoins < 0) {
            gCredits--;
            if (gCredits < 0) {
                D_80101F58 += gCredits;
                gCredits = 0;
            }
            gCoins += gCoinSettings[5];
    }
    ArcadeStubCount(0x6A);
    whole = gCredits;
    D_8009615C = (whole + D_80101F58) * gCoinSettings[5] + gCoins;
    ArcadeStubSet(0xF5, whole);
    ArcadeStubSet(0xF6, gCoins);
    ArcadeStubSet(0xF7, D_80101F58);
    ArcadeStubCount(0x6D);
    gPlayerCash[D_8006DA14] += 20;
    SoundPlay(0x43B);
    child = (u32 *)gCurrentTask[6];
    if (child) child[5] = 0;
    return 1;
    }
    return 0;
}
