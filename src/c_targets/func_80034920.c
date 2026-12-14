/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gFrameTicks;
extern s32 gTextFlags;
extern s32 gTextPalette;
extern u8 gTextJoin[];
extern u8 gTextNow[];
extern u8 gTextWaySuffix[];
extern void TextSetFont(s32);
extern void TextDraw(s32, s32, void *);
extern void TextDrawIntSuffix(s32, s32, s32, void *);

/* Join-in prompt: blink "join" / "now" (task word 5 counts down, re-armed to
 * 20 below -20) around the count in word 6 with the way suffix. */
void HudJoinNowStep(void)
{
    s32 remaining;

    TextSetFont(0);
    gTextFlags |= 4;
    remaining = gCurrentTask[5] - gFrameTicks;
    gCurrentTask[5] = remaining;
    if (remaining >= 0) {
        gTextPalette = 0x20;
        TextDraw(0x100, 0x9D, gTextJoin);
        TextDraw(0x100, 0xD9, gTextNow);
    } else if (remaining < -20) {
        gCurrentTask[5] = 20;
    }
    gTextPalette = 0x40;
    TextDrawIntSuffix(0x100, 0xBB, gCurrentTask[6], gTextWaySuffix);
    TextSetFont(0);
    TaskSetNext(gCurrentTask[1], 1);
}
