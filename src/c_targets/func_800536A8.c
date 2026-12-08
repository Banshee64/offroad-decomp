/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTrackPause(SeqTrack *, SeqInstance *);
extern void SeqDoResume(s32);

void SeqDoPause(s32 seqId, s32 mode)
{
    u32 n;
    s32 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 m;
    SeqTrack *track;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        n = gSeqMaxInstances;
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    if (seqId == inst->seqId && inst->pausePending) {
                        inst->pausePending = 0;
                        left = inst->numTracks;
                        m = gSeqPlayer->tracksPerInstance;
                        id = inst->tracks;
                        while (m--) {
                            if (*id != SEQ_NO_TRACK) {
                                track = &gSeqPlayer->tracks[*id];
                                SeqTrackPause(track, inst);
                                if (mode == 1) {
                                    gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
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

void SeqRequestResume(s32 seqId)
{
    s32 count;
    SeqInstance *inst;
    u32 n;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        n = gSeqMaxInstances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    count--;
                    if (seqId == inst->seqId) {
                        inst->resumePending = 1;
                    }
                    if (count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqQueueCommand(SEQ_CMD_RESUME);
        SeqQueueArgs(&seqId, 4);
        SeqUnlock();
    }
}

void SeqRunResume(void)
{
    s32 a;

    SeqReadArgs(&a, 4);
    SeqDoResume(a);
}
