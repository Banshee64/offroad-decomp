/* kmc-flags: -g */
#include "offroad_sound.h"

extern s32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern float gTextScale; /* text scale */
extern u32 gTextFlags;   /* text flags */
extern u8 gCabinetLamps;
extern s32 gFreePlay;
extern s32 gCreditsAvail;
extern s32 gCreditsNeeded;
extern u32 gCreditsTextX;
extern u32 gCreditsTextY;
extern u32 gCreditsTextFlags;
extern u32 gCreditsCountX;
extern u32 gCreditsCountY;
extern u32 gCreditsPromptSuffix;
extern s32 gCoinsNeeded;
extern s32 gPromptMsgEnabled;
extern s32 gPromptMsgTimer;
extern char gTextPressStart[];
extern char gTextInsertCoins[];
extern void TextSetFont(s32);
extern void TextDrawTruncated(char *, s32, u32, u32, u32);
extern void TextDrawIntSuffix(u32, u32, u32, u32);
extern void CreditsAuxDrawStub(void);
extern void HudDrawMessageLines(void);
extern void CreditsPromptHide(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Credits prompt, shown phase: counts down task word 6 and then hands over to
   CreditsPromptHide (re-arming the count at 30 and clearing bit 0 of
   gCabinetLamps). While running, either shows the gTextPressStart message (sound
   1209 once, sets bit 0 of gCabinetLamps) when gFreePlay is set or
   gCreditsAvail has reached gCreditsNeeded, or draws the counter at 13/16 scale
   followed by the gTextInsertCoins message. Then runs down the gPromptMsgTimer
   timer. */
void CreditsPromptShow(void)
{
    TextSetFont(1);
    gTextScale = 1.0f;
    if (gCurrentTask[6] <= 0) {
        gCurrentTask[6] = 30;
        gCabinetLamps &= ~1;
        TaskSetNext((u32)CreditsPromptHide, 0);
        return;
    }
    gCurrentTask[6] -= gFrameTicks;
    if (gFreePlay != 0 || gCreditsAvail >= gCreditsNeeded) {
        if (gCurrentTask[5] == 0) {
            gCurrentTask[5] = 1;
            SoundPlayInOwnSlot(1209);
        }
        TextDrawTruncated(gTextPressStart, 0, gCreditsTextX, gCreditsTextY, gCreditsTextFlags);
        gCabinetLamps |= 1;
    } else {
        gTextScale = 0.8125f;
        gTextFlags |= gCreditsTextFlags;
        TextDrawIntSuffix(gCreditsCountX, gCreditsCountY, gCreditsNeeded, gCreditsPromptSuffix);
        gTextScale = 1.0f;
        gTextFlags &= ~gCreditsTextFlags;
        if (gCoinsNeeded >= 2) {
            TextDrawTruncated(gTextInsertCoins, 0, gCreditsTextX, gCreditsTextY, gCreditsTextFlags);
        } else {
            TextDrawTruncated(gTextInsertCoins, 1, gCreditsTextX, gCreditsTextY, gCreditsTextFlags);
        }
    }
    CreditsAuxDrawStub();
    if (gPromptMsgEnabled == 0) {
        gPromptMsgTimer = 0;
    }
    if (gPromptMsgTimer != 0) {
        gPromptMsgTimer -= gFrameTicks;
        if (gPromptMsgTimer < 0) {
            gPromptMsgTimer = 0;
        }
        HudDrawMessageLines();
    }
    TextSetFont(0);
    TaskSetNext(gCurrentTask[1], 1);
}
