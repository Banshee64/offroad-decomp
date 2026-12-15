/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern u32 gCreditsTextFlags;
extern char gTextInsert[], gTextCoins[];
extern float gTextScale;
extern void TextSetFont(s32);

/* While the context timer (word 5) runs, draw the countdown panel and its two
   captions, then count the timer down by the frame delta; always reschedule
   the context callback. */
void CreditsInsertCoinsStep(void)
{
    if ((s32)TASK_CTX(u32)[5] > 0) {
        TextSetFont(1);
        gTextScale = 0.8125f;
        gTextFlags |= gCreditsTextFlags;
        TextDrawIntSuffix(gCreditsCountX, gCreditsCountY, TASK_CTX(u32)[6], gCreditsPromptSuffix);
        TextSetFont(0);
        gTextFlags |= 4;
        gTextScale = 1.5f;
        TextDraw(366, 114, gTextInsert);
        TextDraw(366, 166, gTextCoins);
        gTextFlags &= ~4;
        gTextScale = 1.0f;
        TASK_CTX(u32)[5] -= gFrameTicks;
        if ((s32)TASK_CTX(u32)[5] < 0)
            TASK_CTX(u32)[5] = 0;
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}
