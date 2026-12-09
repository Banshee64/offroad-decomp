/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

extern volatile SoundSlot gSoundSlots[];

/* The slot playing a sound, or -1. */
s32 SoundFindSlot(s32 id)
{
    s32 i;

    for (i = 0; i < SOUND_NUM_SLOTS; i++) {
        if (gSoundSlots[i].id == id && SeqGetTagState(SOUND_SLOT_TAG(i)) == SEQ_TAG_PLAYING) {
            return i;
        }
    }
    return -1;
}
