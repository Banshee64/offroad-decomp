/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

extern volatile SoundSlot gSoundSlots[];

/* Stop the sound in a slot and mark the slot empty. */
void SoundStopSlot(s32 slot)
{
    gSoundSlots[slot].id = -1;
    gSoundSlots[slot].priorityScale = 1.0f;
    gSoundSlots[slot].priority = 0;
    SeqStopTag(SOUND_SLOT_TAG(slot));
}
