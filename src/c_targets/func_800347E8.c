/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gFrameTicks;
extern s32 gNewRecordRank;
extern s32 gTextFlags;
extern s32 gTextPalette;
extern u8 gTextNewTrackRecord[];
extern u8 gTextNewHotDriver[];
extern void TextSetFont(s32);
extern void TextDraw(s32, s32, void *);

void HudNewRecordStep(void)
{
    s32 remaining = gCurrentTask[5] - gFrameTicks;

    gCurrentTask[5] = remaining;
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
        gCurrentTask[5] = 20;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
