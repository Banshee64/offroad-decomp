/* kmc-flags: -g */
/* Meant to turn the music back up by 4 per step after a sound zone turned it
   down. SoundSetVolume scales the raised by the music volume before storing it
   in the slot, and the next step starts from the stored raised, so at the
   default setting (7 of 10) the music gets quieter instead. */
#include "offroad_sound.h"
#include "offroad_object.h"

void MusicVolumeRestoreTask(void)
{
    s32 current = gSoundSlotsPtr[0].volume;
    s32 limit = gMusicStartVolume;
    s32 raised;

    if (current >= limit) {
        TaskSetNext(TASK_CTX(u32)[1], -1);
        return;
    }
    raised = current + 4;
    if (limit < raised) raised = limit;
    SoundSetVolume(0, raised);
    TaskSetNext(TASK_CTX(u32)[1], 1);
}
