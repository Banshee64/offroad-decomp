/* kmc-flags: -g */
/* The volume byte is copied into vol before the ready test and the final
   call is written in both arms of the busy test; both change how long the
   values live and how often they are used, which gives retail's s5/s6 for
   seqId and vol. Retail reads seqId twice (lhu for the argument, lh for the
   -1 test), hence the one volatile read; busy keeps the 3 in a1 across both
   state tests. */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

extern volatile SoundSlot gSoundSlots[];
extern s32 gSoundReady;

/* Start a sound in its definition's slot at `volume` (0-255) and return the
   slot. SOUND_STOP_SLOT ids stop a slot and SOUND_STOP_ALL stops everything.
   A playing sound is replaced only if the new one has at least its priority
   and it is not marked SOUND_KEEP. */
s32 SoundStart(u32 id, u8 volume)
{
    SeqTrackParams params;
    s32 unused[2];
    SoundDef *def;
    u32 slot;
    u16 seqId;
    u16 priority;
    s32 tag;
    s32 state;
    s32 busy;
    u8 vol;

    vol = volume;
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
        slot = def->slot;
        seqId = ((volatile SoundDef *)def)->seqId;
        if (def->seqId == -1) {
            return 0;
        }
        priority = (s16)gSoundSlots[slot].priority * gSoundSlots[slot].priorityScale;
        tag = SOUND_SLOT_TAG(slot);
        state = SeqGetTagState(tag);
        busy = SEQ_TAG_PLAYING;
        if (state == busy) {
            if (def->priority < priority) {
                return 0;
            }
            if (gSoundSlots[slot].flags & SOUND_KEEP) {
                return 0;
            }
        }
        params.flags = SEQ_PARAM_VOLUME;
        params.volume = vol >> 1;
        gSoundSlots[slot].volume = vol;
        gSoundSlots[slot].id = id;
        gSoundSlots[slot].flags = def->flags;
        gSoundSlots[slot].priority = def->priority;
        gSoundSlots[slot].priorityScale = 1.0f;
        if (state == busy) {
            SeqStopTag(tag);
            SeqPlayTaggedWithParams(seqId, tag, &params);
        } else {
            SeqPlayTaggedWithParams(seqId, tag, &params);
        }
        return slot;
    }
    return 0;
}
