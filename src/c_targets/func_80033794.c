/* kmc-flags: -g */
#include "offroad_race.h"

extern ContinueCtx *gCurrentTask; /* current scheduler context */
extern s32 *gCoinSettings;
extern s32 gCredits, gExtraCredits, gCoins;
extern s32 gCreditsAvail, gCreditsNeeded, gCoinsNeeded;
extern s32 gFrameTicks;
extern u32 gTextFlags; /* text flags */
extern u8 gCabinetLamps;
extern s32 gFreePlay;
extern s32 gCreditsTextX, gCreditsTextY, gTextY, gTextLineHeight;
extern char gTextPressA[], gTextContinueInsertCoins[], gTextInsertCoin[], gTextToContinue[], gTextPressBToExit[];
extern s32 gContinueBonus;
extern s32 gTextPalette, gCreditsAuxX, gCreditsAuxY;
extern s32 gNumPlayers;
extern s16 gContinuePlayer;
extern volatile u32 gPadInputPressed[];
extern s32 gRaceTimeExpired;
extern s32 gPlayerCash[];
extern s32 gContinuing;
extern void TextSetFont(s32);
extern void TextDraw(s32, s32, char *);
extern void TextDrawBonus(s32, s32, s32);
extern void CreditsAuxDrawStub(void);
extern s32 CreditsSpend(void);
extern void ArcadeStubCount(s32);
extern void ArcadeStubSet(s32, s32);
extern void TaskSetNext(u32 callback, s32 delay);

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
    gCurrentTask->blinkTimer -= gFrameTicks;
    if (gCurrentTask->blinkTimer < -20) {
        gCurrentTask->blinkTimer = 20;
    }
    gCabinetLamps &= ~1;
    if (gCurrentTask->blinkTimer >= 0) {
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
    if (gFreePlay == 0 && gCurrentTask->creditsAtStart < gCreditsAvail && CreditsSpend()) {
        goto finish; /* shared tail: retail has one copy of the continue block */
    }
    if ((gNumPlayers == 2
         && ((gContinuePlayer == 0 && (gPadInputPressed[0] & 0x20)) || (gContinuePlayer == 1 && (gPadInputPressed[1] & 0x20))))
        || (gNumPlayers == 1 && (gPadInputPressed[0] & 0x20))) {
        gPadInputPressed[0] &= ~0x20;
        gPadInputPressed[1] &= ~0x20;
        if (CreditsSpend()) {
        finish:
            ArcadeStubCount(119);
            if (gRaceTimeExpired != 0) {
                ArcadeStubCount(121);
            }
            ArcadeStubSet(241, 1);
            ArcadeStubSet(174, 1);
            gPlayerCash[gContinuePlayer] += gContinueBonus;
            gContinuing = 1;
            TaskSetNext(gCurrentTask->callback, -1);
            return;
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
