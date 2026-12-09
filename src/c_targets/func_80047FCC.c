/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

extern volatile SoundSlot gSoundSlots[];

/* The sound playing in a slot, or 0. */
s32 SoundGetPlaying(s32 slot)
{
    if (SeqGetTagState(SOUND_SLOT_TAG(slot)) == SEQ_TAG_PLAYING) {
        return gSoundSlots[slot].id;
    }
    return 0;
}
