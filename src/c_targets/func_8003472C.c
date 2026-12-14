/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gTextLineHeight;
extern s32 gTextFlags;
extern s32 gTextPalette;
extern u8 gTextFreeRace[];
extern u8 gTextForFirstPlace[];
extern void TextSetFont(s32);
extern void TextDraw(s32, s32, void *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Draw the centred "free race" / "for first place" lines while task word 5
 * (counted down by gFrameTicks) is non-negative, then end the task. */
void HudFreeRaceStep(void)
{
    s32 remaining = gCurrentTask[5];

    if (remaining >= 0) {
        gCurrentTask[5] = remaining - gFrameTicks;
        TextSetFont(1);
        gTextPalette = 0x60;
        gTextFlags |= 4;
        TextDraw(0x100, 336, gTextFreeRace);
        TextDraw(0x100, gTextLineHeight + 336, gTextForFirstPlace);
        TextSetFont(0);
        TaskSetNext(gCurrentTask[1], 1);
        return;
    }
    TaskSetNext(gCurrentTask[1], -1);
}
