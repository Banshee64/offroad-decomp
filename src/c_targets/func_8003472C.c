/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern u8 gTextFreeRace[];
extern u8 gTextForFirstPlace[];
extern void TextSetFont(s32);

/* Draw the centred "free race" / "for first place" lines while task word 5
 * (counted down by gFrameTicks) is non-negative, then end the task. */
void HudFreeRaceStep(void)
{
    s32 remaining = TASK_CTX(u32)[5];

    if (remaining >= 0) {
        TASK_CTX(u32)[5] = remaining - gFrameTicks;
        TextSetFont(1);
        gTextPalette = 0x60;
        gTextFlags |= 4;
        TextDraw(0x100, 336, gTextFreeRace);
        TextDraw(0x100, gTextLineHeight + 336, gTextForFirstPlace);
        TextSetFont(0);
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    TaskSetNext(TASK_CTX(u32)[1], -1);
}
