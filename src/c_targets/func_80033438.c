/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask;
extern u32 gCreditsCountX, gCreditsCountY, gCreditsTextFlags, gCreditsPromptSuffix, gTextFlags, gFrameTicks;
extern char gTextInsert[], gTextCoins[];
extern float gTextScale;
extern void TextSetFont(s32), TextDrawIntSuffix(u32, u32, u32, u32), TextDraw(s32, s32, char *), TaskSetNext(u32, s32);

/* While the context timer (word 5) runs, draw the countdown panel and its two
   captions, then count the timer down by the frame delta; always reschedule
   the context callback. */
void CreditsInsertCoinsStep(void)
{
    if ((s32)gCurrentTask[5] > 0) {
        TextSetFont(1);
        gTextScale = 0.8125f;
        gTextFlags |= gCreditsTextFlags;
        TextDrawIntSuffix(gCreditsCountX, gCreditsCountY, gCurrentTask[6], gCreditsPromptSuffix);
        TextSetFont(0);
        gTextFlags |= 4;
        gTextScale = 1.5f;
        TextDraw(366, 114, gTextInsert);
        TextDraw(366, 166, gTextCoins);
        gTextFlags &= ~4;
        gTextScale = 1.0f;
        gCurrentTask[5] -= gFrameTicks;
        if ((s32)gCurrentTask[5] < 0)
            gCurrentTask[5] = 0;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
