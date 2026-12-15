/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"

extern float gTextScale; /* text scale */
extern s32 gFreePlay;
extern u32 gCreditsTextFlags;
extern s32 gCoinsNeeded;
extern s32 gPromptMsgEnabled;
extern s32 gPromptMsgTimer;
extern char gTextPressStart[];
extern char gTextInsertCoins[];
extern void TextSetFont(s32);
extern void CreditsAuxDrawStub(void);
extern void HudDrawMessageLines(void);
extern void CreditsPromptHide(void);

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
    if (TASK_CTX(s32)[6] <= 0) {
        TASK_CTX(s32)[6] = 30;
        gCabinetLamps &= ~1;
        TaskSetNext((u32)CreditsPromptHide, 0);
        return;
    }
    TASK_CTX(s32)[6] -= gFrameTicks;
    if (gFreePlay != 0 || gCreditsAvail >= gCreditsNeeded) {
        if (TASK_CTX(s32)[5] == 0) {
            TASK_CTX(s32)[5] = 1;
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
    TaskSetNext(TASK_CTX(s32)[1], 1);
}
