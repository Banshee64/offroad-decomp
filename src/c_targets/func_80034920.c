/* kmc-flags: -g */
#include "offroad_race.h"
#include "offroad_draw.h"
extern u8 gTextJoin[];
extern u8 gTextNow[];
extern u8 gTextWaySuffix[];
extern void TextSetFont(s32);

/* Join-in prompt: blink "join" / "now" (blink counts down, re-armed to
 * 20 below -20) around the player count with the way suffix. */
void HudJoinNowStep(void)
{
    s32 remaining;

    TextSetFont(0);
    gTextFlags |= 4;
    remaining = TASK_CTX(RaceJoinTask)->blink - gFrameTicks;
    TASK_CTX(RaceJoinTask)->blink = remaining;
    if (remaining >= 0) {
        gTextPalette = 0x20;
        TextDraw(0x100, 0x9D, gTextJoin);
        TextDraw(0x100, 0xD9, gTextNow);
    } else if (remaining < -20) {
        TASK_CTX(RaceJoinTask)->blink = 20;
    }
    gTextPalette = 0x40;
    TextDrawIntSuffix(0x100, 0xBB, TASK_CTX(RaceJoinTask)->players, gTextWaySuffix);
    TextSetFont(0);
    TaskSetNext(TASK_CTX(RaceJoinTask)->callback, 1);
}
