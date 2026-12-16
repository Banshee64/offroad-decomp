/* kmc-flags: -g */
#include "offroad_race.h"
#include "offroad_draw.h"

extern s32 gCoins;
extern s32 gCoinsNeeded;
extern s32 gFreePlay;
extern char gTextPressA[], gTextContinueInsertCoins[], gTextInsertCoin[], gTextToContinue[], gTextPressBToExit[];
extern s32 gContinueBonus;
extern s16 gContinuePlayer;
extern s32 gRaceTimeExpired;
extern s32 gPlayerCash[];
extern s32 gContinuing;
extern void TextSetFont(s32);
extern void TextDrawBonus(s32, s32, s32);
extern void CreditsAuxDrawStub(void);
extern s32 CreditsSpend(void);

/* Continue screen step: refresh the credit and coin counts, blink the
   prompt (blinkTimer counts down by gFrameTicks and wraps from -20 to 20;
   shown while >= 0), draw the continue texts and bonus, and call the empty
   stub CreditsAuxDrawStub. Continue (arcade counters, add gContinueBonus to the
   player's cash, set gContinuing, end the task) when a credit arrived since
   the task started and CreditsSpend agrees, or when the continuing player
   presses button 0x20 and CreditsSpend agrees. */
void ContinueStep(void)
{
    gCreditsAvail = gCredits + gExtraCredits;
    gCoinsNeeded = (gCreditsNeeded - gCreditsAvail) * gCoinSettings[5] - gCoins;
    TextSetFont(0);
    gTextFlags |= 4;
    TASK_CTX(ContinueCtx)->blinkTimer -= gFrameTicks;
    if (TASK_CTX(ContinueCtx)->blinkTimer < -20) {
        TASK_CTX(ContinueCtx)->blinkTimer = 20;
    }
    gCabinetLamps &= ~1;
    if (TASK_CTX(ContinueCtx)->blinkTimer >= 0) {
        if (gFreePlay != 0 || gCreditsAvail >= gCreditsNeeded) {
            TextDraw(gCreditsTextX, gCreditsTextY, gTextPressA);
            gCabinetLamps |= 1;
        } else if (gCoinsNeeded >= 2) {
            TextDraw(gCreditsTextX, gCreditsTextY, gTextContinueInsertCoins);
        } else {
            TextDraw(gCreditsTextX, gCreditsTextY, gTextInsertCoin);
        }
    }
    TextDraw(gCreditsTextX, gCreditsTextY + 35, gTextToContinue);
    if (gContinueBonus > 0) {
        gTextPalette = 64;
        TextDrawBonus(gCreditsTextX, gTextY + gTextLineHeight + 8, gContinueBonus * 10000);
    }
    gTextPalette = 32;
    gCreditsAuxX = gCreditsTextX;
    gCreditsAuxY = gTextY + gTextLineHeight + 8;
    CreditsAuxDrawStub();
    TextSetFont(1);
    gTextPalette = 96;
    gTextFlags |= 4;
    TextDraw(gCreditsTextX, gCreditsTextY + 75, gTextPressBToExit);
    TextSetFont(0);
    if (gFreePlay == 0 && TASK_CTX(ContinueCtx)->creditsAtStart < gCreditsAvail && CreditsSpend()) {
        goto finish; /* shared tail: retail has one copy of the continue block */
    }
    if ((gNumPlayers == 2
         && ((gContinuePlayer == 0 && (gPadInputPressed[0] & 0x20)) || (gContinuePlayer == 1 && (gPadInputPressed[1] & 0x20))))
        || (gNumPlayers == 1 && (gPadInputPressed[0] & 0x20))) {
        gPadInputPressed[0] &= ~0x20;
        gPadInputPressed[1] &= ~0x20;
        if (CreditsSpend()) {
        finish:
            ArcadeStubCount(AUDIT_TOTAL_CONTINUES);
            if (gRaceTimeExpired != 0) {
                ArcadeStubCount(AUDIT_CONTINUES_ON_EXPIRED_RACES);
            }
            ArcadeStubSet(AUDIT_GAME_IN_PROGRESS, 1);
            ArcadeStubSet(174, 1);
            gPlayerCash[gContinuePlayer] += gContinueBonus;
            gContinuing = 1;
            TaskSetNext(TASK_CTX(ContinueCtx)->callback, -1);
            return;
        }
    }
    TaskSetNext(TASK_CTX(ContinueCtx)->callback, 1);
}
