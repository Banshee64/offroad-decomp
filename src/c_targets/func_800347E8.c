/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern s32 gNewRecordRank;
extern u8 gTextNewTrackRecord[];
extern u8 gTextNewHotDriver[];
extern void TextSetFont(s32);

/* Blink "new track record" (record rank 0) or "new hot driver" at the top of
 * the screen: shown while task word 5 >= 0, re-armed to 20 below -10. */
void HudNewRecordStep(void)
{
    s32 remaining = TASK_CTX(u32)[5] - gFrameTicks;

    TASK_CTX(u32)[5] = remaining;
    if (remaining >= 0) {
        TextSetFont(1);
        gTextPalette = 0x20;
        gTextFlags |= 4;
        if (gNewRecordRank == 0) {
            TextDraw(0x100, 82, gTextNewTrackRecord);
        } else {
            TextDraw(0x100, 82, gTextNewHotDriver);
        }
        TextSetFont(0);
    } else if (remaining < -10) {
        TASK_CTX(u32)[5] = 20;
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}
