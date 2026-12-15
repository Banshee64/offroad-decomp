/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern float gTextScale;   /* text scale */
extern s32 gFreePlay;
extern u32 gCreditsTextFlags;
extern s32 gPromptMsgEnabled;
extern s32 gPromptMsgTimer;
extern void TextSetFont(s32);
extern void CreditsAuxDrawStub(void);
extern void HudDrawMessageLines(void);
extern void CreditsPromptShow(void);

/* Credits prompt, hidden phase: count task word 6 down by gFrameTicks, still
 * drawing the credit count when a game cannot start, and run down
 * gPromptMsgTimer; when it expires, toggle word 7, re-arm word 6 (30 or 60
 * by word 5) and go back to CreditsPromptShow. */
void CreditsPromptHide(void)
{
    s32 timeLeft;

    TextSetFont(1);
    gTextScale = 1.0f;
    timeLeft = TASK_CTX(u32)[6];
    if (timeLeft <= 0) {
        TASK_CTX(u32)[7] ^= 1;
        if (TASK_CTX(u32)[5] != 0) {
            TASK_CTX(u32)[6] = 30;
        } else {
            TASK_CTX(u32)[6] = 60;
        }
        TaskSetNext((u32)CreditsPromptShow, 0);
        return;
    }
    TASK_CTX(u32)[6] = timeLeft - gFrameTicks;
    if (gFreePlay == 0 && gCreditsAvail < gCreditsNeeded) {
        gTextScale = 0.8125f;
        gTextFlags |= gCreditsTextFlags;
        TextDrawIntSuffix(gCreditsCountX, gCreditsCountY, gCreditsNeeded, gCreditsPromptSuffix);
        gTextScale = 1.0f;
        gTextFlags &= ~gCreditsTextFlags;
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
    TaskSetNext(TASK_CTX(u32)[1], 1);
}
