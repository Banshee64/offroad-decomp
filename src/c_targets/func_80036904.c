/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"
extern AnnouncerCtx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern void TaskSetNext(u32 callback, s32 delay);
extern void AnnouncerPickLine(void);

/* Retry SoundPlayInOwnSlot(line) each frame, accumulating elapsed time
   in lineTicks, until it yields a handle (kept in voice). */
void AnnouncerStartLine(void)
{
    s32 handle = SoundPlayInOwnSlot(gCurrentTask->line);

    gCurrentTask->voice = handle;
    if (handle == 0) {
        gCurrentTask->lineTicks += gFrameTicks;
        TaskSetNext(gCurrentTask->callback, 1);
        return;
    }
    TaskSetNext((u32)AnnouncerPickLine, 0);
}
