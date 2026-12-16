/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"
extern s32 gCoins;
extern s32 gPlayerCash[];
extern s16 gContinuePlayer;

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
    ArcadeStubCount(AUDIT_PAID_CREDITS);
    whole = gCredits;
    gCreditsAvail = (whole + gExtraCredits) * gCoinSettings[5] + gCoins;
    ArcadeStubSet(AUDIT_CREDITS, whole);
    ArcadeStubSet(AUDIT_PARTIAL_CREDITS, gCoins);
    ArcadeStubSet(AUDIT_BONUS_CREDITS, gExtraCredits);
    ArcadeStubCount(AUDIT_SPEED_SHOP_CREDITS);
    gPlayerCash[gContinuePlayer] += 20;
    SoundPlay(0x43B);
    child = (u32 *)TASK_CTX(u32)[6];
    if (child) child[5] = 0;
    return 1;
    }
    return 0;
}
