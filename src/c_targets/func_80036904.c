/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern void TaskSetNext(u32 callback, s32 delay);
extern void AnnouncerPickLine(void);

/* Retry SoundPlayInOwnSlot(context word 7) each frame, accumulating elapsed time
   in word 8, until it yields a handle (kept in word 6). */
void AnnouncerStartLine(void)
{
    s32 handle = SoundPlayInOwnSlot(gCurrentTask[7]);

    gCurrentTask[6] = handle;
    if (handle == 0) {
        gCurrentTask[8] += gFrameTicks;
        TaskSetNext(gCurrentTask[1], 1);
        return;
    }
    TaskSetNext((u32)AnnouncerPickLine, 0);
}
