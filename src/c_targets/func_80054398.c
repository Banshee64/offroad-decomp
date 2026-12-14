/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqApplyParams(SeqTrack *, s32);

/* Apply params to every track of the instances started with tag. */
void SeqDoUpdateTag(s32 tag, s32 params)
{
    u8 i;
    u8 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        i = (u8)gSeqMaxInstances;
        if (count != 0) {
            while (i--) {
                if (inst->active) {
                    if (tag == inst->tag) {
                        left = inst->numTracks;
                        slots = gSeqPlayer->tracksPerInstance;
                        id = inst->tracks;
                        while (slots--) {
                            if (*id != SEQ_NO_TRACK) {
                                track = &gSeqPlayer->tracks[*id];
                                if (params != 0) {
                                    SeqApplyParams(track, params);
                                }
                                if (--left == 0) {
                                    break;
                                }
                            }
                            id++;
                        }
                    }
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqUnlock();
    }
}
