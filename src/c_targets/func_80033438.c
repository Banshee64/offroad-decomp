/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask;
extern u32 D_8015E638, D_80105EE0, D_80105D80, D_80088298, gTextFlags, gFrameTicks;
extern char D_800877E8[], D_800877F0[];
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
        gTextFlags |= D_80105D80;
        TextDrawIntSuffix(D_8015E638, D_80105EE0, gCurrentTask[6], D_80088298);
        TextSetFont(0);
        gTextFlags |= 4;
        gTextScale = 1.5f;
        TextDraw(366, 114, D_800877E8);
        TextDraw(366, 166, D_800877F0);
        gTextFlags &= ~4;
        gTextScale = 1.0f;
        gCurrentTask[5] -= gFrameTicks;
        if ((s32)gCurrentTask[5] < 0)
            gCurrentTask[5] = 0;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
