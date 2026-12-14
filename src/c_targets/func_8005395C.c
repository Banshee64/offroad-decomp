/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTrackResume(SeqTrack *, SeqInstance *);

/* Resume every track of the resume-pending instances of seqId. */
void SeqDoResume(s32 seqId)
{
    s32 count;
    SeqInstance *inst;
    u32 n;
    s32 left;
    u8 *id;
    s32 slots;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        n = gSeqMaxInstances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    if (seqId == inst->seqId && inst->resumePending) {
                        left = inst->numTracks;
                        inst->resumePending = 0;
                        id = inst->tracks;
                        slots = gSeqPlayer->tracksPerInstance;
                        while (slots--) {
                            if (*id != SEQ_NO_TRACK) {
                                SeqTrackResume(&gSeqPlayer->tracks[*id], inst);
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
