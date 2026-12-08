/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTrackPause(SeqTrack *, SeqInstance *);
extern void func_80059644(s32);
extern void func_80059674(void);

void SeqDoPauseAll(s32 mode, s32 arg1)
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
        if (mode == 1) {
            func_80059644(arg1);
        }
        n = gSeqMaxInstances;
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            while (n--) {
                if (inst->active && inst->pausePending) {
                    left = inst->numTracks;
                    inst->pausePending = 0;
                    id = inst->tracks;
                    m = gSeqPlayer->tracksPerInstance;
                    while (m--) {
                        if (*id != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*id];
                            if (mode == 1) {
                                gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
                            }
                            SeqTrackPause(track, inst);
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
        if (mode == 1) {
            func_80059674();
        }
        SeqUnlock();
    }
}
