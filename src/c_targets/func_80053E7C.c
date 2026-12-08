/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTrackResume(SeqTrack *, SeqInstance *);
extern void func_80059680(s16, u8, SeqTrack *);

void SeqDoResumeAll(s32 arg0)
{
    u32 n;
    s32 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 m;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        n = gSeqMaxInstances;
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            while (n--) {
                if (inst->active && inst->resumePending) {
                    left = inst->numTracks;
                    inst->resumePending = 0;
                    id = inst->tracks;
                    m = gSeqPlayer->tracksPerInstance;
                    while (m--) {
                        if (*id != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*id];
                            SeqTrackResume(track, inst);
                            if (arg0 != 0) {
                                func_80059680(inst->seqId, *id, track);
                            }
                            if (--left == 0) {
                                break;
                            }
                        }
                        id++;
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
