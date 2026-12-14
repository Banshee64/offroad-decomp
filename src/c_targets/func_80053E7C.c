/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTrackResume(SeqTrack *, SeqInstance *);

/* `restore` restarts the voices saved by SeqDoPauseAll. */
void SeqDoResumeAll(s32 restore)
{
    u32 n;
    s32 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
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
                    slots = gSeqPlayer->tracksPerInstance;
                    while (slots--) {
                        if (*id != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*id];
                            SeqTrackResume(track, inst);
                            if (restore != 0) {
                                SynthRestoreVoices(inst->seqId, *id, track);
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
