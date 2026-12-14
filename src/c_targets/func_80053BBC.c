/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTrackPause(SeqTrack *, SeqInstance *);

/* With `silence` set to 1 the playing voices are stopped too, and the kinds in
 * `saveFlags` (SYNTH_SAVE_*) are kept for SeqDoResumeAll. */
void SeqDoPauseAll(s32 silence, s32 saveFlags)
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
        if (silence == 1) {
            SynthBeginSave(saveFlags);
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
                    slots = gSeqPlayer->tracksPerInstance;
                    while (slots--) {
                        if (*id != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*id];
                            if (silence == 1) {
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
        if (silence == 1) {
            SynthEndSave();
        }
        SeqUnlock();
    }
}
