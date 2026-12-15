/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"
extern void AnnouncerPickLine(void);

/* Retry SoundPlayInOwnSlot(line) each frame, accumulating elapsed time
   in lineTicks, until it yields a handle (kept in voice). */
void AnnouncerStartLine(void)
{
    s32 handle = SoundPlayInOwnSlot(TASK_CTX(AnnouncerCtx)->line);

    TASK_CTX(AnnouncerCtx)->voice = handle;
    if (handle == 0) {
        TASK_CTX(AnnouncerCtx)->lineTicks += gFrameTicks;
        TaskSetNext(TASK_CTX(AnnouncerCtx)->callback, 1);
        return;
    }
    TaskSetNext((u32)AnnouncerPickLine, 0);
}
