/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Stop every track of the stop-pending instances of seqId through its driver,
 * with a temporary voice release time when useRelease is set. */
void SeqDoStop(s32 seqId, s32 useRelease, s32 release)
{
    u8 i;
    u8 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;
    s32 saved;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        i = (u8)gSeqMaxInstances;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            if (useRelease != 0) {
                saved = SynthGetRelease();
                SynthSetRelease(release);
            }
            while (i--) {
                if (inst->active) {
                    if (seqId == inst->seqId && inst->stopPending) {
                        left = inst->numTracks;
                        inst->stopPending = 0;
                        id = inst->tracks;
                        slots = gSeqPlayer->tracksPerInstance;
                        while (slots--) {
                            if (*id != SEQ_NO_TRACK) {
                                track = &gSeqPlayer->tracks[*id];
                                gSeqDrivers[track->driver][SEQ_OP_STOP](track);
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
            if (useRelease != 0) {
                SynthSetRelease(saved);
            }
        }
        SeqUnlock();
    }
}
