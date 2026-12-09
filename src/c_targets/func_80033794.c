/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 *gCurrentTask; /* current scheduler context */
extern s32 *gCoinSettings;
extern s32 gCredits, D_80101F58, gCoins;
extern s32 D_8009615C, D_800D4264, D_80101B08;
extern s32 gFrameTicks;
extern u32 gTextFlags; /* text flags */
extern u8 D_80094960;
extern s32 gFreePlay;
extern s32 D_800963B4, D_801021B8, gTextY, gTextLineHeight;
extern char D_800877F8[], D_80087804[], D_80087814[], D_80087820[], D_8008782C[];
extern s32 D_80094A60;
extern s32 gTextPalette, D_801032EC, D_8012C20C;
extern s32 gNumPlayers;
extern s16 D_8006DA14;
extern volatile u32 gPadInputPressed[];
extern s32 D_80103AB4;
extern s32 gPlayerCash[];
extern s32 D_800949AC;
extern void TextSetFont(s32);
extern void TextDraw(s32, s32, char *);
extern void TextDrawBonus(s32, s32, s32);
extern void func_80034524(void);
extern s32 CreditsSpend(void);
extern void ArcadeStubCount(s32);
extern void ArcadeStubSet(s32, s32);
extern void TaskSetNext(u32 callback, s32 delay);

/* Race HUD task: refresh the time values, blink the status message
   (context word 6 counts down, wrapping at -20 to 20), draw the score
   lines, and finish the race (sounds, add D_80094A60 to the player's
   total, stop the task) when CreditsSpend agrees after the time is up or
   the player pressed the 0x20 button. */
void ContinueStep(void)
{
    D_8009615C = gCredits + D_80101F58;
    D_80101B08 = (D_800D4264 - D_8009615C) * gCoinSettings[5] - gCoins;
    TextSetFont(0);
    gTextFlags |= 4;
    gCurrentTask[6] -= gFrameTicks;
    if (gCurrentTask[6] < -20) {
        gCurrentTask[6] = 20;
    }
    D_80094960 &= ~1;
    if (gCurrentTask[6] >= 0) {
        if (gFreePlay != 0 || D_8009615C >= D_800D4264) {
            TextDraw(D_800963B4, D_801021B8, D_800877F8);
            D_80094960 |= 1;
        } else if (D_80101B08 >= 2) {
            TextDraw(D_800963B4, D_801021B8, D_80087804);
        } else {
            TextDraw(D_800963B4, D_801021B8, D_80087814);
        }
    }
    TextDraw(D_800963B4, D_801021B8 + 35, D_80087820);
    if (D_80094A60 > 0) {
        gTextPalette = 64;
        TextDrawBonus(D_800963B4, gTextY + gTextLineHeight + 8, D_80094A60 * 10000);
    }
    gTextPalette = 32;
    D_801032EC = D_800963B4;
    D_8012C20C = gTextY + gTextLineHeight + 8;
    func_80034524();
    TextSetFont(1);
    gTextPalette = 96;
    gTextFlags |= 4;
    TextDraw(D_800963B4, D_801021B8 + 75, D_8008782C);
    TextSetFont(0);
    if (gFreePlay == 0 && gCurrentTask[5] < D_8009615C && CreditsSpend()) {
        goto finish;
    }
    if ((gNumPlayers == 2
         && ((D_8006DA14 == 0 && (gPadInputPressed[0] & 0x20)) || (D_8006DA14 == 1 && (gPadInputPressed[1] & 0x20))))
        || (gNumPlayers == 1 && (gPadInputPressed[0] & 0x20))) {
        gPadInputPressed[0] &= ~0x20;
        gPadInputPressed[1] &= ~0x20;
        if (CreditsSpend()) {
        finish:
            ArcadeStubCount(119);
            if (D_80103AB4 != 0) {
                ArcadeStubCount(121);
            }
            ArcadeStubSet(241, 1);
            ArcadeStubSet(174, 1);
            gPlayerCash[D_8006DA14] += D_80094A60;
            D_800949AC = 1;
            TaskSetNext(gCurrentTask[1], -1);
            return;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
