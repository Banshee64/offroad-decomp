/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

extern volatile SoundSlot gSoundSlots[];

/* Choose a slot from a list ended by -1: the first one that is not playing,
   otherwise the one with the lowest priority (255 for SOUND_KEEP). Also
   returns the state and priority of the sound there.
   The u16 state and the if/else priority add the loop insns that keep loop.c
   from hoisting the -1 terminator (retail reloads it at the bottom test). */
s32 SoundPickSlot(s16 *slots, u16 *outState, u16 *outPriority)
{
    s32 best = 0;

    *outPriority = 1000;
    while (*slots != -1) {
        s32 slot = *slots++;
        u16 state = SeqGetTagState(SOUND_SLOT_TAG(slot));
        u16 priority;

        if (state != SEQ_TAG_PLAYING) {
            *outState = state;
            *outPriority = 0;
            return slot;
        }
        if (gSoundSlots[slot].flags & SOUND_KEEP) {
            priority = 255;
        } else {
            priority = (u32)((s16)gSoundSlots[slot].priority * gSoundSlots[slot].priorityScale);
        }
        if ((u16)priority < *outPriority) {
            best = slot;
            *outState = state;
            *outPriority = priority;
        }
    }
    return best;
}
