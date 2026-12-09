/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

/* Volatile: every slot access in retail is a separate load or store. */
extern volatile SoundSlot gSoundSlots[];
extern s32 gSoundReady;

/* Start an effect in the best slot of a list (see SoundPickSlot) if its
   priority beats the sound already there. `volume` (0-255) is scaled by the
   effects volume and `priorityScale` is at most 1. Returns the slot used, or
   0. SOUND_STOP_ALL and SOUND_STOP_SLOT ids work as in SoundStart. */
s32 SoundStartInSlots(u32 id, u8 volume, float priorityScale, s16 *slots)
{
    SeqTrackParams params;
    u16 playing[2]; /* state and priority of the sound in the slot */
    s32 unused[2];
    u16 priority;
    SoundDef *def;
    u16 seqId;
    s32 slot;

    volume = (u32)((float)gEffectsVolume * (float)volume / 255.0f);
    if (priorityScale > 1.0f) {
        priorityScale = 1.0f;
    }
    if (gEffectsEnabled == 0) {
        return 0;
    }
    if (gSoundReady != 0) {
        if (id >= SOUND_STOP_SLOT) {
            slot = (id - SOUND_STOP_SLOT) / 3;
            gSoundSlots[slot].id = -1;
            gSoundSlots[slot].priority = 0;
            gSoundSlots[slot].priorityScale = 1.0f;
            SeqStopTag(SOUND_SLOT_TAG(slot));
            return 0;
        }
        if (id == SOUND_STOP_ALL) {
            SeqStopAll();
            SoundClearSlots();
            return 0;
        }
        def = &gSoundDefs[id / 3];
        /* Retail reads seqId twice (lh for the test, lhu for the copy). */
        seqId = ((volatile SoundDef *)def)->seqId;
        if (def->seqId == -1) {
            return 0;
        }
        if ((def->flags & SOUND_ONCE) && SoundFindSlot(id) != -1) {
            return 0;
        }
        priority = def->priority * priorityScale;
        slot = SoundPickSlot(slots, &playing[0], &playing[1]);
        if (playing[1] < priority) {
            gSoundSlots[slot].volume = volume;
            gSoundSlots[slot].id = id;
            gSoundSlots[slot].flags = def->flags;
            gSoundSlots[slot].priority = def->priority;
            gSoundSlots[slot].priorityScale = priorityScale;
            params.flags = SEQ_PARAM_VOLUME;
            params.volume = volume >> 1;
            if (playing[0] == SEQ_TAG_PLAYING) {
                SeqStopTag(SOUND_SLOT_TAG(slot));
            }
            SeqPlayTaggedWithParams(seqId, SOUND_SLOT_TAG(slot), &params);
            return slot;
        }
    }
    return 0;
}
